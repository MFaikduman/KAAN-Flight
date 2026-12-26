"""Regression checks on the actual JSBSim worker with the game's control inputs."""
from flight import Flight
from math import isfinite

def step(s, seconds, gas=0, bank=0, pitch=0, brake=0, sky=0):
    values = s.run(round(seconds*120), gas, bank, pitch, 0, brake, sky)
    assert len(values) == 44 and all(map(isfinite, values)) and not values[15], values
    assert abs(values[43] - values[36]*(1.4*287.05*(values[25]+273.15))**.5) < .02
    return values

for w in range(4):
    s=Flight()
    a=step(s,97,sky=w)
    assert a[8]>1000 and a[10]>.99
    s.auto=False
    first=step(s,30,1,sky=w)
    slow=step(s,6,1,brake=1,sky=w)
    second=step(s,24,1,sky=w)
    print('Two passes', w, *(round(v[36],3) for v in (first,slow,second)))
    assert first[36]>1>slow[36] and second[36]>1
    start=second[8]
    right=step(s,3,1,.68,sky=w)
    left=step(s,5,1,-.68,sky=w)
    level=step(s,5,1,sky=w)
    assert right[5]>30 and left[5]<-30 and abs(level[5])<3
    climb=step(s,2.6,1,pitch=.45,sky=w)
    descend=step(s,6.5,1,pitch=-.4,sky=w)
    assert climb[13]>5 and descend[13]<-5
    print('Bank, vertical rates', w, *(round(v,1) for v in (right[5],left[5],climb[13],descend[13])))

s=Flight()
s.cruise()
a=step(s,155,1)
print('High',round(a[2]),round(a[36],4),round(a[43]*3.6,1))
assert 1.77<a[36]<1.83 and abs(a[2]-12192)<75
s=Flight()
s.valley=True
for i in range(20):
    a=step(s,60)
    assert 150<a[8]<550
print('Valley metres',round(a[0]))
assert a[0]>235000
