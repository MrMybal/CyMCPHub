"""Opt-in real APT lifecycle for the actual Hub, inside a private HTTPS fixture namespace."""
import argparse,json,os,pwd,runpy,shutil,subprocess,sys
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
for name in ['old','new','probe','fixture','work']:p.add_argument('--'+name,type=Path,required=True)
p.add_argument('--private-namespace',action='store_true')
a=p.parse_args()
assert os.geteuid()==0
if not a.private_namespace:
    os.environ['CYHUB_PARENT_NS']=os.readlink('/proc/self/ns/mnt')
    os.execv('/usr/bin/unshare',['unshare','--mount','--net','--pid','--fork','--mount-proc','--propagation','private',sys.executable,str(Path(__file__).resolve()),*sys.argv[1:],'--private-namespace'])
assert os.readlink('/proc/self/ns/mnt')!=os.environ['CYHUB_PARENT_NS']
assert subprocess.run(['dpkg-query','-W','cymcphub'],capture_output=True).returncode!=0,'Refuse to replace an existing package'
root=Path('/opt/com.cyberalien.cymcphub');assert not root.exists()
user=pwd.getpwuid(1000)
work=a.work.resolve();work.mkdir(parents=True,exist_ok=False);work.chmod(0o755)
releases=work/'releases/MrMybal/CyMCPHub';releases.mkdir(parents=True)
for source in [a.old,a.new]:
    version=json.loads((source/'update.json').read_text())['version']
    shutil.copytree(source,releases/('v'+version))
# This fixture performs full TLS verification using a test CA mounted only inside this namespace.
source=a.fixture.read_text().replace("sorted(p for p in fixture.root.iterdir() if p.is_dir())[-1].name", "'v0.3.5'")
helper=work/'github_fixture.py';helper.write_text(source)
fixture=runpy.run_path(str(helper))['GitHubFixture'](work,work/'releases','MrMybal/CyMCPHub')
env=dict(os.environ,SUDO_UID=str(user.pw_uid),SUDO_USER=user.pw_name,LC_ALL='C.UTF-8')
for name in ['CYI_SANDBOX','CYI_RELEASES_DIR','http_proxy','https_proxy','all_proxy','HTTP_PROXY','HTTPS_PROXY','ALL_PROXY']:env.pop(name,None)
checks=[]
def run(*command,expected=0):
    result=subprocess.run(list(map(str,command)),env=env,capture_output=True,text=True,timeout=180)
    assert result.returncode==expected,(command,result.returncode,result.stdout,result.stderr)
    return result.stdout
def adapter(*parts,expected=0):
    return run('runuser','-u',user.pw_name,'--',a.probe,root,*parts,expected=expected)
engine=root/'_cyinstall/cyinstall'
data=Path(user.pw_dir)/'.local/share/cymcphub';data_existed=data.exists();data.mkdir(parents=True,exist_ok=True)
if not data_existed:os.chown(data,user.pw_uid,user.pw_gid)
marker=data/'.release-035-retention-test';assert not marker.exists();marker.write_text('retain user data')
try:
    run('apt-get','-y','install',next(a.old.glob('*.deb')).resolve())
    assert run('dpkg-query','-W','-f=${Version}','cymcphub').strip()=='0.3.5~rc.1'
    assert json.loads((root/'_cyinstall/app-install.json').read_text())['scope']=='machine'
    checks.append('Actual .deb installs and registers the real application as a machine package')
    adapter('check',expected=100)
    changed=releases/'v0.3.5'/next(a.new.glob('*.deb')).name
    original=changed.read_bytes();changed.write_bytes(original+b'corruption')
    adapter('update','--download-only',expected=4)
    changed.write_bytes(original)
    checks.append('Altered .deb rejected by SHA-256 before package installation')
    adapter('update','--download-only',expected=102)
    fixture.offline=True;before=len(fixture.requests)
    try:run(engine,'--json','update','--apply')
    finally:fixture.offline=False
    assert len(fixture.requests)==before
    assert run('dpkg-query','-W','-f=${Version}','cymcphub').strip()=='0.3.5'
    checks.append('Non-admin application adapter prepares the verified package; root applies it offline through real APT/dpkg')
    adapter('startup');adapter('confirm');adapter('verify')
    run(engine,'--json','rollback')
    assert run('dpkg-query','-W','-f=${Version}','cymcphub').strip()=='0.3.5~rc.1'
    assert marker.read_text()=='retain user data'
    assert not Path('/etc/apt/sources.list.d/cymcphub.sources').exists()
    checks.append('Native .deb startup/confirm and rollback preserve user data, without adding an APT repository')
finally:
    fixture.close()
    subprocess.run(['apt-get','-y','purge','cymcphub'],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=180)
    marker.unlink(missing_ok=True)
    if not data_existed:
        try:data.rmdir()
        except OSError:pass
assert subprocess.run(['dpkg-query','-W','cymcphub'],capture_output=True).returncode!=0
(work/'report.json').write_text(json.dumps({'checks':checks,'package_removed_after_test':True},indent=2)+'\n')
print('\n'.join('PASS '+item for item in checks))
