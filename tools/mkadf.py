#!/usr/bin/env python3
"""A bootable Amiga floppy (an 880K OFS .adf) that runs one program.

    tools/mkadf.py [--hd] [--ffs] [--args "OPTIONS"] OUT.adf NAME EXE [FILE...]

The disk, called NAME, has EXE on it as NAME and an s/startup-sequence that
runs it, so it starts when the disk boots (Kickstart 1.3 and up), and any
FILEs beside it.  The boot block is the standard one an AmigaDOS install
writes: it finds dos.library and hands over to it.

The layout is the Original File System's, as the ADF FAQ gives it: 1760
blocks of 512 bytes, the boot block in blocks 0 and 1, the root directory
in block 880 with the bitmap of free blocks after it, a header block for
each file and directory, data blocks of 488 bytes (each with a 24-byte
header of its own), and extension blocks once a file has more than 72.

--ffs makes a Fast File System disk instead (DOS\1): the same layout, but
data blocks are a plain 512 bytes, so about 5% more fits. Kickstart 2.0
and up boot it (1.3 cannot).

--hd makes a high-density disk (1.76 MB, 3520 blocks, the root in block
1760), which Kickstart 2.05 and up read from an HD drive (or a Gotek set
to report one: FlashFloppy's "interface = amiga").

A FILE given as DEST=SOURCE goes to DEST on the disk, its drawers made as
needed (sounds/fx/01_shot.8svx=sounds/fx/01_shot.8svx).

--args puts OPTIONS after the program in the startup-sequence (an edition
of the disk that starts in a chosen mode), and, when NAME.info is among the
FILEs, into that icon's ToolTypes too, one word each, so the program starts
the same way from Workbench.
"""
import datetime
import os
import struct
import sys

BLOCKS = 1760
BSIZE = 512
ROOT = 880
BITMAP = 881
HT_SIZE = 72                    # hash table entries in a 512-byte block
T_HEADER, T_DATA, T_LIST = 2, 8, 16
ST_ROOT, ST_USERDIR, ST_FILE = 1, 2, -3
OFS_DATA = BSIZE - 24

# the install boot block's code: lea dos(pc),a1; jsr FindResident(a6);
# tst.l d0; beq.s fail; move.l d0,a0; move.l RT_INIT(a0),a0; moveq #0,d0;
# rts; fail: moveq #-1,d0; bra.s rts; dos: "dos.library"
BOOT_CODE = bytes.fromhex("43fa00184eaeffa04a80670a20402068001670004e7570ff60fa") + b"dos.library\0"


def u32(v):
    return v & 0xffffffff


