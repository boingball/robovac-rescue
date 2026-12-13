#!/usr/bin/env python3
"""samples/RoboVacRescueMenuLow.8svx: the short menu tune at half its rate
(8287 -> 4143 Hz, about 156 KB), the way mainmusic-lo.8svx is stored. The
game falls back to it when there is no room for the others (a 1 MB A500).
A small low-pass (a 9-tap windowed sinc at the new Nyquist) comes before
the decimation, so nothing folds back."""
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "samples" / "RoboVacRescueMenuShort.8svx"
OUT = ROOT / "samples" / "RoboVacRescueMenuLow.8svx"


def chunks(data):
    p = 12
    while p + 8 <= len(data):
        cid, ln = data[p:p + 4], struct.unpack(">I", data[p + 4:p + 8])[0]
        yield cid, data[p + 8:p + 8 + ln]
        p += 8 + ln + (ln & 1)


def main():
    data = SRC.read_bytes()
    vhdr = body = None
    for cid, payload in chunks(data):
        if cid == b"VHDR":
            vhdr = payload
        elif cid == b"BODY":
            body = payload
    one, rep, hi, rate, octaves, comp, volume = struct.unpack(">IIIHBBI", vhdr[:20])
    samples = [b - 256 if b > 127 else b for b in body]
    taps = [0.0] * 9
    for k in range(9):
        n = k - 4
        sinc = 0.5 if n == 0 else math.sin(math.pi * n / 2) / (math.pi * n)
        taps[k] = sinc * (0.54 + 0.46 * math.cos(math.pi * n / 4))
    total = sum(taps)
    taps = [t / total for t in taps]
    out = []
    for i in range(0, len(samples), 2):
        acc = 0.0
        for k, t in enumerate(taps):
            j = i + k - 4
            if 0 <= j < len(samples):
                acc += t * samples[j]
        out.append(max(-128, min(127, round(acc))))
    new_body = bytes(v & 255 for v in out)
    if len(new_body) & 1:
        new_body += b"\0"
    new_vhdr = struct.pack(">IIIHBBI", len(new_body), 0, 32, rate // 2, 1, 0, volume)
    form = b"8SVX" + b"VHDR" + struct.pack(">I", 20) + new_vhdr + b"BODY" + struct.pack(">I", len(new_body)) + new_body
    OUT.write_bytes(b"FORM" + struct.pack(">I", len(form)) + form)
    print(OUT, OUT.stat().st_size, "bytes at", rate // 2, "Hz")


if __name__ == "__main__":
    main()
