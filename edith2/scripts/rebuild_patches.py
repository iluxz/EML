"""
Rebuild patches - restrict NaN patches to tangent/normal functions only.
"""
import struct
import shutil

DLL = r'D:\edith2\haydee.dll'
ORIG = r'D:\edith2\haydee.dll.orig'

shutil.copy2(ORIG, DLL)
with open(DLL, 'rb') as f:
    data = bytearray(f.read())

# ═══════════════════════════════════════════════════════════════
# 1. CREATE_ALWAYS -> OPEN_ALWAYS
# ═══════════════════════════════════════════════════════════════

ca_6a = [0x1A968B, 0x1A96DB, 0x0EDE4F, 0x0FECFB, 0x0FEDAB, 0x0FFC3E, 0x0FFDDE, 0x138556]
ca_val = [0xFFB60, 0xFFD00]

for offset in ca_6a:
    if data[offset] == 0x6A and data[offset+1] == 0x02:
        data[offset+1] = 0x04

for offset in ca_val:
    if data[offset] == 0x02:
        data[offset] = 0x04

print('CREATE_ALWAYS: 10 patches applied')

# ═══════════════════════════════════════════════════════════════
# 2. NaN zero-check cave
# ═══════════════════════════════════════════════════════════════

text_raw = 0x400
text_size = 0x23E400

# Find cave
cave = None
i = text_raw
while i < text_raw + text_size:
    if data[i] == 0xCC:
        start = i
        while i < text_raw + text_size and data[i] == 0xCC:
            i += 1
        if i - start >= 64:
            cave = start
            break
    else:
        i += 1

if not cave:
    print('ERROR: No code cave!')
    exit(1)

print(f'Code cave: 0x{cave:06X}')

# Cave code (call/ret compatible)
cave_code = bytearray()
cave_code += b'\x5B'          # pop ebx (save return address)
cave_code += b'\x83\xC4\x04'  # add esp, 4 (remove argument)
cave_code += b'\xD9\xE4'      # ftst (compare st(0) with 0)
cave_code += b'\xDF\xE0'      # fnstsw ax
cave_code += b'\x9E'          # sahf
cave_code += b'\x75\x06'      # jnz +6 (skip if not zero)
cave_code += b'\xDD\xD8'      # fstp st(0) (pop 0.0)
cave_code += b'\xD9\xE8'      # fld1 (push 1.0)
cave_code += b'\xEB\x01'      # jmp +1 (skip nop)
cave_code += b'\x90'          # nop (jnz target)
cave_code += b'\xD9\xE8'      # fld1 (original instruction)
cave_code += b'\x53'          # push ebx (return address)
cave_code += b'\xC3'          # ret

for j, b in enumerate(cave_code):
    data[cave + j] = b

print(f'Cave code: {len(cave_code)} bytes')

# ═══════════════════════════════════════════════════════════════
# 3. NaN patches - ONLY in tangent/normal functions
# ═══════════════════════════════════════════════════════════════

# Tangent/normal functions (file offsets and sizes):
# hdTriangleTangent:  file 0x14BD30, size 974
# hdTriangleBinormal: file 0x14C100, size 1006
# GenerateTangents:   file 0x152DB0, size 808
# Plus nearby normal/tangent functions in the same area

# Define search ranges (file offsets) for tangent/normal code
ranges = [
    (0x14BD00, 0x14D200),  # hdTriangleTangent, hdTriangleBinormal, hdTriangleNormal area
    (0x152D00, 0x153200),  # GenerateTangents area
]

PATTERN = b'\xD9\xE8\x83\xC4\x04\xDE\xF1'
patches = []

for start, end in ranges:
    for i in range(start, min(end, text_raw + text_size) - len(PATTERN)):
        if data[i:i+len(PATTERN)] == PATTERN:
            patches.append(i)

print(f'\nFound {len(patches)} NaN patches in tangent/normal functions')

for p in patches:
    rel = cave - (p + 5)
    rel_bytes = struct.pack('<i', rel)
    
    data[p] = 0xE8  # call rel32
    data[p+1] = rel_bytes[0]
    data[p+2] = rel_bytes[1]
    data[p+3] = rel_bytes[2]
    data[p+4] = rel_bytes[3]
    
    assert data[p+5] == 0xDE and data[p+6] == 0xF1
    
    print(f'  0x{p:06X}: call cave -> return 0x{p+5:06X}')

# ═══════════════════════════════════════════════════════════════
# Write and verify
# ═══════════════════════════════════════════════════════════════

with open(DLL, 'wb') as f:
    f.write(data)

with open(DLL, 'rb') as f:
    v = f.read()

ca_ok = all(v[o+1] == 0x04 for o in ca_6a) and all(v[o] == 0x04 for o in ca_val)
nan_ok = all(v[p] == 0xE8 for p in patches)

print(f'\nCREATE_ALWAYS: {"OK" if ca_ok else "FAIL"}')
print(f'NaN patches: {"OK" if nan_ok else "FAIL"}')
print(f'Total: {10 + len(patches)} patches')
