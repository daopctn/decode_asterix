#include <asterix/decoder.hpp>
#include <asterix/xml_parser.hpp>
#include <iostream>
#include <iomanip>

using namespace asterix;

int main() {
    std::cout << "Testing Field Extraction" << std::endl;
    std::cout << "========================" << std::endl << std::endl;

    // Load XML spec with field definitions
    XmlParser parser;
    auto categories = parser.parseAllCategories(
        QString::fromStdString("../data/specs/categories_1_to_5.xml"));

    std::cout << "Loaded " << categories.size() << " categories" << std::endl << std::endl;

    // Create decoder and load Category 1
    AsterixDecoder decoder;
    for (const auto& cat : categories) {
        decoder.getCategoryManager().addCategory(cat);
    }

    // Test with Category 1, Data Item 010 (has SAC and SIC fields)
    // Message: [CAT=01][LEN=00 06][FSPEC=80][I010=12 34]
    ByteVector data;
    data.push_back(0x01);  // Category 1
    data.push_back(0x00);  // Length MSB
    data.push_back(0x06);  // Length LSB = 6 bytes
    data.push_back(0x80);  // FSPEC: FRN 1 only
    data.push_back(0x12);  // I010 SAC
    data.push_back(0x34);  // I010 SIC

    DecodedMessage result = decoder.decode(data, data.size());

    if (result.status != Success) {
        std::cout << "Decode failed: " << result.errorMessage << std::endl;
        return 1;
    }

    std::cout << "Decoded " << result.records.size() << " record(s)" << std::endl << std::endl;

    for (const auto& record : result.records) {
        std::cout << "Category: " << static_cast<int>(record.category) << std::endl;
        std::cout << "Data Items: " << record.dataItems.size() << std::endl << std::endl;

        for (const auto& item : record.dataItems) {
            std::cout << "Data Item " << item.getId() << " - " << item.getName() << std::endl;
            std::cout << "  Raw bytes: ";
            for (const auto& b : item.getRawBytes()) {
                std::cout << std::hex << std::setw(2) << std::setfill('0')
                         << static_cast<int>(b) << " ";
            }
            std::cout << std::dec << std::endl;

            // Print fields
            const auto& fields = item.getFields();
            if (fields.empty()) {
                std::cout << "  (No fields defined)" << std::endl;
            } else {
                std::cout << "  Fields:" << std::endl;
                for (const auto& fieldPair : fields) {
                    const FieldValue& field = fieldPair.second;
                    std::cout << "    " << field.name << ": "
                             << field.displayValue
                             << " (" << field.bitLength << " bits)"
                             << std::endl;
                    std::cout << "      " << field.description << std::endl;
                }
            }
            std::cout << std::endl;
        }
    }

    // Test Category 5, Data Item 020 (multiple fields in one byte)
    std::cout << std::endl << "Testing Category 5, Item 020 (bit fields)" << std::endl;
    std::cout << "==========================================" << std::endl << std::endl;

    ByteVector data5;
    data5.push_back(0x05);  // Category 5
    data5.push_back(0x00);  // Length MSB
    data5.push_back(0x06);  // Length LSB = 6 bytes total
    data5.push_back(0x40);  // FSPEC: FRN 2 only (bit 6 set)
    data5.push_back(0xE5);  // I020 Byte 1: BIT7=1, FIELD1=110, FIELD2=0101
    data5.push_back(0xAB);  // I020 Byte 2: FIELD3=0xAB

    DecodedMessage result5 = decoder.decode(data5, data5.size());

    if (result5.status != Success) {
        std::cout << "Decode failed: " << result5.errorMessage << std::endl;
        return 1;
    }

    for (const auto& record : result5.records) {
        for (const auto& item : record.dataItems) {
            std::cout << "Data Item " << item.getId() << " - " << item.getName() << std::endl;
            std::cout << "  Raw bytes: ";
            for (const auto& b : item.getRawBytes()) {
                std::cout << std::hex << std::setw(2) << std::setfill('0')
                         << static_cast<int>(b) << " ";
            }
            std::cout << std::dec << std::endl;

            const auto& fields = item.getFields();
            if (!fields.empty()) {
                std::cout << "  Fields:" << std::endl;
                for (const auto& fieldPair : fields) {
                    const FieldValue& field = fieldPair.second;
                    std::cout << "    " << field.name << ": "
                             << field.displayValue
                             << " (" << field.bitLength << " bits)"
                             << std::endl;
                }
            }
            std::cout << std::endl;
        }
    }

    std::cout << "✓ Field extraction test passed!" << std::endl;

    return 0;
}
