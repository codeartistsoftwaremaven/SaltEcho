"""Bound the streamed camera before sending the accumulated Y counter to UE."""
from collections import OrderedDict
import math

# UE uses Pitch += DY * .145 and a four-metre camera arm below horizontal.
DEGREES_PER_UNIT = .145
LOW = -18.
HIGH = 66.
GAIN = .5
BURST = 36  # at most 5.22 degrees in a single input report


class VerticalLook:
    def __init__(self):
        self.sent = OrderedDict()
        self.fraction = 0.

    def record(self, seq, y):
        self.sent[seq] = y
        if len(self.sent) > 128:
            self.sent.popitem(last=False)

    def apply(self, y, raw, reset, snapshot, center=False):
        """Return an absolute input counter. Never integrate against a stale view."""
        if not snapshot:
            return y
        state = snapshot[0].split()
        if int(state[15]) != reset:
            # Reset consumes the entire packet and assigns the spawn pitch itself.
            self.fraction = 0.
            return y
        ack = int(state[14])
        if not self.sent:
            self.record(ack, y)
        if ack not in self.sent:
            # Wait for UE if it has fallen more than 128 reports behind.
            return y
        # Several packets can arrive in one simulation tick. Include unconsumed
        # input, and let the next UE snapshot account for the scripted flyover.
        pitch = float(state[16] if len(state)>16 else state[4]) + (y-self.sent[ack])*DEGREES_PER_UNIT
        if center:
            # C is the only request to level the camera. Even a delayed,
            # out-of-range estimate cannot recenter an idle client.
            self.fraction = 0.
            return y + round(-pitch/DEGREES_PER_UNIT)
        if not raw:
            return y
        scaled = raw*GAIN + self.fraction
        whole = round(scaled)
        lower = max(-BURST, math.ceil((LOW-pitch)/DEGREES_PER_UNIT))
        upper = min(BURST, math.floor((HIGH-pitch)/DEGREES_PER_UNIT))
        step = max(lower, min(upper, whole))
        # Discard excess at either stop so reversing direction responds at once.
        self.fraction = scaled-step if lower <= scaled <= upper else 0.
        return y + step
