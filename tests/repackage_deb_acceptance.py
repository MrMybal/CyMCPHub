"""Opt-in real APT install/reinstall/removal of packaging-only corrections."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

parser = argparse.ArgumentParser(description=__doc__)
for name in ('old', 'new', 'work'):
    parser.add_argument('--' + name, type=Path, required=True)
parser.add_argument('--private-namespace', action='store_true')
args = parser.parse_args()
assert os.geteuid() == 0, 'Real package installation requires root'
if not args.private_namespace:
    os.environ['CYHUB_REPACK_PARENT_NS'] = os.readlink('/proc/self/ns/mnt')
    os.execv('/usr/bin/unshare', ['unshare', '--mount', '--net', '--pid', '--fork', '--mount-proc', '--propagation', 'private',
                                 sys.executable, str(Path(__file__).resolve()), *sys.argv[1:], '--private-namespace'])
assert os.readlink('/proc/self/ns/mnt') != os.environ['CYHUB_REPACK_PARENT_NS']
work = args.work.resolve()
assert not work.is_relative_to('/var') and not work.is_relative_to('/usr') and not work.is_relative_to('/opt')
work.mkdir(parents=True, exist_ok=False)
image = work / 'system-image'
image.mkdir()
subprocess.run(['mount', '-t', 'tmpfs', '-o', 'size=384M,mode=0755', 'tmpfs', str(image)], check=True)
# Real APT/dpkg and package scripts run against copy-on-write system trees.
# Other WSL work keeps its package database, locks and installed files untouched.
# Memory-backed writes also avoid contending with their disk journal.
for name in ('usr', 'opt', 'var'):
    upper, scratch = image / (name + '-upper'), image / (name + '-work')
    upper.mkdir()
    scratch.mkdir()
    subprocess.run(['mount', '-t', 'overlay', 'overlay', '-o',
                    f'lowerdir=/{name},upperdir={upper},workdir={scratch}', '/' + name], check=True)
# Start the disposable image from fully installed base packages only. An unrelated
# half-configured package on the host must not run its hooks during this test.
status = Path('/var/lib/dpkg/status')
blocks = status.read_text().split('\n\n')
status.write_text('\n\n'.join(block for block in blocks if '\nStatus: install ok installed\n' in '\n' + block + '\n') + '\n\n')
for pending in Path('/var/lib/dpkg/updates').iterdir():
    if pending.is_file():
        pending.unlink()
assert subprocess.run(['dpkg-query', '-W', 'cymcphub'], capture_output=True).returncode != 0, 'Refuse to replace an existing package'
folder = Path('/opt/com.cyberalien.cymcphub')
assert not folder.exists(), 'Refuse an occupied application folder'
marker = work / 'retained-data/skills/keep.md'
marker.parent.mkdir(parents=True)
marker.write_text('Keep user settings and skills')
env = dict(os.environ, CYMCP_HUB_DATA=str(marker.parents[1]), XDG_CACHE_HOME=str(work / 'user-cache'),
           LC_ALL='C.UTF-8', DEBIAN_FRONTEND='noninteractive')
for key in ('CYI_SANDBOX', 'CYI_RELEASES_DIR'):
    env.pop(key, None)

def run(*parts):
    print('Testing ' + ' '.join(map(str, parts[:3])), flush=True)
    result = subprocess.run(list(map(str, parts)), env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=300)
    assert result.returncode == 0, (parts, result.returncode, result.stdout, result.stderr)
    return result.stdout

def app_hashes():
    return {name: hashlib.sha256((folder / name).read_bytes()).hexdigest() for name in ('CyMCPHub', 'CyMCPHubMcp')}

checks = []
apt_config = work / 'apt-test.conf'
apt_config.write_text('#clear DPkg::Pre-Install-Pkgs;\nDPkg::Use-Pty "false";\nDPkg::Options { "--force-unsafe-io"; };\n')
# Skip the host's unrelated debconf hooks and durability delays in this disposable
# overlay. The package's real maintainer scripts and APT/dpkg lifecycle still run.
apt = ['apt-get', '-c', str(apt_config), '-y']
try:
    run(*apt, 'install', next(args.old.glob('*.deb')).resolve())
    original = app_hashes()
    assert json.loads((folder / '_cyinstall/cyinstaller.json').read_text())['install']['default_dir']['user'].endswith('-CyInstaller')
    run(*apt, '--reinstall', 'install', next(args.new.glob('*.deb')).resolve())
    assert app_hashes() == original
    assert run('dpkg-query', '-W', '-f=${Version}', 'cymcphub').strip() == '0.3.5'
    manifest = json.loads((folder / '_cyinstall/cyinstaller.json').read_text())
    assert manifest['install']['default_dir'] == {'user': '{programs}/CyMCPHub'}
    assert manifest['install']['allow_custom_dir'] and manifest['signing'] == {'mode': 'github'}
    receipt = json.loads((folder / '_cyinstall/app-install.json').read_text())
    assert receipt['app_id'] == 'com.cyberalien.cymcphub' and receipt['scope'] == 'machine'
    checks.append('APT reinstalls the corrected 0.3.5 package at its existing native location, with identical application binaries')
    run(folder / 'CyMCPHubMcp', '--help')
    run(folder / '_cyinstall/cyinstall', '--json', 'startup')
    run(folder / '_cyinstall/cyinstall', '--json', 'confirm')
    run(folder / '_cyinstall/cyinstall', '--json', 'verify')
    checks.append('Native registration, executable startup and CyInstaller startup/confirm/verify succeed')
    assert not Path('/etc/apt/sources.list.d/cymcphub.sources').exists()
finally:
    # The test never runs against a previously installed package.
    if subprocess.run(['dpkg-query', '-W', 'cymcphub'], capture_output=True).returncode == 0:
        cleanup = subprocess.run([*apt, 'purge', 'cymcphub'], env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=300)
        assert cleanup.returncode == 0, ('Test package removal failed', cleanup.stdout, cleanup.stderr)
assert not (folder / 'CyMCPHub').exists()
assert marker.read_text() == 'Keep user settings and skills'
assert subprocess.run(['dpkg-query', '-W', 'cymcphub'], capture_output=True).returncode != 0
checks.append('Normal APT removal retains external user data and leaves no publisher repository or installed test package')
(work / 'report.json').write_text(json.dumps({'checks': checks, 'package_removed_after_test': True}, indent=2) + '\n')
print('\n'.join('PASS ' + check for check in checks))
