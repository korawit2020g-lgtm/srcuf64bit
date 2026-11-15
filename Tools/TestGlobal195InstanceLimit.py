"""Exercise the actual native client mutex class across separate processes."""
import json
import re
import subprocess
import uuid
from pathlib import Path
root=Path(__file__).resolve().parents[1]
source=(root/'GameClient/GameClient.cpp').read_bytes()
assert re.search(rb'CInstanceLimit\s+g_limit\(3\)',source)
probe=root/'test-results/Global195-20261028-01/InstanceLimit.exe'
namespace='Global195-instance-test-'+uuid.uuid4().hex
children=[]
def spawn():
    child=subprocess.Popen([str(probe),namespace,'hold'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
    children.append(child)
    result=child.stdout.readline().strip()
    assert result.startswith('ALLOWED '),result
    return child,int(result.split()[1])
try:
    first=[spawn() for _ in range(3)]
    assert sorted(slot for _,slot in first)==[1,2,3]
    fourth=subprocess.run([str(probe),namespace,'once'],capture_output=True,text=True,timeout=5)
    assert fourth.returncode==17 and fourth.stdout.strip()=='LIMIT'
    middle=first[1][0]
    middle.communicate('\n',timeout=5)
    assert middle.returncode==0
    replacement,slot=spawn()
    assert slot==2,slot
    denied=subprocess.run([str(probe),namespace,'once'],capture_output=True,text=True,timeout=5)
    assert denied.returncode==17
    for child in children:
        if child.poll() is None:
            child.communicate('\n',timeout=5)
            assert child.returncode==0
    released=subprocess.run([str(probe),namespace,'once'],capture_output=True,text=True,timeout=5)
    assert released.returncode==0 and released.stdout.strip()=='ALLOWED 1'
    result={'threeConcurrentInstancesAllowed':True,'fourthRejected':True,'releasedSlotReusable':True,
            'replacementDoesNotIncreaseLimit':True,'normalExitReleasesAllSlots':True,
            'implementation':'GameClient/GameClient2.cpp, unmodified native class'}
    (probe.parent/'instance-limit-results.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
    print(json.dumps(result,indent=2))
finally:
    for child in children:
        if child.poll() is None:
            try:child.communicate('\n',timeout=5)
            except subprocess.TimeoutExpired:child.kill();child.wait(timeout=5)
