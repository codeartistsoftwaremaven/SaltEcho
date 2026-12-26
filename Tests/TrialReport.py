"""Synthetic checks only. Do not populate the study directory."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from trial_report import validate, rows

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
assert list(rows(data))==[['A',2,1,1,0,None,0,0,0,0,0,0],['B',3,1,1,1,21,1,1,0,1,1,0]]
for bad in [dict(b,secondsToDescent=20),dict(a,name='example'),sample(userId=1),
            sample(chart=float('nan')),dict(skip,uninterrupted=True)]:
    assert not validate(bad)
print('PASS: anonymous report, counts, median, missing episodes, excluded runs and invalid fields')
