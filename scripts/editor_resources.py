"""Convert SCE's Win32 resources to a small portable editor resource bundle.

Only interface data is retained; no executable code, Windows DLLs or APIs.
"""
import struct


class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def take(self, n):
        if n < 0 or self.pos + n > len(self.data):
            raise ValueError('truncated editor resource')
        result = self.data[self.pos:self.pos+n]
        self.pos += n
        return result

    def unpack(self, fmt):
        return struct.unpack(fmt, self.take(struct.calcsize(fmt)))

    def word(self):
        return self.unpack('<H')[0]

    def align(self):
        self.take((-self.pos) % 4)

    def text(self, first=None):
        words = [] if first is None else [first]
        while (c := self.word()):
            words.append(c)
        return struct.pack('<' + 'H'*len(words), *words).decode('utf-16le')

    def field(self):
        c = self.word()
        return '' if c == 0 else '#'+str(self.word()) if c == 0xffff else self.text(c)


def resources(image):
    pe = struct.unpack_from('<I', image, 0x3c)[0]
    count, optional = struct.unpack_from('<H', image, pe+6)[0], struct.unpack_from('<H', image, pe+20)[0]
    rva = struct.unpack_from('<I', image, pe+24+112)[0]
    sections = [struct.unpack_from('<IIII', image, pe+24+optional+i*40+8) for i in range(count)]
    def read(address, n):
        for extent, base, stored, offset in sections:
            if base <= address and address+n <= base+stored:
                return image[offset+address-base:offset+address-base+n]
        raise ValueError('unmapped PE resource')
    def entries(at):
        named, ids = struct.unpack_from('<HH', read(rva+at+12, 4))
        for i in range(named+ids):
            name, target = struct.unpack('<II', read(rva+at+16+i*8, 8))
            if name & 0x80000000:
                where = rva+(name & 0x7fffffff)
                n = struct.unpack('<H', read(where, 2))[0]
                name = read(where+2, n*2).decode('utf-16le')
            else:
                name = str(name)
            yield name, target & 0x7fffffff
    for kind, types in entries(0):
        for name, names in entries(types):
            for language, leaf in entries(names):
                address, size, _, _ = struct.unpack('<IIII', read(rva+leaf, 16))
                yield int(kind), name, int(language), read(address, size)


def convert(image, flight=None):
    out = bytearray(b'SCEGUI01')
    def integer(n):
        out.extend(struct.pack('<I', n & 0xffffffff))
    def text(s):
        b = s.encode('cp1252', errors='replace'); integer(len(b)); out.extend(b)
    def bounds(r):
        for n in r.unpack('<hhhh'): integer(n)
    selected = [(k,n,b) for k,n,l,b in resources(image) if k in (2,4,5,6,9,240)]
    if flight is not None:
        selected.extend((k,"100135",b) for k,n,l,b in resources(flight) if k == 5 and n == "135")
    integer(len(selected))
    for kind, name, data in selected:
        integer(kind); text(name)
        r = Reader(data)
        if kind == 5:
            extended = data[:4] == b'\x01\x00\xff\xff'
            if extended:
                _,_,_,_,style,count = r.unpack('<HHIIIH')
            else:
                style,_,count = r.unpack('<IIH')
            integer(style); bounds(r)
            r.field(); r.field(); text(r.field())
            if style & 64:
                r.word()
                if extended: r.take(4)
                r.text()
            integer(count)
            for _ in range(count):
                r.align()
                if extended: _,_,style = r.unpack('<III')
                else: style,_ = r.unpack('<II')
                integer(style); bounds(r)
                integer(r.unpack('<I')[0] if extended else r.word())
                text(r.field()); text(r.field())
                n=r.word()
                if n: r.take(max(0,n-2))
        elif kind == 4:
            version, offset = r.unpack('<HH')
            if version: raise ValueError('extended menu')
            r.take(offset)
            def menu():
                result = []
                while True:
                    flags = r.word(); command = 0 if flags & 16 else r.word(); title = r.text()
                    children = menu() if flags & 16 else []
                    result.append((flags,command,title,children))
                    if flags & 128: return result
            def write(items):
                integer(len(items))
                for flags,command,title,children in items:
                    integer(flags); integer(command); text(title); write(children)
            write(menu())
        elif kind == 9:
            # Win32 ACCEL resources have a padding WORD: eight bytes, not six.
            if len(data)%8: raise ValueError('unaligned accelerator table')
            integer(len(data)//8)
            for flags,key,command,_ in struct.iter_unpack('<HHHH',data):
                integer(flags); integer(key); integer(command)
        elif kind == 240:
            entries=[]
            while (control := r.word()):
                message,n = r.unpack('<HI')
                entries.append((control,r.take(n).rstrip(b'\0').decode('cp1252')))
            integer(len(entries))
            for control,value in entries: integer(control); text(value)
        elif kind == 6:
            integer(16)
            for i in range(16):
                integer((int(name)-1)*16+i); text(r.take(r.word()*2).decode('utf-16le'))
        elif kind == 2:
            size,w,h,planes,bits,compression = struct.unpack_from('<IiiHHI',data)
            if size < 40 or planes != 1 or bits not in (1,4,8,24) or compression != 0:
                raise ValueError('unexpected editor bitmap')
            count=struct.unpack_from('<I',data,32)[0] or (1<<bits if bits<=8 else 0)
            colours=[data[size+i*4:size+i*4+3][::-1] for i in range(count)]
            start=size+count*4; stride=((w*bits+31)//32)*4
            integer(w); integer(abs(h))
            for y in range(abs(h)):
                row=data[start+(abs(h)-1-y if h>0 else y)*stride:]
                for x in range(w):
                    if bits==24: out.extend(row[x*3:x*3+3][::-1])
                    else:
                        value=(row[x*bits//8] >> (8-bits-(x*bits)%8)) & ((1<<bits)-1)
                        out.extend(colours[value])
    return bytes(out)
