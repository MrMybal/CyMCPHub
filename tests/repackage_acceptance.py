"""Test actual corrected setups and supported relocation without changing receipts."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
for name in ('old', 'new', 'work'):
    parser.add_argument('--' + name, type=Path, required=True)
args = parser.parse_args()
old, new, work = args.old.resolve(), args.new.resolve(), args.work.resolve()
work.mkdir(parents=True, exist_ok=False)
windows = os.name == 'nt'
platform = 'win-x64' if windows else 'linux-x64'
cli = 'cyinstall.exe' if windows else 'cyinstall'
exe = 'CyMCPHub.exe' if windows else 'CyMCPHub'
mcp = 'CyMCPHubMcp.exe' if windows else 'CyMCPHubMcp'
setup_name = f'CyMCPHub-0.3.5-{platform}-setup.' + ('exe' if windows else 'run')
app_id = 'com.cyberalien.cymcphub'
checks = []

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

metadata = json.loads((new / 'update.json').read_text())
manifest = json.loads((new / 'cyinstaller.json').read_text())
assert metadata['version'] == '0.3.5' and metadata['signing'] == {'mode': 'github'}
assert manifest['app']['id'] == app_id and manifest['app']['name'] == 'CyMCPHub'
assert manifest['install']['default_dir'] == {'user': '{programs}/CyMCPHub'}
assert manifest['install']['allow_custom_dir'] is True
for asset in [metadata['manifest'], *metadata['assets'][platform].values()]:
    path = new / asset['file']
    assert digest(path) == asset['sha256'] and path.stat().st_size == asset['size']
with zipfile.ZipFile(old / f'CyMCPHub-0.3.5-{platform}.zip') as before, zipfile.ZipFile(new / f'CyMCPHub-0.3.5-{platform}.zip') as after:
    unchanged = [name for name in before.namelist() if not name.endswith('/') and not name.startswith('Documentation/')
                 and name not in {'BUILD.md', 'CHANGELOG.md', 'README.md', 'README.fr.md'}]
    assert all(before.read(name) == after.read(name) for name in unchanged)
checks.append('Metadata, asset hashes and every application/runtime file are verified; no application recompilation')

release = work / 'releases/MrMybal/CyMCPHub/v0.3.5'
release.mkdir(parents=True)
for path in new.iterdir():
    if path.is_file():
        try:
            os.link(path, release / path.name)
        except OSError:
            shutil.copy2(path, release / path.name)

def environment(scenario):
    sandbox = work / scenario / 'sandbox'
    sandbox.mkdir(parents=True)
    data = sandbox / ('LocalAppData/CyMCPHub' if windows else 'home/.local/share/cymcphub')
    return dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(work / 'releases'),
                CYMCP_HUB_DATA=str(data), LANG='C.UTF-8')

def run(env, program, *parts, expected=0):
    result = subprocess.run([str(program), *map(str, parts)], env=env, capture_output=True, timeout=120)
    text = result.stdout.decode('utf-8', errors='replace')
    assert result.returncode == expected, (program, parts, result.returncode, text, result.stderr.decode(errors='replace'))
    return text

def engine(env, folder, *parts):
    return run(env, folder / '_cyinstall' / cli, '--json', *parts)

def default_dir(env):
    return Path(env['CYI_SANDBOX']) / ('LocalAppData/Programs/CyMCPHub' if windows else 'home/.local/opt/CyMCPHub')

def registration(folder):
    return json.loads((folder / '_cyinstall/app-install.json').read_text())

def retained_data(env):
    data = Path(env['CYMCP_HUB_DATA'])
    data.mkdir(parents=True, exist_ok=True)
    (data / 'skills').mkdir(exist_ok=True)
    (data / 'skills/keep.md').write_text('Retained user skill', encoding='utf-8')
    (data / 'settings.json').write_text(json.dumps({'refresh_seconds': 43, 'scan_ports': False}), encoding='utf-8')
    return data

def assert_data(data):
    assert (data / 'skills/keep.md').read_text() == 'Retained user skill'
    assert json.loads((data / 'settings.json').read_text())['refresh_seconds'] == 43

def start_and_close(env, folder):
    run(env, folder / mcp, '--help')
    options = {}
    command = [str(folder / exe), '--no-port-scan', '--workspace', str(work)]
    if windows:
        command.append('--tray')
        startup = subprocess.STARTUPINFO()
        startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 0
        options['startupinfo'] = startup
    process = subprocess.Popen(command, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **options)
    try:
        deadline = time.monotonic() + 20
        window = None
        while time.monotonic() < deadline:
            assert process.poll() is None, 'Application exited before startup'
            if windows:
                found = []
                callback_type = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
                def inspect(hwnd, _):
                    pid = ctypes.c_ulong()
                    thread = ctypes.windll.user32.GetWindowThreadProcessId(ctypes.c_void_p(hwnd), ctypes.byref(pid))
                    if pid.value == process.pid:
                        found.append(thread)
                    return True
                callback = callback_type(inspect)
                ctypes.windll.user32.EnumWindows(callback, 0)
                if found:
                    window = found[0]
                    break
            else:
                search = subprocess.run(['xdotool', 'search', '--pid', str(process.pid), '--name', 'CyMCPHub'], env=env, capture_output=True, text=True)
                if search.returncode == 0 and search.stdout.strip():
                    window = search.stdout.splitlines()[0]
                    break
            time.sleep(0.2)
        assert window, 'Application window did not initialize'
        time.sleep(2)
        assert process.poll() is None
        if windows:
            # Only this hidden test process receives WM_QUIT; no desktop input.
            assert ctypes.windll.user32.PostThreadMessageW(window, 0x0012, 0, 0)
        else:
            # Send the normal WM_DELETE_WINDOW protocol on our private Xvfb.
            # xdotool windowclose destroys a window without a window manager.
            class MessageData(ctypes.Union):
                _fields_ = [('bytes', ctypes.c_char * 20), ('longs', ctypes.c_long * 5)]
            class ClientMessage(ctypes.Structure):
                _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong), ('send_event', ctypes.c_int),
                            ('display', ctypes.c_void_p), ('window', ctypes.c_ulong), ('message_type', ctypes.c_ulong),
                            ('format', ctypes.c_int), ('data', MessageData)]
            class Event(ctypes.Union):
                _fields_ = [('client', ClientMessage), ('padding', ctypes.c_long * 24)]
            x11 = ctypes.CDLL('libX11.so.6')
            x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
            x11.XOpenDisplay.restype = ctypes.c_void_p
            x11.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
            x11.XInternAtom.restype = ctypes.c_ulong
            x11.XSendEvent.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_long, ctypes.POINTER(Event)]
            x11.XFlush.argtypes = x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
            display = x11.XOpenDisplay(None)
            assert display
            event = Event()
            event.client.type = 33
            event.client.display = display
            event.client.window = int(window)
            event.client.message_type = x11.XInternAtom(display, b'WM_PROTOCOLS', 0)
            event.client.format = 32
            event.client.data.longs[0] = x11.XInternAtom(display, b'WM_DELETE_WINDOW', 0)
            assert x11.XSendEvent(display, int(window), False, 0, ctypes.byref(event))
            x11.XFlush(display)
            x11.XCloseDisplay(display)
        exit_code = process.wait(timeout=20)
        assert exit_code == 0, ('Application exit', exit_code)
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=10)

def assert_labels(env, folder):
    receipt = registration(folder)
    assert receipt['app_id'] == app_id and receipt['version'] == '0.3.5'
    if windows:
        import winreg
        path = r'Software\CyInstaller-Sandbox\HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall' + chr(92) + app_id
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, path, 0, winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as key:
            assert winreg.QueryValueEx(key, 'DisplayName')[0] == 'CyMCPHub'
            assert Path(winreg.QueryValueEx(key, 'InstallLocation')[0]).resolve() == folder.resolve()
    else:
        registries = list(Path(env['CYI_SANDBOX']).rglob('registry.json'))
        assert registries
        for registry in registries:
            doc = json.loads(registry.read_text())
            entry = doc['keys']['Software']['keys']['Microsoft']['keys']['Windows']['keys']['CurrentVersion']['keys']['Uninstall']['keys'][app_id]
            assert entry['values']['DisplayName']['data'] == 'CyMCPHub'
            assert Path(entry['values']['InstallLocation']['data']).resolve() == folder.resolve()
    suffix = '.lnk' if windows else '.desktop'
    links = list(Path(env['CYI_SANDBOX']).rglob('CyMCPHub' + suffix))
    assert links, 'Missing correctly named application shortcut'

def lifecycle(env, folder):
    data = retained_data(env)
    assert_labels(env, folder)
    engine(env, folder, 'verify')
    start_and_close(env, folder)
    engine(env, folder, 'startup')
    engine(env, folder, 'confirm')
    result = engine(env, folder, 'check')
    assert '0.3.5' in result
    engine(env, folder, 'update', '--apply')
    assert Path(registration(folder)['install_dir']).resolve() == folder.resolve()
    assert_data(data)
    engine(env, folder, '--yes', 'uninstall')
    assert_data(data)
    assert not (folder / exe).exists()

for scenario in ('default', 'custom'):
    env = environment(scenario)
    folder = default_dir(env) if scenario == 'default' else work / scenario / 'Emplacement choisi' / 'Mon Hub'
    run(env, new / setup_name, '--silent', *([] if scenario == 'default' else ['--dir', folder]))
    assert folder.is_dir()
    lifecycle(env, folder)
    checks.append(f'Actual {scenario} setup: correct folder/labels, GUI and MCP startup, same-version update, retained data and normal uninstall')

env = environment('existing')
previous = default_dir(env).with_name('CyMCPHub-CyInstaller')
run(env, old / setup_name, '--silent')
assert previous.is_dir()
data = retained_data(env)
engine(env, previous, 'check')
engine(env, previous, 'update', '--apply')
assert Path(registration(previous)['install_dir']).resolve() == previous.resolve()
assert not default_dir(env).exists()
engine(env, previous, '--yes', 'uninstall')
assert_data(data)
run(env, new / setup_name, '--silent')
assert_data(data)
assert_labels(env, default_dir(env))
engine(env, default_dir(env), '--yes', 'uninstall')
assert_data(data)
checks.append('Existing suffixed installation stays in place; supported uninstall/reinstall uses the canonical folder and retains data')

portable = work / 'portable'
with zipfile.ZipFile(new / f'CyMCPHub-0.3.5-{platform}-portable.zip') as archive:
    for item in archive.infolist():
        assert (portable / item.filename).resolve().is_relative_to(portable.resolve())
        target = Path(archive.extract(item, portable))
        if not windows and not item.is_dir():
            target.chmod((item.external_attr >> 16) & 0o777 or 0o644)
env = environment('portable')
engine(env, portable, 'verify')
run(env, portable / mcp, '--help')
engine(env, portable, 'startup')
engine(env, portable, 'confirm')
engine(env, portable, 'check')
assert registration(portable)['portable'] and registration(portable)['install_dir'] == '.'
checks.append('Regenerated autonomous portable has a valid local engine, relative registration and working MCP executable')
(work / 'report.json').write_text(json.dumps({'platform': platform, 'checks': checks}, indent=2) + '\n', encoding='utf-8')
print('\n'.join('PASS ' + check for check in checks))
