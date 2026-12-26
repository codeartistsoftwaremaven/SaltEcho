"""Exercise short taps between UE ticks, holds, overwritten files and resets."""
import unittest
from actions import Actions


class MailboxTest(unittest.TestCase):
    def test_chart_tap_and_hold(self):
        a=Actions([])
        for _ in range(5):
            a.sample(32,0,0)
            a.sample(0,0,0,False)
            a=Actions(['0']*7+a.suffix().split()+['0','0',str(int(a.follow))])
        self.assertEqual(a.tail,'F')
        a.sample(0,0,0)
        a.sample(32,0,0)
        a.sample(0,0,0)
        self.assertEqual(a.tail,'FF')

    def test_edges(self):
        for taps in ("V","E","EE","EEE","VV","VE","EV","VEV","VEEV","EEVEV","VVV","EEEEEE",
                     "EVEVEV","VVEEVV","EEEEV","VEEEEV"):
            a=Actions([])
            for edge in taps:
                a.sample(128 if edge=='V' else 0,edge=='E',False)
                if edge=='V':
                    for _ in range(5):a.sample(128,False,False)
                a.sample(0,False,False)
            self.assertEqual(a.tail,taps)
            self.assertEqual(a.serial,len(taps))
            # Restarting the web service must keep the current journal.
            self.assertEqual(Actions(['0']*7+a.suffix().split()).suffix(),a.suffix())

    def test_dropout(self):
        a=Actions([])
        a.sample(128,0,0)
        for _ in range(4):
            a.sample(0,0,0,False)
            a=Actions(['0']*7+a.suffix().split()+[str(int(a.held))])
            a.sample(128,0,0)
            self.assertEqual(a.tail,'V')
        a.sample(0,0,0)
        a.sample(128,0,0)
        self.assertEqual(a.tail,'VV')

    def test_quick_load(self):
        for bits in range(128):
            a=Actions([])
            expected=''
            for i in range(7):
                key=512 if (bits>>i)&1 else 128
                expected+='L' if key==512 else 'V'
                a.sample(key,0,0)
                a.sample(0,0,0,False)
                a=Actions(['0']*7+a.suffix().split()+[str(int(a.held)),str(int(a.load))])
                a.sample(key,0,0)
                a.sample(0,0,0)
            self.assertEqual((a.serial,a.tail),(7,expected))
            a.sample(512,0,1)
            a.sample(512,0,0)
            self.assertEqual(a.suffix(),'0 -')

    def test_epoch(self):
        a=Actions([])
        a.sample(128,1,0)
        a.sample(0,0,0,False)
        self.assertEqual(a.tail,'VE')
        a.sample(128,1,1)
        a.sample(128,0,0)
        self.assertEqual(a.suffix(),'0 -')
        for _ in range(300):a.sample(0,1,0)
        self.assertEqual((a.serial,len(a.tail)),(300,128))


if __name__=='__main__':
    unittest.main()
