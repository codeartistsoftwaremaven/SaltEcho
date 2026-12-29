"""Bound the streamed camera before sending the accumulated Y counter to UE."""
from collections import OrderedDict
import math

# UE uses Pitch += DY * .145 and a four-metre camera arm below horizontal.
DEGREES_PER_UNIT = .145
LOW = -18.
HIGH = 66.
GAIN = .5
BURST = 36  # at most 5.22 degrees in a single input report
# Station::Observe uses a separate tilt while the free camera is frozen.
SCOPE_UNIT, SCOPE_LOW, SCOPE_HIGH = .025, -16., 22.


class VerticalLook:
    def __init__(self):
        self.sent = OrderedDict()
        self.fraction = 0.
        self.scoped = False

    def record(self, seq, y):
        self.sent[seq] = y
        if len(self.sent) > 128:
            self.sent.popitem(last=False)

    def apply(self, y, raw, reset, snapshot, center=False, scope=False):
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
        # Q can be held away from the station. Only the perched stage (2)
        # routes input to the scope. Older streams lack these fields.
        scoped = scope and len(state) > 20 and int(state[20]) == 2
        berth = scope and len(state)>42 and int(state[42])==1
        # Avatar coordinates are metres. The lens is allowed only inside the two rooms.
        quay = (scope and len(state)>27 and not int(state[27]) and
                16.<float(state[5])<27. and -34.5<float(state[6])< -31.6 and float(state[7])>10.1)
        scoped = scoped or berth or quay
        if scoped != self.scoped:
            self.scoped = scoped
            self.fraction = 0.
        if berth:
            unit, low, high = .065, -40., 10.
            pitch = float(state[4])
        elif quay:
            unit, low, high = DEGREES_PER_UNIT, -40., HIGH
            pitch = float(state[4])
        elif scoped:
            unit, low, high = SCOPE_UNIT, SCOPE_LOW, SCOPE_HIGH
            if float(state[19]) != 12.:
                # The first Q packet can precede an optical frame. Let UE
                # clamp relative input until the actual lens angle is known.
                if center:
                    return y
                pitch = 0.
            else:
                pitch = float(state[4])
        else:
            unit, low, high = DEGREES_PER_UNIT, LOW, HIGH
            pitch = float(state[16] if len(state)>16 else state[4])
        # Several packets can arrive in one simulation tick. Include unconsumed
        # input, and let the next UE snapshot account for the scripted flyover.
        pitch += (y-self.sent[ack])*unit
        if center:
            # C is the only request to level the camera. Even a delayed,
            # out-of-range estimate cannot recenter an idle client.
            self.fraction = 0.
            return y + round(-pitch/unit)
        if not raw:
            return y
        scaled = raw*GAIN + self.fraction
        whole = round(scaled)
        lower = max(-BURST, math.ceil((low-pitch)/unit))
        upper = min(BURST, math.floor((high-pitch)/unit))
        step = max(lower, min(upper, whole))
        # Discard excess at either stop so reversing direction responds at once.
        self.fraction = scaled-step if lower <= scaled <= upper else 0.
        return y + step
