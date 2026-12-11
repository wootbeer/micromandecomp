"""Reader for 16-bit Windows NE executables (MICRO1.EXE, MICRO1.DLL, WAVEMIX.DLL).

Segments with their relocations (imports by ordinal or name, internal far
references), the entry table, the resident/non-resident names and the
resource table.
"""
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))

RES_TYPES = {1: 'CURSOR', 2: 'BITMAP', 3: 'ICON', 4: 'MENU', 5: 'DIALOG', 6: 'STRING',
             7: 'FONTDIR', 8: 'FONT', 9: 'ACCELERATOR', 10: 'RCDATA', 12: 'GROUP_CURSOR',
             14: 'GROUP_ICON'}


class Segment:
    def __init__(self, num, data, flags, minalloc, relocs):
        self.num = num
        self.data = data
        self.flags = flags
        self.minalloc = minalloc
        # offset of the patched word -> (source type, target)
        # target: ('int', seg, off) | ('ord', module, ordinal) | ('name', module, name)
        self.relocs = relocs

    @property
    def is_data(self):
        return bool(self.flags & 1)


class NE:
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        ne = self.ne = struct.unpack_from('<I', d, 0x3c)[0]
        if d[ne:ne + 2] != b'NE':
            raise ValueError(f'{path}: not an NE executable')
        f = struct.unpack_from('<2sBBHHIHHHHHHHHHHHHHHHHIHHHB', d, ne)
        self.linker = (f[1], f[2])
        self.flags, self.autodata, self.heap, self.stack = f[6], f[7], f[8], f[9]
        self.entry = (f[11], f[10])            # (cs segment, ip)
        enttab, nseg, nmod, nnres = f[3], f[14], f[15], f[16]
        segtab, self.rsrctab, resnam, modref, impnam = f[17], f[18], f[19], f[20], f[21]
        nresoff, align = f[22], f[24]
        self.impnam = ne + impnam

        self.modules = []
        for i in range(nmod):
            o = struct.unpack_from('<H', d, ne + modref + 2 * i)[0]
            self.modules.append(self._pstr(self.impnam + o))

        self.segs = []
        for i in range(nseg):
            off, ln, fl, mn = struct.unpack_from('<HHHH', d, ne + segtab + 8 * i)
            fo = off << align
            ln = ln or 0x10000
            data = bytes(d[fo:fo + ln]) if off else bytes(ln)
            relocs = self._relocs(fo + ln, data) if (fl & 0x100 and off) else {}
            self.segs.append(Segment(i + 1, data, fl, mn, relocs))

        self.entries = {}
        p, ordinal = ne + enttab, 1
        while d[p]:
            cnt, ind = d[p], d[p + 1]
            p += 2
            for _ in range(cnt):
                if ind == 0xff:
                    _, _, sg, of = struct.unpack_from('<BHBH', d, p)
                    p += 6
                    self.entries[ordinal] = (sg, of)
                elif ind:
                    _, of = struct.unpack_from('<BH', d, p)
                    p += 3
                    self.entries[ordinal] = (ind, of)
                ordinal += 1

        self.resident = self._names(ne + resnam)
        self.nonresident = self._names(nresoff, nresoff + nnres)

    def _pstr(self, o):
        return self.d[o + 1:o + 1 + self.d[o]].decode('latin-1')

    def _names(self, p, end=None):
        out = {}
        while (end is None or p < end) and self.d[p]:
            n = self.d[p]
            out[self._pstr(p)] = struct.unpack_from('<H', self.d, p + 1 + n)[0]
            p += 3 + n
        return out

    def _relocs(self, p, data):
        d = self.d
        n = struct.unpack_from('<H', d, p)[0]
        p += 2
        out = {}
        for _ in range(n):
            src, typ, offs, a, b = struct.unpack_from('<BBHHH', d, p)
            p += 8
            kind = typ & 3
            if kind == 0:
                tgt = ('int', a & 0xff, b)
            elif kind == 1:
                tgt = ('ord', self.modules[a - 1], b)
            elif kind == 2:
                tgt = ('name', self.modules[a - 1], self._pstr(self.impnam + b))
            else:
                tgt = ('osfix', a, b)
            o = offs
            # non-additive fixups are chained through the patched words
            for _ in range(0x10000):
                out[o] = (src, tgt)
                if typ & 4:
                    break
                nxt = struct.unpack_from('<H', data, o)[0]
                if nxt == 0xffff or nxt == o:
                    break
                o = nxt
        return out

    def resources(self):
        """[(type, name, bytes)]; names are strings or integer ids."""
        d = self.d
        base = self.ne + self.rsrctab
        shift = struct.unpack_from('<H', d, base)[0]
        p = base + 2
        out = []

        def nm(v):
            return v & 0x7fff if v & 0x8000 else self._pstr(base + v)
        while True:
            tid, cnt, _ = struct.unpack_from('<HHI', d, p)
            p += 8
            if tid == 0:
                break
            t = nm(tid)
            for _ in range(cnt):
                off, ln, _, rid, _, _ = struct.unpack_from('<HHHHHH', d, p)
                p += 12
                out.append((RES_TYPES.get(t, t), nm(rid), d[off << shift:(off + ln) << shift]))
        return out


def load_ordinals():
    """(module, ordinal) -> name, for the imports the game uses."""
    out = {}
    for line in open(os.path.join(HERE, 'win16_ordinals.txt')):
        line = line.split('#')[0].split()
        if len(line) == 3:
            out[(line[0], int(line[1]))] = line[2]
    return out


def load_symbols(path):
    """symbols file: 'seg:off name [comment]' -> {(seg, off): name}"""
    out = {}
    if path and os.path.exists(path):
        for line in open(path):
            line = line.split('#')[0].split()
            if len(line) >= 2 and ':' in line[0]:
                s, o = line[0].split(':')
                out[(int(s), int(o, 16))] = line[1]
    return out
