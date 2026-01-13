# ASTERIX Test Data

This directory contains binary ASTERIX messages for testing the decoder.

## Sample Files

### cat021_sample1.bin

Simple CAT 21 message with Data Source Identifier only.

**Hex dump:**
```
15 00 06 80 12 34
```

**Breakdown:**
- `15` (byte 0): Category 21
- `00 06` (bytes 1-2): Length = 6 bytes (total message length)
- `80` (byte 3): FSPEC = 10000000 binary
  - Bit 7 = 1: FRN 1 present (I021/010)
  - Bits 6-1 = 0: FRNs 2-7 not present
  - Bit 0 (FX) = 0: No more FSPEC bytes
- `12 34` (bytes 4-5): I021/010 Data Source Identifier
  - SAC (System Area Code) = 0x12 = 18
  - SIC (System Identification Code) = 0x34 = 52

## FSPEC Format

FSPEC (Field Specification) is a bitmap indicating which data items are present in the message.

### FSPEC Bit Layout (per byte):
```
Bit:  7    6    5    4    3    2    1    0
     [D1] [D2] [D3] [D4] [D5] [D6] [D7] [FX]
```

- Bits 7-1: Presence bits for 7 data items (FRNs)
- Bit 0 (FX): Field Extension bit
  - FX = 1: Another FSPEC byte follows
  - FX = 0: Last FSPEC byte

### FRN Mapping:
- **FSPEC Byte 1**: Bits 7-1 → FRNs 1-7
- **FSPEC Byte 2**: Bits 7-1 → FRNs 8-14  (if FX bit in byte 1 is set)
- **FSPEC Byte 3**: Bits 7-1 → FRNs 15-21 (if FX bit in byte 2 is set)
- And so on...

### Examples:

**Single byte FSPEC:**
```
0x80 = 10000000 binary
- FRN 1 present
- FRNs 2-6 not present
- FX = 0 (no more bytes)
```

**Multi-byte FSPEC:**
```
0xC1 = 11000001 binary (first byte)
- FRNs 1, 2 present
- FRNs 3-6 not present
- FX = 1 (more bytes follow)

0x40 = 01000000 binary (second byte)
- FRN 8 present (first bit of second byte = FRN 8)
- FRNs 9-13 not present
- FX = 0 (last byte)
```

## Creating Additional Test Data

You can use the following Python script to create test ASTERIX messages:

```python
#!/usr/bin/env python3
import struct

# Example: Create CAT 21 message with FRN 1 only
category = 0x15  # Category 21
fspec = 0x80     # FRN 1 present, FX=0
sac = 0x12       # SAC
sic = 0x34       # SIC

data = bytearray()
data_items = bytearray([sac, sic])
length = 3 + 1 + len(data_items)  # CAT(1) + LEN(2) + FSPEC(1) + data

message = struct.pack('BBB', category, (length >> 8) & 0xFF, length & 0xFF)
message += struct.pack('B', fspec)
message += data_items

with open('cat021_custom.bin', 'wb') as f:
    f.write(message)
```

## Verification

To verify the test data:

```bash
# View as hex
hexdump -C cat021_sample1.bin

# Or using xxd
xxd cat021_sample1.bin
```

Expected output:
```
00000000: 1500 0880 1234                           .....4
```
