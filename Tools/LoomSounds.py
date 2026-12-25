"""Synthesize two short mechanical/environmental effects for the east mill."""
import math
import random
import struct
import wave
from pathlib import Path

root = Path(__file__).resolve().parents[1]/'Plugins'/'SaltEcho'/'Resources'
rate = 44100

def render(name, knocks):
    rng = random.Random(905)
    out = [0.] * int(.72*rate)
    for start,amp,res,loss,noise,sweep in knocks:
        for j in range(len(out)-int(start*rate)):
            t = j/rate
            phase = math.tau*t*(res+sweep*t)
            burst = noise*rng.uniform(-1.,1.)*math.exp(-110*t)
            tone = math.sin(phase)+.46*math.sin(2.74*phase)+.14*math.sin(4.37*phase)
            out[int(start*rate)+j] += amp*(burst+tone*math.exp(-loss*t))
    for delay,gain in ((.051,.19),(.093,.12),(.173,.08)):
        n = int(delay*rate)
        for i in range(n,len(out)):
            out[i] += gain*out[i-n]
    scale = 26200/max(map(abs,out))
    with wave.open(str(root/(name+'.wav')),'wb') as w:
        w.setparams((1,2,rate,0,'NONE',''))
        w.writeframes(b''.join(struct.pack('<h',round(x*scale)) for x in out))

if __name__ == '__main__':
    render('Batten',[(0.,.56,432,53,1.,-38),(.046,1.,161,25,.69,-47),(.091,.22,1087,13,.35,0)])
    render('Cistern',[(0.,1.,637,36,.18,4611),(.071,.48,972,51,.14,5560),(.21,.18,481,26,.1,1618)])
