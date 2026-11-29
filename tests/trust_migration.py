"""Check that a locally distributed Ed25519 installation is never downgraded in place."""
import argparse,hashlib,json,os,subprocess,shutil
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
for name in ['old_setup','new_setup','work']:p.add_argument('--'+name.replace('_','-'),dest=name,type=Path,required=True)
p.add_argument('--new-release',type=Path,required=True)
p.add_argument('--engine',type=Path,required=True)
p.add_argument('--old-sha256',required=True)
a=p.parse_args();assert os.name=='nt'
assert hashlib.sha256(a.old_setup.read_bytes()).hexdigest()==a.old_sha256.lower()
work=a.work.resolve();work.mkdir(parents=True,exist_ok=False)
env=dict(os.environ,CYI_SANDBOX=str(work/'sandbox'))
env['CYI_RELEASES_DIR']=str(work/'releases')
shutil.copytree(a.new_release,work/'releases/MrMybal/CyMCPHub/v0.3.5')
def execute(file,*args,expected=None):
 r=subprocess.run([str(file),*map(str,args)],env=env,capture_output=True,timeout=120)
 if expected is not None:assert r.returncode==expected,(r.returncode,r.stdout,r.stderr)
 return r
old,new=work/'old-install',work/'new-install'
execute(a.old_setup,'--silent','--dir',old,expected=0)
receipt=json.loads((old/'_cyinstall/app-install.json').read_text())
assert json.loads((old/'_cyinstall/cyinstaller.json').read_text())['signing']['publisher_key']
settings=Path(receipt['paths']['config']);assert settings.resolve().is_relative_to((work/'sandbox').resolve())
settings.parent.mkdir(parents=True,exist_ok=True);settings.write_text('{"refresh_seconds":30}')
policy=execute(a.engine,'--json','--scope','user','update','--app','com.cyberalien.cymcphub','--version','0.3.5','--download-only',expected=4)
events=[json.loads(line) for line in policy.stdout.decode('utf-8').splitlines() if line.startswith('{')]
failure=next(event for event in reversed(events) if event.get('type')=='result')
assert failure.get('error')=='INTEGRITY_FAILED',failure
result=execute(a.new_setup,'--silent','--dir',old)
assert result.returncode!=0,'A normal update must refuse the trust downgrade'
assert json.loads((old/'_cyinstall/app-install.json').read_text())['version']=='0.3.4'
assert settings.read_text()=='{"refresh_seconds":30}'
execute(old/'_cyinstall/cyinstall.exe','--yes','uninstall',expected=0)
assert settings.read_text()=='{"refresh_seconds":30}'
execute(a.new_setup,'--silent','--dir',new,expected=0)
new_state=json.loads((new/'_cyinstall/app-install.json').read_text())
assert new_state['app_id']==receipt['app_id'] and json.loads((new/'_cyinstall/cyinstaller.json').read_text())['signing']=={'mode':'github'}
assert settings.read_text()=='{"refresh_seconds":30}'
(work/'report.json').write_text(json.dumps({'ordinary_downgrade_refused':True,'policy_refusal':failure,'existing_setup_refusal_code':result.returncode,'normal_uninstall_preserves_configuration':True,'separate_github_install_same_app_id':True},indent=2)+'\n')
print('PASS Ed25519 downgrade refusal, preserved configuration, normal uninstall and separate GitHub-mode reinstall')
