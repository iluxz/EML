"""Verify NaN patches in haydee.dll."""

with open(r'D:\edith2\haydee.dll', 'rb') as f:
    data = f.read()

# Check cave code
cave = data[0x086A56:0x086A56+24]
print('Cave code:', ' '.join(f'{b:02X}' for b in cave))
print('Expected:  D9 E4 DF E0 9E 75 07 DD D8 D9 E8 EB 03 90 D9 E8 83 C4 04 E9 ...')

# Check all patch locations
locs = [0x14BE62, 0x14C0B7, 0x15307B, 0x14C232, 0x14C4A7, 0x14C5C6, 0x14CDAD, 0x152C60, 0x152D4C]

print('\n=== Patch verification ===')
all_ok = True
for l in locs:
    jmp = data[l] == 0xE9
    fdivp = data[l+5] == 0xDE and data[l+6] == 0xF1
    status = 'OK' if (jmp and fdivp) else 'FAIL'
    if not (jmp and fdivp):
        all_ok = False
    print(f'  0x{l:06X}: jmp={jmp} fdivp={fdivp} [{status}]')

print(f'\n{"ALL 9 PATCHES OK" if all_ok else "SOME PATCHES FAILED"}')

# Also verify CREATE_ALWAYS patches still intact
print('\n=== CREATE_ALWAYS patches ===')
ca_locs = [
    (0x1A968B, '6a'), (0x1A96DB, '6a'),
    (0xFFB60, 'val'), (0xFFD00, 'val'),
    (0x0EDE4F, '6a'), (0x0FECFB, '6a'),
    (0x0FEDAB, '6a'), (0x0FFC3E, '6a'),
    (0x0FFDDE, '6a'), (0x138556, '6a'),
]

ca_ok = True
for offset, kind in ca_locs:
    if kind == '6a':
        val = data[offset + 1]
    else:
        val = data[offset]
    ok = val == 0x04
    if not ok:
        ca_ok = False
    print(f'  0x{offset:06X}: {"OK" if ok else f"FAIL (0x{val:02X})"}')

print(f'\n{"ALL 10 CREATE_ALWAYS OK" if ca_ok else "SOME CREATE_ALWAYS FAILED"}')
