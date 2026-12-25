"""One distant compressed-air horn, with reflections from the cistern."""
import math
import random
import struct
import wave
from pathlib import Path

rate = 44100
rng = random.Random(173)
samples = []
phase = hiss = 0.
for i in range(int(rate*4.8)):
    t = i/rate
    phase += math.tau*(83 - 5*math.exp(-20*t) + .28*math.sin(10*t) - 2.3*max(t-1.45,0))/rate
    hiss = .89*hiss + rng.uniform(-.03,.03)
    env = (1-math.exp(-8*t))**2 * math.exp(-max(t-1.6,0)*7)
    sound = env*(math.sin(phase)+.51*math.sin(phase*2.006)+.32*math.sin(phase*3.013)
                 + .13*math.sin(phase*4.985) + hiss)
    for delay,gain in ((9923,.32),(18433,.24),(29031,.18)):
        if i>=delay:
            sound += gain*samples[i-delay]
    samples.append(sound)
peak = max(map(abs,samples))
with wave.open(str(Path(__file__).resolve().parents[1]/'Plugins/SaltEcho/Resources/Inbound.wav'),'wb') as out:
    out.setparams((1,2,rate,0,'NONE','not compressed'))
    out.writeframes(b''.join(struct.pack('<h',int(value*26000/peak*min(1,(len(samples)-i-1)/4410)))
                             for i,value in enumerate(samples)))
