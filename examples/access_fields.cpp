/**
 * Example: How to Access Decoded Fields, Flags, and Values
 *
 * This shows you how to use the decoder and access individual field values
 */

#include <asterix/decoder.hpp>
#include <asterix/xml_parser.hpp>
#include <iostream>
#include <iomanip>

using namespace asterix;

int main() {
    std::cout << "=== ASTERIX Field Access Example ===" << std::endl << std::endl;

    // 1. Load specification
    XmlParser parser;
    auto categories = parser.parseAllCategories(
        QString::fromStdString("../data/specs/categories_1_to_5.xml"));

    // 2. Create decoder
    AsterixDecoder decoder;
    for (const auto& cat : categories) {
        decoder.getCategoryManager().addCategory(cat);
    }

    // 3. Create test data: Category 5, Item 020 (Status Word)
    //    Data: E5 AB
    //    Fields: BIT7=1, FIELD1=6, FIELD2=5, FIELD3=171
    ByteVector data;
    data.push_back(0x05);  // Category 5
    data.push_back(0x00);  // Length MSB
    data.push_back(0x06);  // Length LSB
    data.push_back(0x40);  // FSPEC: FRN 2
    data.push_back(0xE5);  // Status byte 1
    data.push_back(0xAB);  // Status byte 2

    // 4. Decode the message
    DecodedMessage result = decoder.decode(data, data.size());

    if (result.status != Success) {
        std::cerr << "Decode failed!" << std::endl;
        return 1;
    }

    std::cout << "Decoded " << result.records.size() << " record(s)" << std::endl << std::endl;

    // 5. ACCESS THE DECODED DATA
    for (const auto& record : result.records) {
        std::cout << "Category " << static_cast<int>(record.category) << std::endl;

        // Iterate through all data items
        for (const auto& item : record.dataItems) {
            std::cout << "\nData Item [" << item.getId() << "] - "
                     << item.getName() << std::endl;

            // ============================================
            // METHOD 1: Access raw bytes
            // ============================================
            std::cout << "\n  Raw Data:" << std::endl;
            std::cout << "    Bytes: ";
            for (const auto& byte : item.getRawBytes()) {
                std::cout << std::hex << std::setw(2) << std::setfill('0')
                         << static_cast<int>(byte) << " ";
            }
            std::cout << std::dec << std::endl;

            // ============================================
            // METHOD 2: Access as complete integer value
            // ============================================
            std::cout << "    As integer: " << item.getValueInt() << std::endl;
            std::cout << "    As string: " << item.getValueAsString() << std::endl;

            // ============================================
            // METHOD 3: Access individual fields (FLAGS, VALUES)
            // ============================================
            std::cout << "\n  Individual Fields:" << std::endl;

            const std::map<std::string, FieldValue>& fields = item.getFields();

            if (fields.empty()) {
                std::cout << "    (No fields defined in XML)" << std::endl;
            } else {
                // Iterate through all fields
                for (const auto& fieldPair : fields) {
                    const std::string& fieldName = fieldPair.first;
                    const FieldValue& field = fieldPair.second;

                    std::cout << "    " << fieldName << ":" << std::endl;
                    std::cout << "      Raw value: " << field.rawValue << std::endl;
                    std::cout << "      Display: " << field.displayValue << std::endl;
                    std::cout << "      Bits: " << field.bitLength << std::endl;
                    std::cout << "      Description: " << field.description << std::endl;

                    // Check if it's a flag (1 bit)
                    if (field.bitLength == 1) {
                        std::cout << "      → This is a FLAG: "
                                 << (field.rawValue ? "SET" : "NOT SET") << std::endl;
                    }
                }

                // ============================================
                // METHOD 4: Access specific field by name
                // ============================================
                std::cout << "\n  Accessing Specific Fields:" << std::endl;

                if (item.hasField("BIT7")) {
                    const FieldValue* bit7 = item.getField("BIT7");
                    std::cout << "    BIT7 flag is: "
                             << (bit7->rawValue ? "ON" : "OFF") << std::endl;
                }

                if (item.hasField("FIELD1")) {
                    const FieldValue* field1 = item.getField("FIELD1");
                    std::cout << "    FIELD1 value: " << field1->rawValue << std::endl;
                }

                if (item.hasField("FIELD3")) {
                    const FieldValue* field3 = item.getField("FIELD3");
                    std::cout << "    FIELD3 value: " << field3->rawValue
                             << " (0x" << std::hex << field3->rawValue << ")"
                             << std::dec << std::endl;
                }

                // ============================================
                // METHOD 5: Use field values in your logic
                // ============================================
                std::cout << "\n  Using Field Values in Logic:" << std::endl;

                if (item.hasField("BIT7")) {
                    const FieldValue* bit7 = item.getField("BIT7");

                    if (bit7->rawValue == 1) {
                        std::cout << "    → BIT7 is set: Special condition detected!" << std::endl;
                    } else {
                        std::cout << "    → BIT7 is clear: Normal operation" << std::endl;
                    }
                }

                if (item.hasField("FIELD1")) {
                    const FieldValue* field1 = item.getField("FIELD1");

                    // Use the value in your application logic
                    switch (field1->rawValue) {
                        case 0:
                            std::cout << "    → FIELD1 = 0: Mode A" << std::endl;
                            break;
                        case 6:
                            std::cout << "    → FIELD1 = 6: Mode F" << std::endl;
                            break;
                        default:
                            std::cout << "    → FIELD1 = " << field1->rawValue
                                     << ": Unknown mode" << std::endl;
                    }
                }
            }
        }
    }

    std::cout << "\n=== Example Complete ===" << std::endl;

    return 0;
}
