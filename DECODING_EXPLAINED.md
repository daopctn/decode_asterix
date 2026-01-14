# ASTERIX Decoding: How It Works

## Complete Decoding Pipeline

```
Binary ASTERIX Message
         ↓
    Parse FSPEC (which data items are present?)
         ↓
    For each present data item:
         ↓
    Extract raw bytes based on type (Fixed/Extended/Repetitive)
         ↓
    Extract individual fields from raw bytes
         ↓
    Store field values
```

## Code Locations

### 1. Main Entry Point
**File:** `src/category_decoder.cpp`
**Method:** `decodeRecord()` (Lines 12-58)

```cpp
DecodedRecord CategoryDecoder::decodeRecord(const ByteVector& data, size_t offset) {
    // 1. Parse FSPEC to get list of present FRNs
    FspecResult fspecResult = parseFspec(data, currentOffset);

    // 2. For each present FRN, decode the data item
    for (each FRN in presentFRNs) {
        const XmlDataItem* itemSpec = category_.getDataItemByFRN(frn);
        DecodeResult decodeResult = decodeDataItem(*itemSpec, data, currentOffset);
        record.dataItems.push_back(decodeResult.item);
    }
}
```

### 2. Data Item Type Dispatcher
**File:** `src/category_decoder.cpp`
**Method:** `decodeDataItem()` (Lines 94-119)

Routes to the appropriate decoder based on type:
- Fixed → `decodeFixed()`
- Extended → `decodeExtended()`
- Repetitive → `decodeRepetitive()`

### 3. Fixed Data Item Decoder
**File:** `src/category_decoder.cpp`
**Method:** `decodeFixed()` (Lines 121-163)

```cpp
CategoryDecoder::DecodeResult CategoryDecoder::decodeFixed(...) {
    // Step 1: Extract raw bytes
    ByteVector rawBytes(data.begin() + offset, data.begin() + offset + length);

    // Step 2: Decode as integer (if small enough)
    uint64_t value = extractUInt(data, offset, length);

    // Step 3: Extract individual fields
    for (const XmlField& fieldSpec : itemSpec.fields) {
        FieldValue fieldValue = extractField(data, offset, fieldSpec);
        result.item.addField(fieldValue);
    }
}
```

### 4. Field Extraction (The Core!)
**File:** `src/category_decoder.cpp`
**Method:** `extractField()` (Lines 276-331)

This is where **FLAGS and INDIVIDUAL VALUES** are extracted using bit operations.

## How Field Extraction Works

### Example 1: Single Bit Flag

**XML Definition:**
```xml
<field octet="1" msb="7" lsb="7">
    <name>BIT7</name>
    <desc>Bit 7 (1 bit)</desc>
</field>
```

**Binary Data:** `0xE5` = `11100101`

**Code Logic:**
```cpp
Byte byte = data[offset];          // byte = 0xE5 = 11100101
int shift = 7;                      // lsb
int maskBits = 7 - 7 + 1 = 1;     // 1 bit
Byte mask = (1 << 1) - 1 = 0b1;   // mask = 1
mask = mask << 7 = 0b10000000;    // shift mask to bit 7

field.rawValue = (byte & mask) >> shift;
                = (11100101 & 10000000) >> 7
                = (10000000) >> 7
                = 1
```

**Result:** BIT7 = 1 ✓

### Example 2: Multi-Bit Field

**XML Definition:**
```xml
<field octet="1" msb="6" lsb="4">
    <name>FIELD1</name>
    <desc>Field 1 (3 bits)</desc>
</field>
```

**Binary Data:** `0xE5` = `11100101`

**Code Logic:**
```cpp
Byte byte = 0xE5;                  // 11100101
int shift = 4;                      // lsb
int maskBits = 6 - 4 + 1 = 3;     // 3 bits
Byte mask = (1 << 3) - 1 = 0b111; // mask = 7
mask = mask << 4 = 0b01110000;    // shift to position

field.rawValue = (byte & mask) >> shift;
                = (11100101 & 01110000) >> 4
                = (01100000) >> 4
                = 0b110
                = 6
```

**Result:** FIELD1 = 6 ✓

### Example 3: Full Byte Field

**XML Definition:**
```xml
<field octet="2" msb="7" lsb="0">
    <name>FIELD3</name>
    <desc>Field 3 (8 bits)</desc>
</field>
```

**Binary Data:** `0xAB` = `10101011`

**Code Logic:**
```cpp
Byte byte = data[offset + 1];      // Second byte = 0xAB
int shift = 0;                      // lsb
int maskBits = 7 - 0 + 1 = 8;     // 8 bits
Byte mask = (1 << 8) - 1 = 0xFF;  // mask all bits
mask = mask << 0 = 0xFF;           // no shift needed

field.rawValue = (byte & mask) >> shift;
                = (10101011 & 11111111) >> 0
                = 10101011
                = 0xAB
                = 171
```

