"""Build and combine native GitHub-mode CyInstaller distributions locally."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / '.cyinstaller'

def digest(path):
    with path.open('rb') as file:
        return hashlib.file_digest(file, 'sha256').hexdigest()

def run(*args):
    subprocess.run([str(arg) for arg in args], check=True)

def check_engine(engine, platform):
    lock = json.loads((CONFIG / 'engine-lock.json').read_text())['platforms'][platform]
    for name, expected in lock['binaries'].items():
        if digest(engine.parent / name) != expected:
            raise ValueError('Unverified CyInstaller binary: ' + name)

def sums(output):
    files = sorted(path for path in output.iterdir() if path.is_file() and path.name != 'SHA256SUMS.txt')
    (output / 'SHA256SUMS.txt').write_text(''.join(f'{digest(path)}  {path.name}\n' for path in files), encoding='utf-8', newline='\n')

def build(args):
    build_dir, engine, output = args.build.resolve(), args.engine.resolve(), args.out.resolve()
    platform = 'win-x64' if os.name == 'nt' else 'linux-x64'
    if os.name == 'nt' and not os.environ.get('INCLUDE'):
        raise ValueError('Run packaging from a Visual Studio x64 Developer PowerShell or command prompt.')
    check_engine(engine, platform)
    if output.exists():
        raise ValueError('Release output must not exist: ' + str(output))
    cache = (build_dir / 'CMakeCache.txt').read_text(encoding='utf-8')
    if any(line.startswith('CYMCP_HUB_TEST_VERSION:STRING=') and line.split('=', 1)[1] for line in cache.splitlines()):
        raise ValueError('Use a production build for distribution.')
    run(args.cmake, '--build', build_dir, '--config', 'Release', '--parallel', '4')
    # A build may reconfigure after a source version change; read the resulting cache.
    cache = (build_dir / 'CMakeCache.txt').read_text(encoding='utf-8')
    version = next(line.split('=', 1)[1] for line in cache.splitlines() if line.startswith('CMAKE_PROJECT_VERSION:STATIC='))
    # dpkg-deb requires real Unix modes; WSL's /mnt/<drive> may expose every directory as 0777.
    with tempfile.TemporaryDirectory(prefix='cymcphub-package-', dir=build_dir if os.name == 'nt' else None) as temporary:
        work = Path(temporary)
        native_output = output if os.name == 'nt' else work / 'release'
        stage, metadata = work / 'app', work / 'metadata'
        metadata.mkdir()
        run(args.cmake, '--install', build_dir, '--config', 'Release', '--component', 'Hub', '--prefix', stage)
        shutil.copy2(CONFIG / 'cyinstaller.json', metadata / 'cyinstaller.json')
        shutil.copy2(stage / 'LICENSE', metadata / 'LICENSE')
        shutil.copytree(stage / 'assets', metadata / 'assets')
        if os.name == 'nt':
            # Redistributable CRT files make the portable package self-contained.
            candidates = sorted(Path('C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Redist/MSVC').glob('*/x64/Microsoft.VC143.CRT'))
            if not candidates:
                raise ValueError('The Visual C++ x64 redistributable files are unavailable.')
            for dll in candidates[-1].glob('*.dll'):
                shutil.copy2(dll, stage / dll.name)
        run(engine, 'manifest', 'validate', metadata / 'cyinstaller.json')
        command = [engine, 'release', '--manifest', metadata / 'cyinstaller.json', '--changelog', ROOT / 'CHANGELOG.md',
                   '--version', version, '--app-dir', stage, '--platform', platform, '--out', native_output, '--no-websetup']
        if args.previous:
            command.extend(['--previous', args.previous.resolve()])
        # signing.mode=github: never pass --key or generate a signing key.
        run(*command)
        if native_output != output:
            shutil.copytree(native_output, output)
    sums(output)

def merge(args):
    output, engine = args.out.resolve(), args.engine.resolve()
    check_engine(engine, 'win-x64' if os.name == 'nt' else 'linux-x64')
    if output.exists():
        raise ValueError('Combined output must not exist.')
    versions, manifests, platforms = set(), set(), set()
    for directory in args.inputs:
        data = json.loads((directory / 'update.json').read_text())
        if data['app_id'] != 'com.cyberalien.cymcphub' or data['signing'] != {'mode': 'github'}:
            raise ValueError('Incorrect application identity or verification mode.')
        versions.add(data['version'])
        manifests.add((directory / 'cyinstaller.json').read_bytes())
        if platforms.intersection(data['assets']):
            raise ValueError('Duplicate platform.')
        platforms.update(data['assets'])
    if len(versions) != 1 or len(manifests) != 1 or platforms != {'win-x64', 'linux-x64'}:
        raise ValueError('Windows and Linux must share the version and exact manifest.')
    output.mkdir(parents=True)
    for directory in args.inputs:
        for source in directory.iterdir():
            if source.name in {'update.json', 'SHA256SUMS.txt'}:
                continue
            if not source.is_file() or source.suffix == '.sig':
                raise ValueError('Unexpected asset: ' + source.name)
            target = output / source.name
            if target.exists():
                if digest(source) != digest(target):
                    raise ValueError('Asset collision: ' + source.name)
            else:
                shutil.copy2(source, target)
    run(engine, 'release-manifest', '--manifest', output / 'cyinstaller.json', '--changelog', ROOT / 'CHANGELOG.md',
        '--version', next(iter(versions)), '--assets', output)
    data = json.loads((output / 'update.json').read_text())
    if set(data['assets']) != platforms:
        raise ValueError('A platform was lost in combined metadata.')
    for platform in data['assets'].values():
        for asset in platform.values():
            if isinstance(asset, dict) and 'file' in asset:
                file = output / asset['file']
                if file.stat().st_size != asset['size'] or digest(file) != asset['sha256']:
                    raise ValueError('Invalid combined asset: ' + str(file))
    sums(output)


def repack(args):
    """Regenerate packages from a verified release payload without compiling."""
    source, engine, output = args.from_release.resolve(), args.engine.resolve(), args.out.resolve()
    platform = 'win-x64' if os.name == 'nt' else 'linux-x64'
    check_engine(engine, platform)
    if output.exists():
        raise ValueError('Release output must not exist: ' + str(output))
    if args.report.resolve().is_relative_to(output):
        raise ValueError('Keep the repackaging report outside the release.')
    old = json.loads((source / 'update.json').read_text())
    manifest = json.loads((CONFIG / 'cyinstaller.json').read_text())
    old_manifest = json.loads((source / 'cyinstaller.json').read_text())
    record = old['manifest']
    if digest(source / record['file']) != record['sha256'] or (source / record['file']).stat().st_size != record['size']:
        raise ValueError('The original manifest failed verification.')
    version = re.search(r'^project\(CyMCPHub VERSION (\S+) ', (ROOT / 'CMakeLists.txt').read_text(), re.M).group(1)
    if old['version'] != version or old['app_id'] != manifest['app']['id']:
        raise ValueError('Repackaging must preserve the current application version and identity.')
    if old['signing'] != {'mode': 'github'} or manifest['signing'] != old_manifest['signing'] or manifest['source'] != old_manifest['source']:
        raise ValueError('Repackaging must preserve the existing GitHub trust policy.')
    for key in ('app', 'paths', 'portable', 'platforms'):
        if manifest[key] != old_manifest[key]:
            raise ValueError('Repackaging must preserve application identity, layout and data: ' + key)
    asset = old['assets'][platform]['payload']
    payload = source / asset['file']
    if payload.stat().st_size != asset['size'] or digest(payload) != asset['sha256']:
        raise ValueError('The original application payload failed verification.')
    refreshed = {'BUILD.md', 'CHANGELOG.md', 'README.md', 'README.fr.md'}
    with tempfile.TemporaryDirectory(prefix='cymcphub-repack-') as temporary:
        work = Path(temporary)
        stage, metadata = work / 'app', work / 'metadata'
        stage.mkdir()
        metadata.mkdir()
        with zipfile.ZipFile(payload) as archive:
            for item in archive.infolist():
                target = (stage / item.filename).resolve()
                if not target.is_relative_to(stage.resolve()) or stat.S_ISLNK(item.external_attr >> 16):
                    raise ValueError('Unsafe payload member: ' + item.filename)
                archive.extract(item, stage)
                if os.name != 'nt' and not item.is_dir():
                    target.chmod((item.external_attr >> 16) & 0o777 or 0o644)
        if (stage / '_cyinstall').exists():
            raise ValueError('Use the normal application payload, not a managed portable.')
        retained = {str(p.relative_to(stage)).replace('\\', '/'): digest(p) for p in stage.rglob('*')
                    if p.is_file() and p.name not in refreshed and not p.is_relative_to(stage / 'Documentation')}
        for name in refreshed:
            shutil.copy2(ROOT / name, stage / name)
        shutil.rmtree(stage / 'Documentation')
        shutil.copytree(ROOT / 'Documentation', stage / 'Documentation')
        for name, expected in retained.items():
            if digest(stage / name) != expected:
                raise ValueError('A previously validated application file changed: ' + name)
        shutil.copy2(CONFIG / 'cyinstaller.json', metadata / 'cyinstaller.json')
        shutil.copy2(stage / 'LICENSE', metadata / 'LICENSE')
        shutil.copytree(stage / 'assets', metadata / 'assets')
        native_output = output if os.name == 'nt' else work / 'release'
        run(engine, 'manifest', 'validate', metadata / 'cyinstaller.json')
        run(engine, 'release', '--manifest', metadata / 'cyinstaller.json', '--changelog', ROOT / 'CHANGELOG.md',
            '--version', version, '--app-dir', stage, '--platform', platform, '--out', native_output, '--no-websetup')
        if native_output != output:
            shutil.copytree(native_output, output)
    sums(output)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps({'version': version, 'platform': platform, 'application_recompiled': False,
                                     'original_payload_sha256': asset['sha256'], 'reused_files_sha256': retained}, indent=2) + '\n', encoding='utf-8')


parser = argparse.ArgumentParser(description=__doc__)
commands = parser.add_subparsers(dest='command', required=True)
native = commands.add_parser('build')
native.add_argument('--build', required=True, type=Path)
native.add_argument('--engine', required=True, type=Path)
native.add_argument('--out', required=True, type=Path)
native.add_argument('--cmake', default='cmake')
native.add_argument('--previous', type=Path)
native.set_defaults(handler=build)
combined = commands.add_parser('merge')
combined.add_argument('--engine', required=True, type=Path)
combined.add_argument('--out', required=True, type=Path)
combined.add_argument('inputs', nargs='+', type=Path)
combined.set_defaults(handler=merge)
repackaged = commands.add_parser('repack', help='Regenerate packaging from a verified release without compiling')
repackaged.add_argument('--from-release', required=True, type=Path)
repackaged.add_argument('--engine', required=True, type=Path)
repackaged.add_argument('--out', required=True, type=Path)
repackaged.add_argument('--report', required=True, type=Path)
repackaged.set_defaults(handler=repack)
if __name__ == '__main__':
    options = parser.parse_args()
    options.handler(options)
