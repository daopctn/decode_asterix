#include <asterix/decoder.hpp>
#include <asterix/xml_parser.hpp>
#include <asterix/spec_types.hpp>
#include <iostream>
#include <cassert>

using namespace asterix;

void testXmlParser() {
    std::cout << "Testing XML Parser..." << std::endl;

    const QString xmlContent =
        "<?xml version=\"1.0\"?>"
        "<Category id=\"21\" name=\"ADS-B\">"
        "  <UAP>"
        "    <UAPItem frn=\"1\" id=\"010\"/>"
        "  </UAP>"
        "  <DataItems>"
        "    <DataItem id=\"010\" frn=\"1\">"
        "      <name>Data Source Identifier</name>"
        "      <type>Fixed</type>"
        "      <length>2</length>"
        "    </DataItem>"
        "  </DataItems>"
        "</Category>";

    XmlParser parser;
    XmlCategory cat = parser.parseString(xmlContent);

    assert(cat.id == 21);
    assert(cat.name == "ADS-B");
    assert(cat.dataItems.size() == 1);
    assert(cat.uap.size() == 1);

    std::cout << "  ✓ XML Parser test passed!" << std::endl;
}

void testDecoder() {
    std::cout << "Testing Decoder..." << std::endl;

    // Create test spec
    XmlCategory xmlSpec;
    xmlSpec.id = 21;
    xmlSpec.name = "ADS-B";

    XmlDataItem item010;
    item010.id = "010";
    item010.frn = 1;
    item010.name = "Data Source Identifier";
    item010.type = Fixed;
    item010.fixedLength = 2;

    xmlSpec.dataItems["010"] = item010;
    xmlSpec.uap[1] = "010";

    // Create decoder and add category
    AsterixDecoder decoder;
    decoder.getCategoryManager().addCategory(xmlSpec);

    assert(decoder.hasCategory(21));

    // Test message: [CAT=21][LEN=00 06][FSPEC=80][I010=12 34]
    ByteVector data;
    data.push_back(0x15);  // Category 21
    data.push_back(0x00);  // Length MSB
    data.push_back(0x06);  // Length LSB = 6 bytes total
    data.push_back(0x80);  // FSPEC: FRN 1 only
    data.push_back(0x12);  // I010 SAC
    data.push_back(0x34);  // I010 SIC

    DecodedMessage result = decoder.decode(data, data.size());

    std::cout << "    Status: " << result.status << std::endl;
    std::cout << "    Records: " << result.records.size() << std::endl;
    if (result.records.size() > 0) {
        std::cout << "    Data items: " << result.records[0].dataItems.size() << std::endl;
        std::cout << "    Record status: " << result.records[0].status << std::endl;
        if (!result.records[0].errorMessage.empty()) {
            std::cout << "    Error: " << result.records[0].errorMessage << std::endl;
        }
    }

    assert(result.status == Success);
    assert(result.records.size() == 1);
    assert(result.records[0].category == 21);
    assert(result.records[0].dataItems.size() == 1);
    assert(result.records[0].dataItems[0].getId() == "010");

    std::cout << "  ✓ Decoder test passed!" << std::endl;
}

void testFspecParsing() {
    std::cout << "Testing FSPEC Parsing..." << std::endl;

    // Create test spec with multiple items
    XmlCategory xmlSpec;
    xmlSpec.id = 21;
    xmlSpec.name = "ADS-B";

    XmlDataItem item010;
    item010.id = "010";
    item010.frn = 1;
    item010.name = "Data Source Identifier";
    item010.type = Fixed;
    item010.fixedLength = 2;

    XmlDataItem item161;
    item161.id = "161";
    item161.frn = 3;
    item161.name = "Track Number";
    item161.type = Fixed;
    item161.fixedLength = 2;

    xmlSpec.dataItems["010"] = item010;
    xmlSpec.dataItems["161"] = item161;
    xmlSpec.uap[1] = "010";
    xmlSpec.uap[3] = "161";

    AsterixDecoder decoder;
    decoder.getCategoryManager().addCategory(xmlSpec);

    // Test message with FRNs 1 and 3: FSPEC=A0 (10100000)
    // Total: CAT(1) + LEN(2) + FSPEC(1) + I010(2) + I161(2) = 8 bytes
    ByteVector data;
    data.push_back(0x15);  // Category 21
    data.push_back(0x00);  // Length MSB
    data.push_back(0x08);  // Length LSB = 8 bytes total
    data.push_back(0xA0);  // FSPEC: FRNs 1, 3
    data.push_back(0x12);  // I010 SAC
    data.push_back(0x34);  // I010 SIC
    data.push_back(0x00);  // I161 Track MSB
    data.push_back(0x42);  // I161 Track LSB

    DecodedMessage result = decoder.decode(data, data.size());

    std::cout << "    Status: " << result.status << std::endl;
    std::cout << "    Records: " << result.records.size() << std::endl;
    if (result.records.size() > 0) {
        std::cout << "    Data items: " << result.records[0].dataItems.size() << std::endl;
        if (!result.records[0].errorMessage.empty()) {
            std::cout << "    Error: " << result.records[0].errorMessage << std::endl;
        }
    }
    if (!result.errorMessage.empty()) {
        std::cout << "    Message error: " << result.errorMessage << std::endl;
    }

    assert(result.status == Success);
    assert(result.records.size() == 1);
    assert(result.records[0].dataItems.size() == 2);
    assert(result.records[0].dataItems[0].getId() == "010");
    assert(result.records[0].dataItems[1].getId() == "161");

    std::cout << "  ✓ FSPEC parsing test passed!" << std::endl;
}

