# Semantic Decoder API - Single Function Usage

## Overview

The semantic decoder provides a **single function** to decode ASTERIX binary data into meaningful, typed structs. This is the simplest way to use the decoder.

## Quick Start

### 1. Include Headers

```cpp
#include "asterix/decoder.hpp"
#include "asterix/semantic_decoder.hpp"
```

### 2. Single Function Call

```cpp
// Initialize decoder
AsterixDecoder decoder;
decoder.loadAllSpecifications(QString::fromStdString("specs.xml"));

// Prepare output struct
AsterixOutput output;

// Decode - single function call!
DecodeStatus status = decodeAsterixToStruct(decoder, data, size, &output);

if (status == Success) {
    // Access decoded records by category
    for (const auto& rec : output.cat21) {
        std::cout << "Position: " << rec.position.latitude << ", "
                  << rec.position.longitude << std::endl;
    }
}
```

## Function Signature

```cpp
DecodeStatus decodeAsterixToStruct(
    AsterixDecoder& decoder,    // Initialized decoder with loaded specs
    const ByteVector& data,     // Binary input data
    size_t size,                // Size in bytes
    AsterixOutput* output       // Output struct (passed by pointer)
);
```

**Returns:** `DecodeStatus` enum value:
- `Success` - Decode completed successfully
- `InsufficientData` - Not enough data
- `InvalidFormat` - Malformed data
- `UnknownCategory` - Category not loaded
- Other error codes

## Output Structure

The `AsterixOutput` struct contains vectors for each category:

```cpp
struct AsterixOutput {
    std::vector<Category1Record>  cat1;   // Category 1 records
    std::vector<Category2Record>  cat2;   // Category 2 records
    // ... cat3 through cat20
    std::vector<Category21Record> cat21;  // ADS-B records

    bool success;                // Overall success flag
    std::string errorMessage;    // Error details if failed
};
```

## Category Structs

### Category 1 - Basic Message
```cpp
struct Category1Record {
    DataSourceId dataSource;  // SAC/SIC
    uint8_t messageType;
};
```

### Category 2 - Time and Position
```cpp
struct Category2Record {
    DataSourceId dataSource;
    double timeOfDay;              // seconds
    CartesianPosition position;    // x, y coordinates
};
```

### Category 5 - WGS-84 Position
```cpp
struct Category5Record {
    DataSourceId dataSource;
    Position position;    // latitude, longitude in degrees
    // ... other fields
};
```

### Category 21 - ADS-B Target Report
```cpp
struct Category21Record {
    DataSourceId dataSource;
    Position position;        // lat/lon in degrees
    double altitude;          // feet
    Velocity velocity;        // vx, vy in m/s
    std::string callsign;
    uint32_t targetAddress;   // 24-bit ICAO
    double timeOfDay;         // seconds
    uint8_t emitterCategory;
};
```

## Multi-Category Input Handling

The function automatically handles:
- **Multiple categories** in a single input stream
- **Multiple records per category** within a category block
- **Mixed category orders** (Cat 21, Cat 5, Cat 21, etc.)

Input format:
```
[CAT=21][LEN][Record1][Record2]...[CAT=5][LEN][Record1]...[CAT=21][LEN][Record1]...
```

All records are decoded and placed in their respective category vectors.

## Complete Example

```cpp
#include "asterix/decoder.hpp"
#include "asterix/semantic_decoder.hpp"
#include <iostream>
#include <fstream>
#include <vector>

int main() {
    // 1. Initialize decoder
    AsterixDecoder decoder;
    if (!decoder.loadAllSpecifications(QString::fromStdString("specs.xml"))) {
        std::cerr << "Failed to load specs" << std::endl;
        return 1;
    }

    // 2. Read binary data
    std::ifstream file("data.bin", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());

    // 3. Decode with single function
    AsterixOutput output;
    DecodeStatus status = decodeAsterixToStruct(decoder, data, data.size(), &output);

    // 4. Check status
    if (status != Success) {
        std::cerr << "Decode failed: " << output.errorMessage << std::endl;
        return 1;
    }

    // 5. Access decoded data
    std::cout << "Category 21 records: " << output.cat21.size() << std::endl;
    for (const auto& rec : output.cat21) {
        std::cout << "  Target at: " << rec.position.latitude << ", "
                  << rec.position.longitude << std::endl;
        std::cout << "  Altitude: " << rec.altitude << " ft" << std::endl;
        std::cout << "  Callsign: " << rec.callsign << std::endl;
    }

    std::cout << "Category 5 records: " << output.cat5.size() << std::endl;
    for (const auto& rec : output.cat5) {
        std::cout << "  Position: " << rec.position.latitude << ", "
                  << rec.position.longitude << std::endl;
    }

    return 0;
}
```

## Key Features

✅ **Single function call** - No need to manually loop through records
✅ **Typed structs** - No raw field lookups, use `rec.position.latitude`
✅ **Scale factors applied** - Values converted to physical units
✅ **Multi-category support** - Handles categories 1-21 automatically
✅ **Error handling** - Returns status code and error message
✅ **Multi-record support** - Fixed bug, now decodes all records per category block

## Building with Semantic API

The semantic decoder is automatically built with the library:

```bash
mkdir build && cd build
cmake .. -DBUILD_EXAMPLES=ON
make
./semantic_decode ../data/specs/categories_1_to_5.xml ../data/test_data/sample.bin
```

## Categories 6-20

Categories without specifications (6-20) are decoded to `GenericRecord`:

```cpp
struct GenericRecord {
    DataSourceId dataSource;
    std::vector<uint8_t> rawData;  // Raw decoded bytes
};
```

Access via: `output.cat6`, `output.cat7`, ... `output.cat20`

## Advantages Over Raw API

| Raw API | Semantic API |
|---------|--------------|
| Loop through `DecodedMessage.records` | Direct access: `output.cat21[0].position.latitude` |
| Call `getField("LAT")` for each field | Typed fields: `rec.altitude` |
| Manual scale factor application | Scale factors pre-applied |
| Check `DataItem.getId()` for each item | Category-specific structs |
| Generic `FieldValue` structs | Named fields with types |

The semantic API is recommended for most use cases!