class Disk:
    def __init__(self, name):
        self.img = bytearray(BLOCKS * BSIZE)
        self.used = {0, 1, ROOT, BITMAP}
        self.next = ROOT + 2
        self.name = name
        self.ffs = False
        now = datetime.datetime(2026, 10, 31, 20, 0)
        days = (now - datetime.datetime(1978, 1, 1)).days
        self.date = (days, now.hour * 60 + now.minute, 0)
        self.dirs = {ROOT: [0] * HT_SIZE}    # each directory's hash table
        self.headers = {}                    # block -> its longs, finished at the end

    def alloc(self):
        # from the root outwards, as AmigaDOS does: after it, then before
        if len(self.used) >= BLOCKS - 2:
            sys.exit("mkadf: the floppy is full (%d blocks)" % BLOCKS)
        while self.next in self.used:
            self.next += 1
            if self.next >= BLOCKS:
                self.next = 2
        b = self.next
        self.used.add(b)
        return b

    @staticmethod
    def hash_name(name):
        h = len(name)
        for c in name:
            h = (h * 13 + ord(c.upper())) & 0x7ff
        return h % HT_SIZE

    def link(self, parent, name, block, longs):
        # into the parent's hash table, chained (hash_chain) on a clash
        table = self.dirs[parent]
        h = self.hash_name(name)
        longs[124] = table[h]
        table[h] = block

    @staticmethod
    def put_name(longs, name):
        b = bytes([len(name)]) + name.encode("latin-1")
        b = b.ljust(32, b"\0")
        for i in range(8):
            longs[108 + i] = struct.unpack(">I", b[i * 4:i * 4 + 4])[0]

    def put_date(self, longs, at):
        longs[at], longs[at + 1], longs[at + 2] = self.date

    def mkdir(self, parent, name):
        b = self.alloc()
        longs = [0] * 128
        longs[0] = T_HEADER
        longs[1] = b
        self.put_date(longs, 105)
        self.put_name(longs, name)
        longs[125] = parent
        longs[127] = u32(ST_USERDIR)
        self.link(parent, name, b, longs)
        self.dirs[b] = [0] * HT_SIZE
        self.headers[b] = longs
        return b

    def add_file(self, parent, name, data):
        hdr = self.alloc()
        size = BSIZE if self.ffs else OFS_DATA
        nblocks = max(1, (len(data) + size - 1) // size) if data else 0
        data_blocks = [self.alloc() for _ in range(nblocks)]
        for seq, blk in enumerate(data_blocks):
            if self.ffs:
                # FFS: the data alone, no header or checksum
                chunk = data[seq * BSIZE:(seq + 1) * BSIZE]
                self.img[blk * BSIZE:(blk + 1) * BSIZE] = chunk.ljust(BSIZE, b"\0")
                continue
            chunk = data[seq * OFS_DATA:(seq + 1) * OFS_DATA]
            nxt = data_blocks[seq + 1] if seq + 1 < nblocks else 0
            head = struct.pack(">IIIIII", T_DATA, hdr, seq + 1, len(chunk), nxt, 0)
            blk_bytes = bytearray(head + chunk.ljust(OFS_DATA, b"\0"))
            self.write_block(blk, blk_bytes)
        # the header's table of data blocks, and extension blocks for more
        groups = [data_blocks[i:i + HT_SIZE] for i in range(0, nblocks, HT_SIZE)] or [[]]
        exts = [self.alloc() for _ in groups[1:]]
        longs = [0] * 128
        longs[0] = T_HEADER
        longs[1] = hdr
        longs[2] = len(groups[0])
        longs[4] = data_blocks[0] if data_blocks else 0
        for i, blk in enumerate(groups[0]):
            longs[77 - i] = blk
        longs[81] = len(data)
        self.put_date(longs, 105)
        self.put_name(longs, name)
        longs[125] = parent
        longs[126] = exts[0] if exts else 0
        longs[127] = u32(ST_FILE)
        self.link(parent, name, hdr, longs)
        self.headers[hdr] = longs
        for k, ext in enumerate(exts):
            el = [0] * 128
            el[0] = T_LIST
            el[1] = ext
            el[2] = len(groups[k + 1])
            for i, blk in enumerate(groups[k + 1]):
                el[77 - i] = blk
            el[125] = hdr
            el[126] = exts[k + 1] if k + 1 < len(exts) else 0
            el[127] = u32(ST_FILE)
            self.headers[ext] = el
        return hdr

    def write_block(self, blk, data, csum_at=5):
        # the checksum makes the block's longs sum to 0
        longs = list(struct.unpack(">128I", bytes(data)))
        longs[csum_at] = 0
        longs[csum_at] = u32(-sum(longs))
        self.img[blk * BSIZE:(blk + 1) * BSIZE] = struct.pack(">128I", *longs)

    def finish(self):
        # directories' hash tables into their headers
        for d, table in self.dirs.items():
            if d == ROOT:
                continue
            for i in range(HT_SIZE):
                self.headers[d][6 + i] = table[i]
        for blk, longs in self.headers.items():
            self.write_block(blk, struct.pack(">128I", *[u32(x) for x in longs]))
        # the root
        root = [0] * 128
        root[0] = T_HEADER
        root[3] = HT_SIZE
        for i in range(HT_SIZE):
            root[6 + i] = self.dirs[ROOT][i]
        root[78] = 0xffffffff               # the bitmap is valid
        root[79] = BITMAP
        self.put_date(root, 105)
        self.put_name(root, self.name)
        self.put_date(root, 118)
        self.put_date(root, 121)
        root[127] = ST_ROOT
        self.write_block(ROOT, struct.pack(">128I", *[u32(x) for x in root]))
        # the bitmap: a bit a block from block 2, set where it's free
        bm = [0] * 128
        for b in range(2, BLOCKS):
            if b not in self.used:
                i = b - 2
                bm[1 + i // 32] |= 1 << (i % 32)
        self.write_block(BITMAP, struct.pack(">128I", *bm), csum_at=0)
        # the boot block
        boot = bytearray(1024)
        boot[0:4] = b"DOS\1" if self.ffs else b"DOS\0"
        boot[8:12] = struct.pack(">I", ROOT)
        boot[12:12 + len(BOOT_CODE)] = BOOT_CODE
        s = 0
        for i in range(0, 1024, 4):
            s += struct.unpack(">I", boot[i:i + 4])[0]
            if s > 0xffffffff:
                s = (s & 0xffffffff) + 1
        boot[4:8] = struct.pack(">I", u32(~s))
        self.img[0:1024] = boot
        return bytes(self.img)


def with_tooltypes(icon, words):
    """The .info file icon with words as its ToolTypes (it must have none yet).

    A .info file is the DiskObject (78 bytes), the DrawerData if any, the
    gadget's Image(s) (20 bytes each, then their planes), the DefaultTool
    string if any, then the ToolTypes (a longword (n+1)*4, then each string
    as a length and its bytes with the NUL), and then anything later (tool
    window, DrawerData2, an OS 3.5 colour icon) unchanged.
    """
    if icon[:4] != bytes.fromhex("e3100001"):
        sys.exit("mkadf: not a Workbench icon")
    gadget_render, select_render = struct.unpack(">II", icon[22:30])
    default_tool, tool_types = struct.unpack(">II", icon[50:58])
    drawer_data = struct.unpack(">I", icon[66:70])[0]
    if tool_types:
        sys.exit("mkadf: the icon already has ToolTypes")
    at = 78 + (56 if drawer_data else 0)
    for render in (gadget_render, select_render):
        if render:
            width, height, depth = struct.unpack(">HHH", icon[at + 4:at + 10])
            has_data = struct.unpack(">I", icon[at + 10:at + 14])[0]
            at += 20 + (((width + 15) // 16) * 2 * height * depth if has_data else 0)
    if default_tool:
        at += 4 + struct.unpack(">I", icon[at:at + 4])[0]
    block = struct.pack(">I", (len(words) + 1) * 4)
    for word in words:
        text = word.encode() + b"\0"
        block += struct.pack(">I", len(text)) + text
    patched = bytearray(icon[:at] + block + icon[at:])
    struct.pack_into(">I", patched, 54, 1)   # do_ToolTypes: present
    return bytes(patched)


def main():
    global BLOCKS, ROOT, BITMAP
    args = sys.argv[1:]
    hd = bool(args) and args[0] == "--hd"
    if hd:
        args = args[1:]
        BLOCKS, ROOT, BITMAP = 3520, 1760, 1761
    ffs = bool(args) and args[0] == "--ffs"
    if ffs:
        args = args[1:]
    options = ""
    if len(args) > 1 and args[0] == "--args":
        options, args = " " + args[1], args[2:]
    if len(args) < 3:
        sys.exit(__doc__)
    out, name, exe = args[0], args[1], args[2]
    disk = Disk(name)
    disk.ffs = ffs
    sdir = disk.mkdir(ROOT, "s")
    disk.add_file(sdir, "startup-sequence", ("; " + name + ", Ami3D\n" + name + options + "\n").encode())
    with open(exe, "rb") as f:
        disk.add_file(ROOT, name, f.read())
    drawers = {"": ROOT}
    for extra in args[3:]:
        dest, _, source = extra.partition("=")
        if not source:
            dest, source = os.path.basename(extra), extra
        parts = dest.split("/")
        for i in range(1, len(parts)):
            path = "/".join(parts[:i])
            if path not in drawers:
                drawers[path] = disk.mkdir(drawers["/".join(parts[:i - 1])], parts[i - 1])
        with open(source, "rb") as f:
            data = f.read()
        if options and dest == name + ".info":
            data = with_tooltypes(data, options.split())
        disk.add_file(drawers["/".join(parts[:-1])], parts[-1], data)
    img = disk.finish()
    with open(out, "wb") as f:
        f.write(img)
    print("mkadf: %s: %s (%s%s), %d of %d blocks used" % (out, name, "HD " if hd else "", "FFS" if ffs else "OFS",
                                                       len(disk.used), BLOCKS))


if __name__ == "__main__":
    main()
