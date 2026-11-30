import sys, os

a_path = os.path.join('E:\\', 'SotC-Android', 'boot-linked-android.bin')
b_path = os.path.join('E:\\', 'GAMES', 'Projeto R1', 'out', 'boot-linked.bin')

a = open(a_path, 'rb').read()
b = open(b_path, 'rb').read()
print('Android size:', len(a))
print('PC size:', len(b))
if a == b:
    print('IDENTICAL!')
    sys.exit(0)

diffs = []
for i in range(min(len(a), len(b))):
    if a[i] != b[i]:
        diffs.append(i)
        if len(diffs) >= 40:
            break
print('num differing bytes (first 40):', len(diffs))
for i in diffs:
    start = max(0, i - 8)
    end = min(len(a), i + 8)
    print(f'  off 0x{i:x}: android={a[i]:02x} pc={b[i]:02x}  ctxA={a[start:end].hex()} ctxB={b[start:end].hex()}')
if len(a) != len(b):
    print(f'Length mismatch: {len(a)} vs {len(b)}')
