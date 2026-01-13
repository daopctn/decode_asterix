#include <asterix/decoder.hpp>
#include <asterix/category_manager.hpp>
#include <iostream>
#include <fstream>
#include <iomanip>

using namespace asterix;

ByteVector readBinaryFile(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("Cannot open file: " + path);
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    ByteVector buffer(size);
    if (!file.read(reinterpret_cast<char*>(&buffer[0]), size)) {
        throw std::runtime_error("Cannot read file: " + path);
    }

    return buffer;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <xml_spec> <binary_data>\n";
        std::cerr << "Example: " << argv[0]
                  << " ../data/specs/cat021_v2.5.xml ../data/test_data/cat021_sample1.bin\n";
        return 1;
    }

    try {
        std::cout << "ASTERIX Decoder - Simple Example\n";
        std::cout << "==================================\n\n";

        // Load specification
        std::cout << "Loading specification from: " << argv[1] << "\n";

        // Create decoder
        AsterixDecoder decoder;
        if (!decoder.loadSpecification(QString::fromStdString(argv[1]))) {
            std::cerr << "Failed to load specification\n";
            return 1;
        }

        // Get first category to show info
        const CategoryManager& catMgr = decoder.getCategoryManager();
        if (catMgr.getCategoryCount() > 0) {
            const Category* cat = catMgr.getCategories()[0].getId() ?
                                  &catMgr.getCategories()[0] : NULL;
            if (cat) {
                std::cout << "Loaded specification for Category " << static_cast<int>(cat->getId())
                          << " (" << cat->getName() << ")\n";
                std::cout << "Version: " << cat->getVersion() << "\n\n";
            }
        }

        // Load binary data
        std::cout << "Loading binary data from: " << argv[2] << "\n";
        ByteVector data = readBinaryFile(argv[2]);
        std::cout << "Loaded " << data.size() << " bytes of data\n\n";

        // Print hex dump
        std::cout << "Hex dump:\n";
        for (size_t i = 0; i < data.size(); ++i) {
            std::cout << std::hex << std::setw(2) << std::setfill('0')
                      << static_cast<int>(data[i]) << " ";
            if ((i + 1) % 16 == 0) std::cout << "\n";
        }
        std::cout << std::dec << "\n\n";

        // Decode
        std::cout << "Decoding...\n";
        DecodedMessage result = decoder.decode(data, data.size());

        if (result.status != Success) {
            std::cerr << "Decode error: " << result.errorMessage << "\n";
            return 1;
        }

        // Print results
        std::cout << "Successfully decoded " << result.records.size() << " record(s)\n\n";

        for (size_t i = 0; i < result.records.size(); ++i) {
            const DecodedRecord& record = result.records[i];

            std::cout << "========================================\n";
            std::cout << "Record " << (i + 1) << ":\n";
            std::cout << "========================================\n";
            std::cout << "  Category: " << static_cast<int>(record.category) << "\n";
            std::cout << "  Total Length: " << record.totalLength << " bytes\n";
            std::cout << "  Data Items: " << record.dataItems.size() << "\n";
            std::cout << "  Status: " << (record.status == Success ? "Success" : "Error") << "\n";

            if (record.status != Success) {
                std::cout << "  Error: " << record.errorMessage << "\n";
            }

            std::cout << "\n";

            // Print each data item
            for (size_t j = 0; j < record.dataItems.size(); ++j) {
                const DataItem& item = record.dataItems[j];

                std::cout << "  [" << (j + 1) << "] I0"
                          << static_cast<int>(record.category) << "/"
                          << item.getId() << " - " << item.getName() << ":\n";

                std::cout << "      Value: " << item.getValueAsString() << "\n";

                // Print raw bytes
                const ByteVector& rawBytes = item.getRawBytes();
                std::cout << "      Raw bytes (" << rawBytes.size() << "): ";
                for (size_t k = 0; k < rawBytes.size(); ++k) {
                    std::cout << std::hex << std::setw(2) << std::setfill('0')
                              << static_cast<int>(rawBytes[k]) << " ";
                }
                std::cout << std::dec << "\n\n";
            }
        }

        std::cout << "Decoding completed successfully!\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
