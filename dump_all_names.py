import sys, os, struct

a_path = os.path.join('E:\\', 'SotC-Android', 'boot-linked-android.bin')
b_path = os.path.join('E:\\', 'GAMES', 'Projeto R1', 'out', 'boot-linked.bin')

def read_names(path):
    raw = open(path, 'rb').read()
    magic, size, entry, ns, nr, ni, flags = struct.unpack('<8s6Q', raw[:56])
    pos = 56 + 8 + 32 + 8 + 2*56 + 8 + 197*24 + 9*24  # skip to import names
    names = []
    for i in range(ni):
        n = raw[pos:pos+128].split(b'\0', 1)[0].decode('utf-8', 'replace')
        names.append(n)
        pos += 128
    return names

names_a = read_names(a_path)
names_b = read_names(b_path)

print(f"Android: {len(names_a)} names")
print(f"PC:      {len(names_b)} names")

# Find all differences
diffs = []
for i, (na, nb) in enumerate(zip(names_a, names_b)):
    if na != nb:
        diffs.append((i, na, nb))

print(f"\nDiffering names: {len(diffs)}")
for i, na, nb in diffs[:30]:
    print(f"  [{i}] Android: '{na}'")
    print(f"      PC:      '{nb}'")
    print()