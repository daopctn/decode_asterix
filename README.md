# ASTERIX Category 21 Decoder

A C++11 library for decoding ASTERIX (All Purpose Structured Eurocontrol Surveillance Information Exchange) Category 21 messages, which contain ADS-B Target Reports.

## Features

- **XML-based Specification**: Parse ASTERIX category specifications from XML files using Qt's QDomDocument
- **Flexible Decoding**: Support for Fixed, Extended, and Repetitive data item types
- **FSPEC Parsing**: Automatic Field Specification bitmap parsing with FX bit handling
- **C++11 Compatible**: Uses standard C++11 features for wide compatibility
- **Qt Integration**: Built on Qt5 for XML parsing
- **Comprehensive Testing**: Includes unit tests and integration tests using Qt Test framework

## Architecture

The decoder follows a two-phase design:

1. **Specification Loading**: Parse XML specification once → `XmlCategory` structure
2. **Runtime Decoding**: Decode binary messages many times using the loaded specification

### Core Components

- **XmlParser**: Parses XML specification files into `XmlCategory` structures
- **CategoryDecoder**: Decodes ASTERIX records including inline FSPEC parsing
- **AsterixDecoder**: Main interface for loading specifications and decoding messages
- **DataItem**: Represents decoded data items with raw bytes and interpreted values

## Building

### Prerequisites

- CMake 3.5 or higher
- Qt5 (Core and Xml modules)
- C++11 compatible compiler (GCC, Clang, MSVC)

### Build Steps

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### Build Options

- `BUILD_TESTS=ON/OFF`: Build unit tests (default: ON)
- `BUILD_EXAMPLES=ON/OFF`: Build example programs (default: ON)

```bash
cmake .. -DBUILD_TESTS=ON -DBUILD_EXAMPLES=ON
```

## Usage

### Basic Example

```cpp
#include <asterix/decoder.hpp>
#include <asterix/xml_parser.hpp>

using namespace asterix;

int main() {
    // Load specification
    XmlParser parser;
    XmlCategory spec = parser.parseFile("cat021_v2.5.xml");

    // Create decoder
    AsterixDecoder decoder;
    decoder.loadSpecification(spec);

    // Decode binary data
    ByteVector data = { /* binary ASTERIX data */ };
    DecodedMessage result = decoder.decode(data, data.size());

    // Process results
    if (result.status == Success) {
        for (const auto& record : result.records) {
            for (const auto& item : record.dataItems) {
                std::cout << item.getId() << ": "
                          << item.getValueAsString() << std::endl;
            }
        }
    }

    return 0;
}
```

### Running the Example

```bash
cd build
./examples/simple_decode ../data/specs/cat021.xml ../data/test_data/cat021_sample1.bin
```

## ASTERIX Message Format

ASTERIX messages have the following structure:

```
[Category (1B)] [Length (2B)] [FSPEC (variable)] [Data Items (variable)]
```

### FSPEC (Field Specification)

FSPEC is a bitmap indicating which data items are present:

```
Bit:  7    6    5    4    3    2    1
     [D1] [D2] [D3] [D4] [D5] [D6] [FX]
```

- **Bits 7-2**: Presence bits for 6 data items (Field Reference Numbers)
- **Bit 1 (FX)**: Field Extension bit
  - FX = 1: Another FSPEC byte follows
  - FX = 0: Last FSPEC byte

### Example Message

```
15 00 08 80 12 34
```

- `15`: Category 21
- `00 08`: Length = 8 bytes
- `80`: FSPEC = 10000000 (FRN 1 present, FX=0)
- `12 34`: I021/010 Data Source Identifier (SAC=0x12, SIC=0x34)

## XML Specification Format

```xml
<?xml version="1.0"?>
<TLV>
    <category cat="21" name="ADS-B" version="2.5">
        <!-- Data Item: I021/010 -->
        <dataitem frn="1" id="010" format="fixed" length="2">
            <name>Data Source Identifier</name>
            <definition>Identification of the radar station</definition>
            <field octet="1" msb="7" lsb="0">
                <name>SAC</name>
                <desc>System Area Code</desc>
            </field>
            <field octet="2" msb="7" lsb="0">
                <name>SIC</name>
                <desc>System Identification Code</desc>
            </field>
        </dataitem>

        <!-- More data items... -->
    </category>
</TLV>
```

### XML Format Details

- **Root element**: `<TLV>`
- **Category**: Use `cat` attribute for category ID
- **DataItem attributes**:
  - `frn`: Field Reference Number (used to build UAP automatically)
  - `id`: Data Item ID (e.g., "010", "040")
  - `format`: Data item type (fixed, extended, repetitive, compound)
  - `length`: Length in bytes (for fixed type)
- **Field elements**: Define bit structure within data item
  - `octet`: Octet number(s)
  - `msb`, `lsb`: Most/Least Significant Bit positions
  - `<name>`: Field name
  - `<desc>`: Field description

### Supported Data Item Types

- **Fixed**: Fixed-length items
  - Requires: `<length>` element
- **Extended**: Variable-length items with FX bits
  - Optional: `<primaryLength>`, `<extensionLength>`
- **Repetitive**: Items with REP count
  - Requires: `<itemLength>` element
- **Compound**: Complex nested structures (basic support)

## Testing

Run all tests:

```bash
cd build
ctest --output-on-failure
```

Or run individual tests:

```bash
./test/test_xml_parser
./test/test_decoder
./test/test_integration
```

## Project Structure

```
decode_asterix/
├── CMakeLists.txt              # Main build configuration
├── README.md                   # This file
├── include/asterix/            # Public headers
│   ├── types.hpp               # Core type definitions
│   ├── spec_types.hpp          # XML specification structures
│   ├── xml_parser.hpp          # XML parser interface
│   ├── data_item.hpp           # Decoded data item
│   ├── category_decoder.hpp    # Category decoder (with FSPEC)
│   ├── decoder.hpp             # Main decoder interface
│   └── exceptions.hpp          # Exception classes
├── src/                        # Implementation files
│   ├── xml_parser.cpp
│   ├── data_item.cpp
│   ├── category_decoder.cpp
│   └── decoder.cpp
├── test/                       # Unit tests (Qt Test)
│   ├── test_xml_parser.cpp
│   ├── test_decoder.cpp
│   └── test_integration.cpp
├── data/                       # Test data and specifications
│   ├── specs/                  # XML specifications
│   └── test_data/              # Binary test messages
└── examples/                   # Example programs
    └── simple_decode.cpp
```

## References

- [EUROCONTROL ASTERIX](https://www.eurocontrol.int/asterix)
- [ASTERIX Category 021](https://www.eurocontrol.int/publication/eurocontrol-specification-surveillance-data-exchange-part-12)
- [ADS-B Wikipedia](https://en.wikipedia.org/wiki/Automatic_Dependent_Surveillance%E2%80%93Broadcast)

## License

This project is provided as-is for educational and development purposes.

## Contributing

Contributions are welcome! Please ensure:
- Code follows C++11 standard
- All tests pass
- New features include tests
- Code is well-documented

## Future Enhancements

- Support for additional ASTERIX categories (CAT 48, CAT 62, etc.)
- More complete Compound item parsing
- JSON output format
- Performance optimizations
- GUI application for message visualization
- Network input (UDP/TCP streaming)

## Contact

For questions or issues, please refer to the project repository.
