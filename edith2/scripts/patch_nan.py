"""
Patch hdTriangleTangent and GenerateTangents to prevent NaN.
Injects zero-check after sqrt calls in haydee.dll.

The bug: sqrt(0) = 0, then 1/0 = Inf, then 0*Inf = NaN.
The fix: if sqrt == 0, replace with 1.0 before division.
"""

import struct
import shutil

DLL = r'D:\edith2\haydee.dll'
ORIG = r'D:\edith2\haydee.dll.orig'

# Backup
shutil.copy2(DLL, DLL + '.nanpatch_backup')

with open(DLL, 'rb') as f:
    data = bytearray(f.read())

# ── Code cave at file offset 0x086A56 ──────────────────────────
# We'll write the zero-check injection here
CAVE = 0x086A56

# Injection code (x86):
# After sqrt call, st(0) = sqrt result
# Check if st(0) == 0, if so replace with 1.0
# Then execute original: fld1; add esp,4; (then jump back to fdivp)
#
# Assembly:
#   ftst           ; compare st(0) with 0
#   fnstsw ax      ; store FPU status
#   sahf           ; load into flags (ZF=1 if st(0)==0)
#   jnz not_zero   ; if not zero, skip
#   fstp st(0)     ; pop the 0.0
#   fld1           ; push 1.0
#   jmp continue
# not_zero:
#   nop            ; (jnz target)
# continue:
#   fld1           ; push 1.0 (original)
#   add esp, 4     ; clean up (original)
#   jmp back       ; jump to fdivp instruction

injection = bytearray()

# ftst (D9 E4)
injection += b'\xD9\xE4'
# fnstsw ax (DF E0)
injection += b'\xDF\xE0'
# sahf (9E)
injection += b'\x9E'
# jnz +7 (75 07) -> jumps over fstp+fld1+jmp (2+2+2=6 bytes) + 1 byte pad
injection += b'\x75\x07'
# fstp st(0) (DD D8) - pop the 0.0
injection += b'\xDD\xD8'
# fld1 (D9 E8) - push 1.0
injection += b'\xD9\xE8'
# jmp +3 (EB 03) -> jumps to fld1 after the not_zero label
injection += b'\xEB\x03'
# nop (90) - padding for jnz target alignment
injection += b'\x90'
# fld1 (D9 E8) - original instruction
injection += b'\xD9\xE8'
# add esp, 4 (83 C4 04) - original instruction
injection += b'\x83\xC4\x04'
# jmp back (E9 XX XX XX XX) - jump to fdivp location
# This will be filled in per-patch-location since each has a different return address
jmp_back_offset = len(injection)
injection += b'\xE9\x00\x00\x00\x00'  # placeholder

cave_code = bytes(injection)
cave_size = len(cave_code)

print(f'Cave code: {cave_size} bytes at 0x{CAVE:06X}')

# Write cave code
for i, b in enumerate(cave_code):
    data[CAVE + i] = b

# ── Patch locations ─────────────────────────────────────────────
# Each location: replace D9 E8 83 C4 04 (fld1 + add esp,4) with jmp to cave
# The fdivp instruction (DE F1) stays in place - we jump back to it

# Locations found from binary analysis:
# 1. hdTriangleTangent first division: file 0x14BE63
# 2. hdTriangleTangent second division: file 0x14C0B7  
# 3. GenerateTangents division: file 0x15307B
# 4. hdTriangleBinormal first division: need to find
# 5. hdTriangleBinormal second division: need to find

# Let's find all fld1 + add esp,4 + fdivp patterns in the tangent functions
# Pattern: D9 E8 83 C4 04 DE F1

def find_patterns(data, start, size, pattern):
    """Find all occurrences of pattern in range."""
    results = []
    for i in range(start, start + size - len(pattern)):
        if data[i:i+len(pattern)] == pattern:
            results.append(i)
    return results

