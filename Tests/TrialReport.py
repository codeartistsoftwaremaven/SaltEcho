"""Synthetic checks only. Do not populate the study directory."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from trial_report import validate, rows, first_attempt_rows, rate_text

def sample(group='B',**marks):
    return dict(version='0.9.2',group=group,activeSeconds=99,runs=1,uninterrupted=True,
                secondsToDescent=None,firstSeenSeconds=marks)

a=sample('A',innerBell=10)
b=sample(innerBell=15,descent=36,city=50,mill=80,bothRebuilt=90,ninthShown=98)
b['secondsToDescent']=21
skip=sample(preview=4,mill=23)
skip['uninterrupted']=False
again=sample('A',restart=3)
again.update(uninterrupted=False,runs=2)
data=[a,b,skip,again,sample()]
assert all(map(validate,data))
assert validate(dict(b,version='0.10.0-preview.1'))
assert validate(dict(b,version='0.11.0-preview.1'))
assert validate(dict(b,version='0.12.0-preview.1'))
assert validate(dict(b,version='0.12.1'))
assert validate(dict(b,version='0.13.0'))
assert validate(dict(b,version='0.14.0'))
assert validate(dict(b,version='0.15.0'))
assert validate(dict(b,version='0.16.0'))
assert not validate(dict(b,version='unknown'))
import json, subprocess, tempfile
with tempfile.TemporaryDirectory() as folder:
    paths=[Path(folder)/name for name in ('pilot.json','coast.json')]
    for path,version in zip(paths,('0.9.2','0.10.0-preview.1')):
        path.write_text(json.dumps(dict(b,version=version)))
    cli=[sys.executable,'-B','Tools/trial_report.py','--first-attempt']
    assert subprocess.run(cli+paths[1:],stdout=subprocess.PIPE).returncode==0
    mixed=subprocess.run(cli+paths,stderr=subprocess.PIPE,stdout=subprocess.PIPE)
    assert mixed.returncode==2 and '分开统计' in mixed.stderr.decode()
assert list(rows(data))==[['A',2,1,1,0,None,0,0,0,0,0,0],['B',3,1,1,1,21,1,1,0,1,1,0]]
for bad in [dict(b,secondsToDescent=20),dict(a,name='example'),sample(userId=1),
            sample(chart=float('nan')),dict(skip,uninterrupted=True)]:
    assert not validate(bad)
print('PASS: anonymous report, counts, median, missing episodes, excluded runs and invalid fields')

def interrupted(group,**marks):
    d=sample(group,**marks)
    d.update(uninterrupted=False,runs=2 if 'restart' in marks else 1)
    assert validate(d)
    return d

assert rate_text(0,0)=='—'
assert rate_text(2,1)=='1/2 (50.0%)'
assert rate_text(2,0)=='0/2 (0.0%)'
ok_a=dict(b,group='A')
reset=interrupted('A',innerBell=10,restart=32,descent=80)
example=[ok_a,reset,b,sample(innerBell=10)]
assert [r[3:5] for r in rows(example)]==[[1,1],[2,1]]
assert list(first_attempt_rows(example))==[['A',2,1,1,0,0],['B',2,1,0,1,0]]
cases=[
    interrupted('A',preview=1,innerBell=11,descent=40),
    interrupted('A',restart=9,innerBell=11,descent=40),
    interrupted('A',innerBell=11,descent=40,restart=41),
    interrupted('A',innerBell=11,restart=44),
    interrupted('A',innerBell=11,restart=11),
    interrupted('A',innerBell=11,descent=40,restart=40),
    sample('B'),sample('B',innerBell=0)]
assert list(first_attempt_rows(cases))==[['A',2,1,1,0,2],['B',1,0,0,1,0]]
print('PASS: first attempts survive later resets, with previews, second runs and ties separated')

from trial_report import quay_rows
q0=sample('A',quayHint=1,quayStair=4,quayDeck=10,quayTally=11)
assert not validate(q0)
q1=dict(q0,version='0.15.0')
q2=dict(sample('A',quayStair=3,restart=6),version='0.15.0',uninterrupted=False,runs=2)
assert validate(q1) and validate(q2)
assert list(quay_rows([q1,q2]))==[['A',2,1,2,1,1,0],['B',0,0,0,0,0,0]]
