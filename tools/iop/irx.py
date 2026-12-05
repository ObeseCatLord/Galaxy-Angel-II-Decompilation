"""IRX loader: PS2 IOP modules are relocatable ELF files (e_type 0xff80, MIPS-I) with .iopmod, .text/.rodata/.data
and REL sections whose symbol field is 0 (image-relative).  Section addresses in the file already form one
contiguous image based at 0, so 'load at a fixed base' is the identity plus the relocation list; what matters for
matching is which instruction/data words are relocated fields.  Static analysis only; inputs are read-only."""
import struct
from . import mips

R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16 = 2, 4, 5, 6


class Irx:
    def __init__(self, path):
        self.path = path
        b = self.b = open(path, 'rb').read()
        assert b[:4] == b'\x7fELF'
        self.etype, self.machine = struct.unpack_from('<HH', b, 16)
        self.entry, = struct.unpack_from('<I', b, 0x18)
        shoff, = struct.unpack_from('<I', b, 0x20)
        shentsize, shnum, shstr = struct.unpack_from('<HHH', b, 0x2e)
        raw = [struct.unpack_from('<IIIIIIIIII', b, shoff + i * shentsize) for i in range(shnum)]
        so = raw[shstr][4]
        self.sec = {}
        self.order = []
        for i, (n, t, f, addr, off, size, link, info, al, es) in enumerate(raw):
            name = b[so + n:b.index(b'\0', so + n)].decode()
            self.sec[name] = dict(idx=i, type=t, flags=f, addr=addr, off=off, size=size, link=link, info=info, es=es)
            self.order.append(name)
        t = self.sec['.text']
        self.text_size = t['size']
        # image: every SHF_ALLOC section at its address; NOBITS (bss) left as zeros
        end = 0
        for n, s in self.sec.items():
            if s['flags'] & 2:
                end = max(end, s['addr'] + s['size'])
        self.image_size = end
        img = bytearray(end)
        for n, s in self.sec.items():
            if s['flags'] & 2 and s['type'] == 1:
                img[s['addr']:s['addr'] + s['size']] = b[s['off']:s['off'] + s['size']]
        self.image = bytes(img)
        self.text_words = struct.unpack_from('<%dI' % (self.text_size // 4), self.image, 0)
        self.relocs = {}        # image offset -> type
        for n, s in self.sec.items():
            if s['type'] == 9:
                base = 0            # r_offset is already an image offset in IRX files
                for i in range(s['size'] // 8):
                    off, info = struct.unpack_from('<II', b, s['off'] + 8 * i)
                    self.relocs[base + off] = info & 0xff
        self.iopmod()
        self.symbols = self.read_symbols()

    def section_of(self, off):
        for n, s in self.sec.items():
            if s['flags'] & 2 and s['addr'] <= off < s['addr'] + s['size']:
                return n, off - s['addr']
        return None, off

    def iopmod(self):
        s = self.sec['.iopmod']
        self.mod_entry, self.mod_gp, self.mod_text, self.mod_data, self.mod_bss, self.mod_version = \
            struct.unpack_from('<IIIIIH', self.b, s['off'])
        n = self.b[s['off'] + 0x16:s['off'] + 0x16 + 24]
        self.mod_name = n.split(b'\0')[0].decode(errors='replace')

    def read_symbols(self):
        """function/object symbols of a non-stripped module: {name: (value, size, type)}."""
        if '.symtab' not in self.sec:
            return {}
        st, ss = self.sec['.symtab'], self.sec[self.order[self.sec['.symtab']['link']]]
        out = {}
        for i in range(st['size'] // 16):
            nm, val, size, info, other, shndx = struct.unpack_from('<IIIBBH', self.b, st['off'] + 16 * i)
            e = ss['off'] + nm
            name = self.b[e:self.b.index(b'\0', e)].decode(errors='replace')
            out[name] = (val, size, info & 15, info >> 4, shndx)
        return out

    def word(self, off):
        return struct.unpack_from('<I', self.image, off)[0]

    def tables(self):
        """Import and export tables found in .text by their magic words: [(kind, name, version, [entries], off)].
        Imports: 0x41e00000, 0, version, name[8], then stubs (jr ra; li zero,N).  Exports: 0x41c00000, 0, version,
        name[8], then function addresses until the next 0 (the table ends with a zero word)."""
        out = []
        w = self.text_words
        for i in range(0, len(w) - 5):
            if w[i] == 0x41e00000 and w[i + 1] == 0:
                ver = w[i + 2]
                name = struct.pack('<II', w[i + 3], w[i + 4]).split(b'\0')[0].decode(errors='replace')
                j, ents = i + 5, []
                while j + 1 < len(w) and w[j] == 0x03e00008 and (w[j + 1] >> 16) == 0x2400:
                    ents.append((w[j + 1] & 0xffff, 4 * j))
                    j += 2
                out.append(('import', name, ver, ents, 4 * i))
            elif w[i] == 0x41c00000 and w[i + 1] == 0:
                ver = w[i + 2]
                name = struct.pack('<II', w[i + 3], w[i + 4]).split(b'\0')[0].decode(errors='replace')
                j, ents = i + 5, []
                # ordinals are slots; unused slots hold 0.  The table runs up to the next table header (or text end).
                nxt = len(w)
                for k in range(j, len(w) - 1):
                    if w[k] in (0x41e00000, 0x41c00000) and w[k + 1] == 0:
                        nxt = k
                        break
                while j < nxt:
                    ents.append((len(ents), w[j]))
                    j += 1
                out.append(('export', name, ver, ents, 4 * i))
        return out