void testRealData() {
    std::cout << "Testing with real XML spec..." << std::endl;

    try {
        XmlParser parser;
        XmlCategory spec = parser.parseFile(QString::fromStdString("../data/specs/cat021.xml"));

        assert(spec.id == 21);
        assert(!spec.name.empty());

        std::cout << "  ✓ Real XML spec loaded successfully!" << std::endl;
        std::cout << "    Category: " << static_cast<int>(spec.id) << " (" << spec.name << ")" << std::endl;
        std::cout << "    Data items: " << spec.dataItems.size() << std::endl;

    } catch (const std::exception& e) {
        std::cout << "  ⚠ Could not load real XML spec (this is OK if file doesn't exist)" << std::endl;
        std::cout << "    Error: " << e.what() << std::endl;
    }
}

void testMultipleCategories() {
    std::cout << "Testing multiple categories..." << std::endl;

    try {
        // Load multiple categories from XML
        AsterixDecoder decoder;
        bool success = decoder.loadAllSpecifications(
            QString::fromStdString("../data/specs/multi_categories.xml"));

        if (!success) {
            std::cout << "  ⚠ Could not load multi-category XML (this is OK if file doesn't exist)" << std::endl;
            return;
        }

        // Check that all categories are loaded
        assert(decoder.hasCategory(21));
        assert(decoder.hasCategory(48));
        assert(decoder.hasCategory(62));

        const CategoryManager& catMgr = decoder.getCategoryManager();
        assert(catMgr.getCategoryCount() == 3);

        std::cout << "  ✓ Multiple categories loaded successfully!" << std::endl;
        std::cout << "    Total categories: " << catMgr.getCategoryCount() << std::endl;

        // Print each category
        const std::vector<Category>& cats = catMgr.getCategories();
        for (size_t i = 0; i < cats.size(); ++i) {
            std::cout << "    [" << (i + 1) << "] Category "
                      << static_cast<int>(cats[i].getId())
                      << ": " << cats[i].getName() << std::endl;
        }

        // Test that different categories decode differently
        // Create test message for CAT 21
        ByteVector data21;
        data21.push_back(0x15);  // Category 21
        data21.push_back(0x00);
        data21.push_back(0x06);  // Length
        data21.push_back(0x80);  // FSPEC
        data21.push_back(0xAA);
        data21.push_back(0xBB);

        DecodedMessage result21 = decoder.decode(data21, data21.size());
        assert(result21.status == Success);
        assert(result21.records[0].category == 21);

        // Create test message for CAT 48
        ByteVector data48;
        data48.push_back(0x30);  // Category 48
        data48.push_back(0x00);
        data48.push_back(0x06);  // Length
        data48.push_back(0x80);  // FSPEC
        data48.push_back(0xCC);
        data48.push_back(0xDD);

        DecodedMessage result48 = decoder.decode(data48, data48.size());
        assert(result48.status == Success);
        assert(result48.records[0].category == 48);

        std::cout << "  ✓ Different categories decode correctly!" << std::endl;

    } catch (const std::exception& e) {
        std::cout << "  ⚠ Error: " << e.what() << std::endl;
    }
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "ASTERIX Decoder - Test Suite" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;

    try {
        testXmlParser();
        std::cout << std::endl;

        testDecoder();
        std::cout << std::endl;

        testFspecParsing();
        std::cout << std::endl;

        testRealData();
        std::cout << std::endl;

        testMultipleCategories();
        std::cout << std::endl;

        std::cout << "========================================" << std::endl;
        std::cout << "✓ All tests passed!" << std::endl;
        std::cout << "========================================" << std::endl;

        return 0;

    } catch (const std::exception& e) {
        std::cerr << std::endl;
        std::cerr << "========================================" << std::endl;
        std::cerr << "✗ Test failed with exception:" << std::endl;
        std::cerr << "  " << e.what() << std::endl;
        std::cerr << "========================================" << std::endl;
        return 1;
    }
}