**Result:** FIELD3 = 171 (0xAB) ✓

### Example 4: Multi-Byte Field

**XML Definition:**
```xml
<field octet="1-2" msb="15" lsb="0">
    <name>X</name>
    <desc>X coordinate (16 bits)</desc>
</field>
```

**Binary Data:** `0x12 0x34`

**Code Logic:**
```cpp
int numBytes = 2;
uint64_t value = 0;

// Read bytes as big-endian
value = (value << 8) | 0x12;  // value = 0x0012
value = (value << 8) | 0x34;  // value = 0x1234

// Extract all 16 bits
int totalBits = 16;
int rightShift = (16 - 1) - 15 + 0 = 0;  // No shift needed
int maskBits = 15 - 0 + 1 = 16;
uint64_t mask = (1ULL << 16) - 1 = 0xFFFF;

field.rawValue = (value >> 0) & 0xFFFF;
                = 0x1234 & 0xFFFF
                = 0x1234
                = 4660
```

**Result:** X = 4660 (0x1234) ✓

## Bit Masking Reference

### What is a Bit Mask?

A mask is used to isolate specific bits. The operation `value & mask` keeps only the bits where the mask is 1.

```
Example: Extract bits 6-4 from 11100101

Step 1: Create mask for 3 bits
    (1 << 3) - 1 = 0b1000 - 1 = 0b111

Step 2: Shift mask to position (bits 6-4)
    0b111 << 4 = 0b01110000

Step 3: Apply mask
    11100101
  & 01110000
  -----------
    01100000

Step 4: Shift right to get value
    01100000 >> 4 = 0b110 = 6
```

## Data Flow Example

Given this ASTERIX message:
```
05 00 06 40 E5 AB
```

**Decode Flow:**

1. **Parse Header** (decoder.cpp:93-122)
   - Category: 0x05 = 5
   - Length: 0x0006 = 6 bytes

2. **Parse FSPEC** (category_decoder.cpp:60-92)
   - FSPEC byte: 0x40 = `01000000`
   - Present FRN: 2 (bit 6 is set)

3. **Lookup Data Item** (category_decoder.cpp:33)
   - FRN 2 → Data Item "020" (Status Word)
   - Type: Fixed, Length: 2 bytes

4. **Extract Raw Bytes** (category_decoder.cpp:136-137)
   - Raw: `E5 AB`

5. **Extract Fields** (category_decoder.cpp:154-158)
   - For each field in Item 020:
     - BIT7 (octet 1, bit 7): `extractField()` → 1
     - FIELD1 (octet 1, bits 6-4): `extractField()` → 6
     - FIELD2 (octet 1, bits 3-0): `extractField()` → 5
     - FIELD3 (octet 2, bits 7-0): `extractField()` → 171

6. **Result**
   ```
   DataItem "020" - Status Word
     Fields:
       BIT7: 1
       FIELD1: 6
       FIELD2: 5
       FIELD3: 171
   ```

## Summary: Where Things Happen

| What | Where | Line Numbers |
|------|-------|--------------|
| **Main decode entry** | `category_decoder.cpp::decodeRecord()` | 12-58 |
| **FSPEC parsing** | `category_decoder.cpp::parseFspec()` | 60-92 |
| **Data item routing** | `category_decoder.cpp::decodeDataItem()` | 94-119 |
| **Fixed item decode** | `category_decoder.cpp::decodeFixed()` | 121-163 |
| **Extended item decode** | `category_decoder.cpp::decodeExtended()` | 165-194 |
| **Repetitive item decode** | `category_decoder.cpp::decodeRepetitive()` | 196-228 |
| **Field extraction (CORE!)** | `category_decoder.cpp::extractField()` | 276-331 |
| **Integer extraction** | `category_decoder.cpp::extractUInt()` | 230-240 |
| **Hex formatting** | `category_decoder.cpp::bytesToHex()` | 264-274 |

## Key Algorithms

### Bit Extraction Formula
```cpp
// For field at bits [msb:lsb] in a byte:
int shift = lsb;
int numBits = msb - lsb + 1;
Byte mask = ((1 << numBits) - 1) << shift;
uint8_t value = (byte & mask) >> shift;
```

### Multi-Byte Big-Endian Read
```cpp
uint64_t value = 0;
for (int i = 0; i < numBytes; i++) {
    value = (value << 8) | data[offset + i];
}
```

## Next Steps for Development

If you want to add more decoding features:

1. **Add scale factors:** Multiply `field.rawValue` by scale to get physical units
2. **Add enumerations:** Map integer values to string meanings (e.g., 1 = "Active", 0 = "Inactive")
3. **Add validation:** Check if field values are within expected ranges
4. **Add formatting:** Format lat/lon as degrees, times as timestamps, etc.

All these would be added in or around the `extractField()` method.
