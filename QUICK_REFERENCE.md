# Quick Reference: Where to Find Decoding Code

## 🎯 The Most Important Parts

### 1. FIELD EXTRACTION (Flags & Values) - THE CORE!
**File:** `src/category_decoder.cpp`
**Function:** `extractField()`
**Lines:** 276-331

This is where **individual bits, flags, and field values** are extracted.

```cpp
FieldValue CategoryDecoder::extractField(const ByteVector& data,
                                         size_t offset,
                                         const XmlField& fieldSpec)
```

**What it does:**
- Takes raw bytes and field specification (msb, lsb, octet)
- Extracts specific bits using masks and shifts
- Returns a `FieldValue` with the decoded value

**Examples:**
- 1-bit flag: Extracts single bit → 0 or 1
- Multi-bit field: Extracts bits 6-4 → value 0-7
- Full byte: Extracts all 8 bits → value 0-255
- Multi-byte: Extracts across bytes → larger values

---

### 2. DATA ITEM DECODING (Calls Field Extraction)
**File:** `src/category_decoder.cpp`
**Function:** `decodeFixed()`
**Lines:** 121-163

This decodes a complete data item and calls `extractField()` for each field.

```cpp
// Extract individual fields if defined
for (size_t i = 0; i < itemSpec.fields.size(); ++i) {
    const XmlField& fieldSpec = itemSpec.fields[i];
    FieldValue fieldValue = extractField(data, offset, fieldSpec);  // ← HERE
    result.item.addField(fieldValue);
}
```

---

### 3. RECORD DECODING (Main Entry)
**File:** `src/category_decoder.cpp`
**Function:** `decodeRecord()`
**Lines:** 12-58

Main entry point that:
1. Parses FSPEC (which items are present)
2. For each item, calls `decodeDataItem()`
3. Returns complete decoded record

---

## 📍 File Locations Summary

| Component | File | Key Functions |
|-----------|------|---------------|
| **Field extraction** | `src/category_decoder.cpp` | `extractField()` (276-331) |
| **Data item decode** | `src/category_decoder.cpp` | `decodeFixed()` (121-163)<br>`decodeExtended()` (165-194)<br>`decodeRepetitive()` (196-228) |
| **FSPEC parsing** | `src/category_decoder.cpp` | `parseFspec()` (60-92) |
| **Record decode** | `src/category_decoder.cpp` | `decodeRecord()` (12-58) |
| **Main decoder** | `src/decoder.cpp` | `decode()`, `realDecode()` |
| **XML parsing** | `src/xml_parser.cpp` | `parseField()` (277-313) |
| **Field definitions** | `include/asterix/spec_types.hpp` | `XmlField` struct |
| **Field values** | `include/asterix/data_item.hpp` | `FieldValue` struct |

---

## 🔍 How to Access Decoded Values

### In Your Application Code:

```cpp
#include <asterix/decoder.hpp>

// 1. Decode message
AsterixDecoder decoder;
DecodedMessage result = decoder.decode(data, data.size());

// 2. Iterate records
for (const auto& record : result.records) {
    // 3. Iterate data items
    for (const auto& item : record.dataItems) {

        // ACCESS METHOD 1: Get all fields
        const std::map<std::string, FieldValue>& fields = item.getFields();
        for (const auto& fieldPair : fields) {
            std::cout << fieldPair.first << ": "
                     << fieldPair.second.rawValue << std::endl;
        }

        // ACCESS METHOD 2: Get specific field
        if (item.hasField("SAC")) {
            const FieldValue* sac = item.getField("SAC");
            std::cout << "SAC = " << sac->rawValue << std::endl;
        }

        // ACCESS METHOD 3: Check flags
        if (item.hasField("FLAG_BIT")) {
            const FieldValue* flag = item.getField("FLAG_BIT");
            if (flag->rawValue == 1) {
                // Flag is set
            }
        }
    }
}
```

---

## 🧮 Bit Extraction Math

