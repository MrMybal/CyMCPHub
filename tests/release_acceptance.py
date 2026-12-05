"""Exercise actual native installers and moved portable copies using isolated release fixtures."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import zipfile

parser=argparse.ArgumentParser(description=__doc__)
for name in ['old','new','probe','work']:
    parser.add_argument('--'+name,type=Path,required=True)
args=parser.parse_args()
args.work.mkdir(parents=True,exist_ok=False)
work=args.work.resolve(); win=os.name=='nt'; platform='win-x64' if win else 'linux-x64'
exe='CyMCPHub.exe' if win else 'CyMCPHub'; cli='cyinstall.exe' if win else 'cyinstall'
environment=dict(os.environ,CYI_SANDBOX=str(work/'sandbox'),CYI_RELEASES_DIR=str(work/'releases'),CYMCP_HUB_DATA=str(work/'installed-data'))
checks=[]
old_version = json.loads((args.old / 'update.json').read_text())['version']
new_version = json.loads((args.new / 'update.json').read_text())['version']
def run(program,*parts,expected=0):
    result=subprocess.run([str(program),*map(str,parts)],env=environment,capture_output=True,timeout=180)
    assert result.returncode==expected,(program,parts,result.returncode,result.stdout.decode(errors='replace'),result.stderr.decode(errors='replace'))
    return result.stdout.decode('utf-8',errors='replace')
def extract(file,destination):
    destination.mkdir(parents=True)
    with zipfile.ZipFile(file) as archive:
        for item in archive.infolist():
            target=(destination/item.filename).resolve()
            assert target.is_relative_to(destination.resolve())
            archive.extract(item,destination)
            if not win and not item.is_dir():target.chmod((item.external_attr>>16)&0o777 or 0o644)
def registration(folder):return json.loads((folder/'_cyinstall/app-install.json').read_text())
def remote(source):
    data=json.loads((source/'update.json').read_text())
    destination=work/'releases/MrMybal/CyMCPHub'/('v'+data['version'])
    shutil.copytree(source,destination)
    return destination
def probe(folder):
    name='CyMCPHubInstallerTest.exe' if win else 'CyMCPHubInstallerTest'
    target=folder/name;shutil.copy2(args.probe,target)
    try:
        actual=run(target,'--data-path').strip()
        assert Path(actual).resolve()==(folder/'UserData').resolve(),actual
    finally:target.unlink()

for directory in [args.old,args.new]:
    data=json.loads((directory/'update.json').read_text())
    assert data['signing']=={'mode':'github'} and data['app_id']=='com.cyberalien.cymcphub'
    for record in data['assets'][platform].values():
        if isinstance(record,dict) and 'file' in record:
            asset=directory/record['file']
            assert asset.stat().st_size==record['size']
            assert hashlib.sha256(asset.read_bytes()).hexdigest()==record['sha256']
checks.append('Native release asset sizes, SHA-256 and explicit GitHub verification policy')
remote(args.old)
installed=work/'installed'
setup=next(args.old.glob('*-setup.exe' if win else '*-setup.run'))
run(setup,'--silent','--dir',installed)
assert registration(installed)['app_id']=='com.cyberalien.cymcphub'
checks.append('Real offline setup installs the application and its local engine in an isolated sandbox')
copy_a,copy_b=work/'portable-A',work/'portable-B'
for folder in [copy_a,copy_b]:
    extract(next(args.old.glob('*'+platform+'-portable.zip')),folder)
    assert registration(folder)['portable'] is True
    (folder/'UserData').mkdir(exist_ok=True)
    (folder/'UserData/settings.json').write_text(json.dumps({'refresh_seconds':30,'scan_ports':False,'mcp':{'access_profile':'protected','port':48812}}))
    (folder/'UserData/annotations.json').write_text(json.dumps({'copy':folder.name}))
    (folder/'UserData/skills').mkdir(exist_ok=True)
    (folder/'UserData/skills/keep.md').write_text('User skill: '+folder.name)
    probe(folder)
moved=work/'Portable déplacée'
shutil.move(copy_a,moved);copy_a=moved
probe(copy_a)
engine=copy_a/'_cyinstall'/cli
run(engine,'verify')
checks.append('Two portable copies use their own UserData despite installed data override, including after a folder move')
before={str(path.relative_to(work/'sandbox')):path.read_bytes() for path in (work/'sandbox').rglob('receipt.json')}
new_remote=remote(args.new)
payload=next(new_remote.glob('*'+platform+'-portable-payload.zip'))
original=payload.read_bytes();payload.write_bytes(original+b'corruption')
run(engine,'update','--download-only',expected=4)
assert registration(copy_a)['version']==old_version
payload.write_bytes(original)
checks.append('Altered portable payload rejected without applying changes')
run(engine,'check',expected=100)
run(engine,'update','--download-only',expected=102)
run(engine,'check',expected=102)
# The adapter is the same implementation used by the application's update controls.
run(args.probe,copy_a,'update','--apply')
run(args.probe,copy_a,'startup');run(args.probe,copy_a,'confirm')
run(engine,'verify')
assert registration(copy_a)['version']==new_version
assert json.loads((copy_a/'UserData/annotations.json').read_text())=={'copy':'portable-A'}
assert 'portable-A' in (copy_a/'UserData/skills/keep.md').read_text()
assert json.loads((copy_a/'UserData/settings.json').read_text())['mcp']['port']==48812
assert registration(copy_b)['version']==old_version and registration(installed)['version']==old_version
after={str(path.relative_to(work/'sandbox')):path.read_bytes() for path in (work/'sandbox').rglob('receipt.json')}
assert before==after,'Portable update changed another installed registration'
probe(copy_a)
checks.append('Application adapter downloads/applies/starts/confirms '+new_version+'; settings, annotations and Skills retained; other copies unchanged')
again=work/'Portable moved again'
shutil.move(copy_a,again);copy_a=again;engine=copy_a/'_cyinstall'/cli
run(engine,'rollback');run(engine,'verify');probe(copy_a)
assert registration(copy_a)['version']==old_version
assert 'portable-A' in (copy_a/'UserData/skills/keep.md').read_text()
checks.append('Rollback after a second folder move retains portable user data')
installed_engine=installed/'_cyinstall'/cli
run(args.probe,installed,'update','--download-only',expected=102)
run(args.probe,installed,'update','--apply')
run(args.probe,installed,'startup');run(args.probe,installed,'confirm');run(installed_engine,'verify')
assert registration(installed)['version']==new_version
checks.append('Installed-copy update uses that installation’s engine and startup/confirm')
(work/'report.json').write_text(json.dumps({'platform':platform,'checks':checks},indent=2)+'\n')
print('\n'.join('PASS '+item for item in checks))
