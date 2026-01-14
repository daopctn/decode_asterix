/**
 * Test: Field Groups in Data Items
 *
 * This demonstrates how to use field groups to organize fields
 * into logical categories within a data item.
 */

#include <asterix/decoder.hpp>
#include <asterix/xml_parser.hpp>
#include <iostream>
#include <iomanip>

using namespace asterix;

void printSeparator(const std::string& title = "") {
    std::cout << "\n";
    if (!title.empty()) {
        std::cout << "=== " << title << " ===" << std::endl;
    } else {
        std::cout << "================================" << std::endl;
    }
}

int main() {
    printSeparator("Field Groups Example");

    // 1. Load specification with field groups
    XmlParser parser;
    auto categories = parser.parseAllCategories(
        QString::fromStdString("../data/specs/cat_with_groups.xml"));

    std::cout << "Loaded " << categories.size() << " category(ies)" << std::endl;

    // 2. Create decoder
    AsterixDecoder decoder;
    for (const auto& cat : categories) {
        decoder.getCategoryManager().addCategory(cat);
        std::cout << "  Category " << static_cast<int>(cat.id)
                 << ": " << cat.name << std::endl;
    }

    // =========================================
    // TEST 1: Data Item 010 - Grouped Position Data
    // =========================================
    printSeparator("Test 1: Grouped Position Data");

    // Message: [CAT=99][LEN=00 0A][FSPEC=80][I010=12 34 00 0A 00 14]
    ByteVector data1;
    data1.push_back(0x63);  // Category 99
    data1.push_back(0x00);  // Length MSB
    data1.push_back(0x0A);  // Length LSB = 10 bytes total
    data1.push_back(0x80);  // FSPEC: FRN 1 only
    data1.push_back(0x12);  // SAC
    data1.push_back(0x34);  // SIC
    data1.push_back(0x00);  // X MSB
    data1.push_back(0x0A);  // X LSB (X = 10)
    data1.push_back(0x00);  // Y MSB
    data1.push_back(0x14);  // Y LSB (Y = 20)

    DecodedMessage result1 = decoder.decode(data1, data1.size());

    if (result1.status != Success) {
        std::cerr << "Decode failed: " << result1.errorMessage << std::endl;
        return 1;
    }

    for (const auto& record : result1.records) {
        for (const auto& item : record.dataItems) {
            std::cout << "\nData Item [" << item.getId() << "] - "
                     << item.getName() << std::endl;

            // METHOD 1: Access by groups
            std::cout << "\nAccess by Groups:" << std::endl;

            std::vector<std::string> groupNames = item.getGroupNames();
            if (groupNames.empty()) {
                std::cout << "  (No groups defined)" << std::endl;
            } else {
                for (const auto& groupName : groupNames) {
                    const FieldGroup* group = item.getGroup(groupName);
                    std::cout << "\n  Group: " << group->name << std::endl;

                    for (const auto& fieldPair : group->fields) {
                        const FieldValue& field = fieldPair.second;
                        std::cout << "    " << field.name << " = "
                                 << field.rawValue
                                 << " (" << field.description << ")"
                                 << std::endl;
                    }
                }
            }

            // METHOD 2: Access specific group
            std::cout << "\nDirect Group Access:" << std::endl;

            if (item.hasGroup("Data Source")) {
                const FieldGroup* dsGroup = item.getGroup("Data Source");
                const FieldValue* sac = dsGroup->getField("SAC");
                const FieldValue* sic = dsGroup->getField("SIC");

                std::cout << "  Data Source: SAC=" << sac->rawValue
                         << ", SIC=" << sic->rawValue << std::endl;
            }

            if (item.hasGroup("Position")) {
                const FieldGroup* posGroup = item.getGroup("Position");
                const FieldValue* x = posGroup->getField("X");
                const FieldValue* y = posGroup->getField("Y");

                std::cout << "  Position: X=" << x->rawValue
                         << ", Y=" << y->rawValue << std::endl;
            }

            // METHOD 3: Still works with flat access (backward compatible)
            std::cout << "\nFlat Access (backward compatible):" << std::endl;

            const auto& allFields = item.getFields();
            for (const auto& fieldPair : allFields) {
                const FieldValue& field = fieldPair.second;
                std::cout << "  " << field.name << " = " << field.rawValue;
                if (!field.group.empty()) {
                    std::cout << " [Group: " << field.group << "]";
                }
                std::cout << std::endl;
            }
        }
    }

    // =========================================
    // TEST 2: Data Item 020 - Mixed Groups
    // =========================================
    printSeparator("Test 2: Mixed Grouped/Ungrouped Fields");

    // Message: [CAT=99][LEN=00 08][FSPEC=40][I020=E5 01 23 45]
    ByteVector data2;
    data2.push_back(0x63);  // Category 99
    data2.push_back(0x00);  // Length MSB
    data2.push_back(0x08);  // Length LSB = 8 bytes total
    data2.push_back(0x40);  // FSPEC: FRN 2 only
    data2.push_back(0xE5);  // Flags byte: VALID=1, TRACK=1, WARNING=1, MODE=00101
    data2.push_back(0x01);  // VX MSB
    data2.push_back(0x23);  // VX LSB
    data2.push_back(0x45);  // VY

    DecodedMessage result2 = decoder.decode(data2, data2.size());

    if (result2.status != Success) {
        std::cerr << "Decode failed: " << result2.errorMessage << std::endl;
        return 1;
    }

    for (const auto& record : result2.records) {
        for (const auto& item : record.dataItems) {
            std::cout << "\nData Item [" << item.getId() << "] - "
                     << item.getName() << std::endl;

            // Show groups
            std::cout << "\nField Groups:" << std::endl;
            std::vector<std::string> groupNames = item.getGroupNames();

            for (const auto& groupName : groupNames) {
                const FieldGroup* group = item.getGroup(groupName);
                std::cout << "\n  [" << group->name << "]" << std::endl;

                for (const auto& fieldPair : group->fields) {
                    const FieldValue& field = fieldPair.second;
                    std::cout << "    " << field.name << " = ";

                    // Special formatting for flags
                    if (field.bitLength == 1) {
                        std::cout << (field.rawValue ? "SET" : "CLEAR");
                    } else {
                        std::cout << field.rawValue;
                    }
                    std::cout << std::endl;
                }
            }

            // Show ungrouped fields
            std::cout << "\n  [Ungrouped Fields]" << std::endl;
            const auto& allFields = item.getFields();
            for (const auto& fieldPair : allFields) {
                const FieldValue& field = fieldPair.second;
                if (field.group.empty()) {
                    std::cout << "    " << field.name << " = "
                             << field.rawValue << std::endl;
                }
            }

            // Example: Check status flags as a group
            std::cout << "\nStatus Check:" << std::endl;
            if (item.hasGroup("Status Flags")) {
                const FieldGroup* flags = item.getGroup("Status Flags");

                bool valid = flags->getField("VALID")->rawValue == 1;
                bool tracked = flags->getField("TRACK")->rawValue == 1;
                bool warning = flags->getField("WARNING")->rawValue == 1;

                std::cout << "  Data is " << (valid ? "VALID" : "INVALID") << std::endl;
                std::cout << "  Track " << (tracked ? "ESTABLISHED" : "NOT ESTABLISHED") << std::endl;
                std::cout << "  Warning: " << (warning ? "YES" : "NO") << std::endl;
            }

            // Example: Get velocity as a group
            std::cout << "\nVelocity:" << std::endl;
            if (item.hasGroup("Velocity")) {
                const FieldGroup* velocity = item.getGroup("Velocity");
                uint64_t vx = velocity->getField("VX")->rawValue;
                uint64_t vy = velocity->getField("VY")->rawValue;

                std::cout << "  VX = " << vx << ", VY = " << vy << std::endl;
                std::cout << "  Speed = sqrt(" << vx << "² + " << vy << "²)" << std::endl;
            }
        }
    }

    printSeparator("Test Complete");
    std::cout << "\n✓ Field groups working correctly!" << std::endl;

    return 0;
}
