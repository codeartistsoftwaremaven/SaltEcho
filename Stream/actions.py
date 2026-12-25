"""Edges live longer than a file replacement. Each reset starts a new sequence."""
class Actions:
    def __init__(self, fields):
        self.held = False
        self.serial = int(fields[7]) if len(fields)>7 else 0
        self.tail = fields[8].strip('-') if len(fields)>8 else ''

    def sample(self, keys, use, reset, active=True):
        vault = bool(keys & 128) and active
        if reset:
            self.serial, self.tail = 0, ''
        elif active:
            for edge in ('V' if vault and not self.held else '') + ('E' if use else ''):
                self.serial += 1
                self.tail = (self.tail + edge)[-128:]
        self.held = vault

    def suffix(self):
        return '%d %s' % (self.serial, self.tail or '-')
