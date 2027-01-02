"""Small writer for the AVM1 HUD's single-frame sprites and native vector paths.

Art uses design pixels. Each M starts a new contour. L and Q are the two
native Flash edge types. Closed paths in one shape use even/odd fill.
"""
import math
import re
import struct


def u16(n):
    return struct.pack("<H", n)


def tag(code, data=b""):
    length = len(data)
    if length < 63:
        return u16((code << 6) | length) + data
    return u16((code << 6) | 63) + struct.pack("<I", length) + data


def width(values):
    return 1 + max(abs(v).bit_length() for v in values)


class Bits:
    def __init__(self):
        self.bits = ""

    def put(self, n, value):
        self.bits += f"{value & ((1 << n) - 1):0{n}b}"

    def coords(self, *values):
        n = width(values)
        self.put(5, n)
        for value in values:
            self.put(n, value)

    def bytes(self):
        padded = self.bits + "0" * (-len(self.bits) % 8)
        return int(padded, 2).to_bytes(len(padded) // 8, "big")


def rectangle(x0, x1, y0, y1):
    bits = Bits()
    bits.coords(x0, x1, y0, y1)
    return bits.bytes()


def matrix(x, y, scale=1, angle=0, aspect=1):
    a = math.radians(angle)
    c = round(65536 * scale * math.cos(a))
    s = round(65536 * scale * math.sin(a))
    bits = Bits()
    bits.put(1, 1)
    bits.coords(round(c * aspect), c)
    bits.put(1, int(bool(s)))
    if s:
        bits.coords(round(s * aspect), -s)
    bits.coords(round(x * 20), round(y * 20))
    return bits.bytes()


def rgba(color):
    return bytes.fromhex(color + "ff" if len(color) == 6 else color)


def fill_style(color, y0, y1):
    if not color:
        return b"\x00"
    if isinstance(color, str):
        return b"\x01\x00" + rgba(color)
    # Vertical linear gradient. Flash gradient space is [-16384,16384].
    m = matrix(0, (y0 + y1) / 40, (y1 - y0) / 32768, 90)
    stops = b"".join(bytes([round(255 * p)]) + rgba(c) for p, c in color)
    return b"\x01\x10" + m + bytes([len(color)]) + stops


def path(d):
    """Read absolute SVG M, L, H, V, Q, Z. Coordinates stay in twips."""
    tokens = iter(re.findall(r"[MLHVQZ]|-?(?:\d+(?:\.\d*)?|\.\d+)", d))

    def number():
        return round(float(next(tokens)) * 20)

    for command in tokens:
        control = ()
        if command == "Z":
            x, y = start
        else:
            if command == "Q":
                control = (number(), number())
            if command != "V":
                x = number()
            if command != "H":
                y = number()
            if command == "M":
                start = (x, y)
        yield (command, *control, x, y)


def geometry(d, fill, stroke):
    edges = list(path(d))
    xs = [x for _, *points in edges for x in points[::2]]
    ys = [y for _, *points in edges for y in points[1::2]]
    y0, y1 = min(ys), max(ys)
    pad = math.ceil(10 * stroke[0]) if stroke else 0
    bounds = rectangle(min(xs) - pad, max(xs) + pad, y0 - pad, y1 + pad)
    styles = fill_style(fill, y0, y1)
    styles += b"\x01" + u16(round(20 * stroke[0])) + rgba(stroke[1]) if stroke else b"\x00"
    bits = Bits()
    bits.put(4, int(bool(fill)))
    bits.put(4, int(bool(stroke)))
    for command, *control, x, y in edges:
        if command == "M":
            bits.put(6, 1 | (4 if fill else 0) | (8 if stroke else 0))
            bits.coords(x, y)
            if fill:
                bits.put(1, 1)
            if stroke:
                bits.put(1, 1)
        elif control or (x, y) != (px, py):
            if control:
                cx, cy = control
                delta = (cx - px, cy - py, x - cx, y - cy)
            else:
                delta = (x - px, y - py)
            n = max(2, width(delta))
            assert n <= 17
            bits.put(2, 2 if control else 3)
            bits.put(4, n - 2)
            if not control:
                bits.put(1, 1)  # general straight edge
            for v in delta:
                bits.put(n, v)
        px, py = x, y
    bits.put(6, 0)
    return bounds + styles + bits.bytes()


def place(depth, ref, name="", x=0, y=0, scale=1, angle=0, aspect=1):
    flags = 6 | (32 if name else 0)
    data = bytes([flags]) + u16(depth) + u16(ref) + matrix(x, y, scale, angle, aspect)
    return tag(26, data + (name.encode("ascii") + b"\0" if name else b""))


class Movie:
    def __init__(self):
        self.definitions = []
        self.next_id = 2  # reserve ID 1 for the widget script

    def define(self, kind, data, ref=None):
        if ref is None:
            ref = self.next_id
            self.next_id += 1
        self.definitions.append(tag(kind, u16(ref) + data))
        return ref

    def shape(self, d, fill=None, stroke=None):
        return self.define(32, geometry(d, fill, stroke))

    def sprite(self, *layers, widget=False):
        placements = b"".join(place(i, *layer) for i, layer in enumerate(layers, 1))
        action = tag(12, b"\x07\x00") if widget else b""  # replaced by the AS2 compiler
        data = u16(1) + placements + action + tag(1) + tag(0)
        return self.define(39, data, 1 if widget else None)

    def encode(self):
        frame = rectangle(0, 1280 * 20, 0, 720 * 20) + u16(30 << 8) + u16(1)
        main = place(1, 1, "widget") + tag(1) + tag(0)
        attributes = tag(69, b"\0" * 4)  # SWF 8, AVM1, no network or metadata
        body = frame + attributes + b"".join(self.definitions) + main
        return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body
