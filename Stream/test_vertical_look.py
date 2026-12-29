"""Run with python3 -B Stream/test_vertical_look.py. No game process required."""
import unittest
from vertical_look import VerticalLook, DEGREES_PER_UNIT, LOW, HIGH, BURST


class LookTest(unittest.TestCase):
    def setUp(self):
        self.filter=VerticalLook()
        self.pitch=6.
        self.seq=self.ack=8005
        self.y=self.base=16926

    def send(self,raw=0,acknowledge=True,center=False):
        state=[0]*16
        state[4],state[14],state[15]=self.pitch,self.ack,5
        snapshot=[' '.join(map(str,state)).encode()]
        old=self.y
        self.y=self.filter.apply(old,raw,5,snapshot,center=center)
        self.seq+=1
        self.filter.record(self.seq,self.y)
        if acknowledge:
            self.pitch=round(self.pitch+(self.y-self.base)*DEGREES_PER_UNIT,3)
            self.ack,self.base=self.seq,self.y
        return self.y-old

    def test_mouse_gain_and_clipping(self):
        self.assertEqual(sum(self.send(-1) for _ in range(14)),-7)
        self.assertEqual(self.send(-1400),-BURST)
        self.assertEqual(self.send(1400),BURST)

    def test_batched_inputs_and_reversal(self):
        for _ in range(16):self.send(-150,False)
        self.send()
        self.assertTrue(LOW<=self.pitch<LOW+.15)
        self.assertEqual(self.send(-1400),0)
        self.assertEqual(self.send(4),2)
        for _ in range(25):self.send(130,False)
        self.send()
        self.assertTrue(HIGH-.15<self.pitch<=HIGH)
        self.assertEqual(self.send(-4),-2)

    def test_flyover_and_center(self):
        self.pitch=52.
        self.assertEqual(self.send(),0)
        self.assertEqual(self.pitch,52.)
        self.send(0,False,center=True)
        self.send(0,False,center=True)
        self.send()
        self.assertLess(abs(self.pitch),.08)

    def test_legacy_and_reset(self):
        for extreme in (-66.,78.):
            self.pitch=extreme
            self.assertEqual(self.send(),0)
            self.assertEqual(self.pitch,extreme)
            self.send(center=True)
            self.assertLess(abs(self.pitch),.08)
        self.assertEqual(self.filter.apply(900,50,6,None),900)
        self.assertEqual(self.filter.apply(900,50,6,[b'0 '*15+b'5']),900)

    def test_bow_optic_uses_its_own_tilt(self):
        def move(raw, free, tilt, fov=12., stage=2, held=True, center=False):
            state=[0]*25
            state[4],state[14],state[15],state[16]=tilt,self.ack,5,free
            state[19],state[20]=fov,stage
            snap=[' '.join(map(str,state)).encode()]
            return self.filter.apply(self.y,raw,5,snap,center=center,scope=held)-self.y
        for free, raw in [(-17.91,-86),(65.94,86)]:
            expected=-BURST if raw<0 else BURST
            self.assertEqual(move(raw,free,free,fov=78.),expected)
            self.assertEqual(move(raw,free,-.62),expected)
            self.assertEqual(move(raw,free,free,fov=86.,stage=0),0)
            self.assertEqual(move(raw,free,free,fov=78.,held=False),0)
        self.assertEqual(move(-200,5.,-16.),0)
        self.assertEqual(move(200,5.,22.),0)
        self.assertEqual(move(4,5.,-16.),2)
        self.assertEqual(move(-4,5.,22.),-2)
        self.assertEqual(move(0,52.,-1.5,center=True),60)
        # Unacknowledged optical input must count against the optical stop.
        self.y=self.base-20
        self.assertEqual(move(-180,5.,-15.5),0)
        self.assertEqual(move(4,5.,-15.5),2)

    def test_room_lens_pitch_and_release(self):
        def step(raw, pitch=-18., held=True, x=24.25, y=-33.1, z=10.49):
            s=[0]*43
            s[4:8]=pitch,x,y,z
            s[14:17]=self.ack,5,-18.
            snapshot=[' '.join(map(str,s)).encode()]
            return self.filter.apply(self.y,raw,5,snapshot,scope=held)-self.y
        self.assertEqual(step(-200,x=18.75),-BURST)
        self.assertEqual(step(-200,held=False),0)
        self.assertEqual(step(-200,y=-29.),0)
        self.assertEqual(step(-200,z=.94),0)
        self.assertEqual(step(-200,-39.98),0)
        self.assertEqual(step(4,-39.98),2)
        self.assertEqual(step(0,-39.98,False),0)
        self.y-=20
        self.assertEqual(step(-200,-37.08),0)

    def test_delayed_frames_do_not_drift(self):
        for _ in range(600):
            self.send(-3,False)
            self.send(3)
        self.assertAlmostEqual(self.pitch,6.,places=3)


if __name__=='__main__':
    unittest.main()
