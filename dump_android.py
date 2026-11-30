import struct

path = 'boot-linked-android.bin'
raw = open(path,'rb').read()
magic, size, entry, ns, nr, ni, flags = struct.unpack('<8s6Q', raw[:56])
print('magic',magic,'size',size,'entry',hex(entry),'ns',ns,'nr',nr,'ni',ni,'flags',flags)
pos = 56
procparam = struct.unpack('<Q', raw[pos:pos+8])[0]
pos += 8
print('procparam', hex(procparam))
main_tls = struct.unpack('<4Q', raw[pos:pos+32])
pos += 32
print('main_tls', [hex(x) for x in main_tls])
mod_count = struct.unpack('<Q', raw[pos:pos+8])[0]
pos += 8
print('module_count', mod_count)
for i in range(mod_count):
    m = struct.unpack('<7Q', raw[pos:pos+56]); pos += 56
    print(f'  module {i}: base={m[0]:#x} size={m[1]:#x} init={m[2]:#x} tls_addr={m[3]:#x} tls_memsz={m[4]:#x} tls_filesz={m[5]:#x} tls_module={m[6]}')
bind_count = struct.unpack('<Q', raw[pos:pos+8])[0]
pos += 8
print('bind_count', bind_count)
for i in range(bind_count):
    b = struct.unpack('<3Q', raw[pos:pos+24]); pos += 24
    if i < 5: print(f'  binding {i}: import_idx={b[0]} addr={b[1]:#x} kind={b[2]}')
print('segments:')
for i in range(ns):
    s = struct.unpack('<3Q', raw[pos:pos+24]); pos += 24
    print(f'  seg {i}: addr={s[0]:#x} size={s[1]:#x} flags={s[2]:#x}')
names = []
for i in range(ni):
    n = raw[pos:pos+128].split(b'\0',1)[0].decode('utf-8','replace')
    names.append(n); pos += 128
print('sample names:', [n.encode('ascii','replace').decode() for n in names[:5]])
for i in range(nr):
    pos += 32
print('pos after relocs', pos, 'file size', len(raw), 'image', size)