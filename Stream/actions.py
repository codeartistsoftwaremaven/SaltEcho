"""Edges live longer than a file replacement. Each reset starts a new sequence."""
class Actions:
    def __init__(self, fields):
        self.held = bool(int(fields[9])) if len(fields)>9 else bool(len(fields)>1 and int(fields[1]) & 128)
        self.load = bool(int(fields[10])) if len(fields)>10 else bool(len(fields)>1 and int(fields[1]) & 512)
        self.serial = int(fields[7]) if len(fields)>7 else 0
        self.tail = fields[8].strip('-') if len(fields)>8 else ''

    def sample(self, keys, use, reset, active=True):
        # A timeout zeroes UE movement, but cannot prove a physical key-up.
        if not active:
            return
        vault = bool(keys & 128)
        load = bool(keys & 512)
        if reset:
            self.serial, self.tail = 0, ''
        else:
            for edge in ('L' if load and not self.load else '') + ('V' if vault and not self.held else '') + ('E' if use else ''):
                self.serial += 1
                self.tail = (self.tail + edge)[-128:]
        self.held, self.load = vault, load

    def suffix(self):
        return '%d %s' % (self.serial, self.tail or '-')
