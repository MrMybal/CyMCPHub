"""Build and combine native GitHub-mode CyInstaller distributions locally."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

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
if __name__ == '__main__':
    options = parser.parse_args()
    options.handler(options)
