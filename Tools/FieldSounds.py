"""Rebuild the field kit's four short, original mono effects on the build host."""
import math
from pathlib import Path
import random
import struct
import wave

RATE = 44100
BASE = Path(__file__).resolve().parents[1]/'Plugins/SaltEcho/Resources'
rng = random.Random(8401)


def burst(t, start, decay):
    d = t-start
    return (1-math.exp(-d*900))*math.exp(-d/decay) if d > 0 else 0.


def write(name, duration):
    samples = []
    low = mid = air = 0.
    for i in range(int(RATE*duration)):
        t = i/RATE
        noise = rng.uniform(-1, 1)
        low += (noise-low)*.026
        mid += (noise-mid)*.21
        air += (noise-air)*.07
        if name == 'Gravel':
            amp = burst(t, 0., .042)+.66*burst(t, .079, .055)
            value = amp*(low*2.1+.24*mid+.27*math.sin(math.tau*(108-105*t)*t))
            for j in range(6):
                value += .24*noise*burst(t, .039+j*j*.0047, .006)
        elif name == 'Wade':
            value = (low*2.8+.4*mid)*burst(t, .011, .15)+mid*burst(t, .102, .089)
            for j in range(9):
                d = t-.038*j
                value += .09*math.sin(math.tau*(391+154*j+3200*d)*d)*burst(d, 0, .027)
        elif name == 'Clasp':
            value = .6*mid*burst(t, 0., .096)
            for start in (.038, .114):
                for hz in (1264, 2357, 3921):
                    value += .105*math.sin(math.tau*t*hz)*burst(t, start, .043)
        else:
            value = (mid-air)*math.sin(t*math.pi/duration)**2*(.8+.2*math.cos(t*11))
        samples.append(value*min(1., (duration-t)*100))
    scale = 19800/max(map(abs,samples))
    with wave.open(str(BASE/(name+'.wav')), 'wb') as out:
        out.setparams((1,2,RATE,0,'NONE','not compressed'))
        out.writeframes(b''.join(struct.pack('<h',round(x*scale)) for x in samples))


for label, seconds in [('Gravel',.29),('Wade',.48),('Clasp',.31),('Breath',.96)]:
    write(label, seconds)