### Single-Byte Field Example
```
Data byte: 0xE5 = 11100101
Extract bits 6-4 (FIELD1)

Step 1: Calculate mask
  numBits = msb - lsb + 1 = 6 - 4 + 1 = 3
  mask = (1 << 3) - 1 = 0b111
  mask = mask << lsb = 0b111 << 4 = 0b01110000

Step 2: Apply mask and shift
  value = (byte & mask) >> lsb
        = (11100101 & 01110000) >> 4
        = (01100000) >> 4
        = 0b110
        = 6

Result: FIELD1 = 6
```

### Code:
```cpp
int shift = fieldSpec.lsb;                          // 4
int maskBits = fieldSpec.msb - fieldSpec.lsb + 1;  // 3
Byte mask = ((1 << maskBits) - 1) << shift;        // 0b01110000
field.rawValue = (byte & mask) >> shift;            // 6
```

---

## 📝 XML Field Definition Format

```xml
<dataitem frn="2" id="020" format="fixed" length="2">
    <name>Status Word</name>
    <definition>16-bit status information</definition>

    <!-- Single bit flag -->
    <field octet="1" msb="7" lsb="7">
        <name>BIT7</name>
        <desc>Bit 7 flag</desc>
    </field>

    <!-- Multi-bit field -->
    <field octet="1" msb="6" lsb="4">
        <name>FIELD1</name>
        <desc>3-bit field</desc>
    </field>

    <!-- Full byte -->
    <field octet="2" msb="7" lsb="0">
        <name>FIELD3</name>
        <desc>8-bit field</desc>
    </field>

    <!-- Multi-byte field -->
    <field octet="1-2" msb="15" lsb="0">
        <name>VALUE</name>
        <desc>16-bit value</desc>
    </field>
</dataitem>
```

---

## 🚀 Quick Start

1. **Look at:** `examples/access_fields.cpp` - Shows all access methods
2. **Run:** `cd build && ./access_fields`
3. **Read:** `DECODING_EXPLAINED.md` - Detailed explanation
4. **Modify:** Add your own field definitions to XML files
5. **Use:** The decoder automatically extracts all defined fields!

---

## 🐛 Debugging Tips

### Print all fields:
```cpp
const auto& fields = item.getFields();
for (const auto& f : fields) {
    std::cout << f.first << " = " << f.second.rawValue
              << " (" << f.second.bitLength << " bits)" << std::endl;
}
```

### Check raw bytes:
```cpp
for (const auto& byte : item.getRawBytes()) {
    std::cout << std::hex << (int)byte << " ";
}
```

### Verify field specs:
```cpp
const XmlDataItem* itemSpec = category.getDataItemByFRN(frn);
for (const auto& field : itemSpec->fields) {
    std::cout << field.name << ": octet=" << field.octet
              << " msb=" << field.msb << " lsb=" << field.lsb << std::endl;
}
```

---

## 📚 Key Data Structures

```cpp
// Field specification (from XML)
struct XmlField {
    std::string name;        // "SAC", "BIT7", etc.
    std::string octet;       // "1", "1-2", "1-3"
    int msb;                 // Most significant bit
    int lsb;                 // Least significant bit
    int startByte;           // Computed: 0-indexed
    int endByte;             // Computed: 0-indexed
    int bitLength;           // Computed: msb - lsb + 1
};

// Decoded field value (runtime)
struct FieldValue {
    std::string name;        // Field name
    std::string description; // Field description
    uint64_t rawValue;       // The decoded value!
    std::string displayValue;// Formatted for display
    int bitLength;           // Number of bits
};

// Data item (contains multiple fields)
class DataItem {
    std::map<std::string, FieldValue> fields_;  // All decoded fields
    // Use: getFields(), getField(name), hasField(name)
};
```

---

## ✅ Summary

**Where decoding happens:** `src/category_decoder.cpp`
- **Line 276-331:** `extractField()` - **THIS IS THE CORE**
- **Line 121-163:** `decodeFixed()` - Calls extractField() for each field
- **Line 12-58:** `decodeRecord()` - Main entry point

**How to use decoded data:**
```cpp
const FieldValue* field = item.getField("FIELD_NAME");
uint64_t value = field->rawValue;
```

**Everything else is just plumbing around these core functions!**