# Pattern: fld1; add esp,4; fdivp
PATTERN = b'\xD9\xE8\x83\xC4\x04\xDE\xF1'

# Search in hdTriangleTangent (file 0x14BD30, size 974)
tangent_locations = find_patterns(data, 0x14BD30, 974, PATTERN)
print(f'\nhdTriangleTangent: {len(tangent_locations)} patterns')
for loc in tangent_locations:
    print(f'  0x{loc:06X}')

# Search in GenerateTangents (file 0x152DB0, size 808)
gen_locations = find_patterns(data, 0x152DB0, 808, PATTERN)
print(f'\nGenerateTangents: {len(gen_locations)} patterns')
for loc in gen_locations:
    print(f'  0x{loc:06X}')

# Search in hdTriangleBinormal (RVA 0x14CD00, file = 0x14CD00 - 0x1000 + 0x400 = 0x14C100, size 1006)
binormal_locations = find_patterns(data, 0x14C100, 1006, PATTERN)
print(f'\nhdTriangleBinormal: {len(binormal_locations)} patterns')
for loc in binormal_locations:
    print(f'  0x{loc:06X}')

# Also search hdTriangleNormal (RVA 0x14C4B0?, need to find)
# Let's search the whole tangent/normal area
all_locations = tangent_locations + gen_locations + binormal_locations

# Also search for other sqrt+divide patterns nearby
# Search wider range: file 0x14BD00 to 0x154000
wide_locations = find_patterns(data, 0x14BD00, 0x154000 - 0x14BD00, PATTERN)
print(f'\nWide search (0x14BD00-0x154000): {len(wide_locations)} patterns')
for loc in wide_locations:
    if loc not in all_locations:
        print(f'  0x{loc:06X} (NEW)')
        all_locations.append(loc)

# Now patch each location
print(f'\n=== Patching {len(all_locations)} locations ===')
for loc in all_locations:
    # Calculate jump back target: the fdivp instruction is at loc + 5 (after fld1+add esp,4)
    # We jump back to loc + 5 (where DE F1 is)
    fdivp_addr = loc + 5
    
    # Calculate jmp back offset from cave
    # Cave jmp instruction is at CAVE + jmp_back_offset
    # Next instruction after jmp: CAVE + jmp_back_offset + 5
    jmp_back_inst = CAVE + jmp_back_offset
    next_after_jmp = jmp_back_inst + 5
    
    # Rel32 for jmp back: target - next_after_jmp
    rel_back = fdivp_addr - next_after_jmp
    rel_back_bytes = struct.pack('<i', rel_back)
    
    # Write jmp back into cave
    data[jmp_back_inst + 1] = rel_back_bytes[0]
    data[jmp_back_inst + 2] = rel_back_bytes[1]
    data[jmp_back_inst + 3] = rel_back_bytes[2]
    data[jmp_back_inst + 4] = rel_back_bytes[3]
    
    # Calculate jump to cave from patch location
    # Replace5 bytes at loc with: E9 XX XX XX XX (jmp rel32)
    # Next instruction after jmp: loc + 5
    # Target: CAVE
    rel_to_cave = CAVE - (loc + 5)
    rel_to_cave_bytes = struct.pack('<i', rel_to_cave)
    
    # Write jmp to cave
    data[loc] = 0xE9
    data[loc + 1] = rel_to_cave_bytes[0]
    data[loc + 2] = rel_to_cave_bytes[1]
    data[loc + 3] = rel_to_cave_bytes[2]
    data[loc + 4] = rel_to_cave_bytes[3]
    
    print(f'  0x{loc:06X}: jmp to cave 0x{CAVE:06X}, back to 0x{fdivp_addr:06X}')

# Write patched DLL
with open(DLL, 'wb') as f:
    f.write(data)

print(f'\nPatched DLL written: {DLL}')
print(f'Size: {len(data)} bytes')
print(f'Backup: {DLL}.nanpatch_backup')
