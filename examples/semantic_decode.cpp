#include "asterix/decoder.hpp"
#include "asterix/semantic_decoder.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>

using namespace asterix;

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <xml_spec_file> <binary_data_file>" << std::endl;
        std::cerr << "Example: " << argv[0] << " data/specs/categories_1_to_5.xml data/test_data/cat021_sample1.bin" << std::endl;
        return 1;
    }

    std::string xmlFile = argv[1];
    std::string dataFile = argv[2];

    // Initialize decoder
    AsterixDecoder decoder;

    // Load specifications (load all categories from XML)
    std::cout << "Loading specifications from: " << xmlFile << std::endl;
    if (!decoder.loadAllSpecifications(QString::fromStdString(xmlFile))) {
        std::cerr << "Failed to load specifications!" << std::endl;
        return 1;
    }

    // Read binary data
    std::ifstream file(dataFile.c_str(), std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open data file: " << dataFile << std::endl;
        return 1;
    }

    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
    file.close();

    std::cout << "Read " << data.size() << " bytes of binary data" << std::endl;

    // Decode to semantic structs using single function
    AsterixOutput output;
    DecodeStatus status = decodeAsterixToStruct(decoder, data, data.size(), &output);

    if (status != Success) {
        std::cerr << "Decode failed: " << output.errorMessage << std::endl;
        return 1;
    }

    std::cout << "\n========== DECODE SUCCESS ==========" << std::endl;
    std::cout << std::fixed << std::setprecision(6);

    // Display Category 1 records
    if (!output.cat1.empty()) {
        std::cout << "\n--- Category 1 Records (" << output.cat1.size() << ") ---" << std::endl;
        for (size_t i = 0; i < output.cat1.size(); ++i) {
            const Category1Record& rec = output.cat1[i];
            std::cout << "  Record " << (i + 1) << ":" << std::endl;
            std::cout << "    Data Source: SAC=" << static_cast<int>(rec.dataSource.sac)
                      << " SIC=" << static_cast<int>(rec.dataSource.sic) << std::endl;
            std::cout << "    Message Type: " << static_cast<int>(rec.messageType) << std::endl;
        }
    }

    // Display Category 2 records
    if (!output.cat2.empty()) {
        std::cout << "\n--- Category 2 Records (" << output.cat2.size() << ") ---" << std::endl;
        for (size_t i = 0; i < output.cat2.size(); ++i) {
            const Category2Record& rec = output.cat2[i];
            std::cout << "  Record " << (i + 1) << ":" << std::endl;
            std::cout << "    Data Source: SAC=" << static_cast<int>(rec.dataSource.sac)
                      << " SIC=" << static_cast<int>(rec.dataSource.sic) << std::endl;
            std::cout << "    Time of Day: " << rec.timeOfDay << " seconds" << std::endl;
            std::cout << "    Position: X=" << rec.position.x << ", Y=" << rec.position.y << std::endl;
        }
    }

    // Display Category 3 records
    if (!output.cat3.empty()) {
        std::cout << "\n--- Category 3 Records (" << output.cat3.size() << ") ---" << std::endl;
        for (size_t i = 0; i < output.cat3.size(); ++i) {
            const Category3Record& rec = output.cat3[i];
            std::cout << "  Record " << (i + 1) << ":" << std::endl;
            std::cout << "    Data Source: SAC=" << static_cast<int>(rec.dataSource.sac)
                      << " SIC=" << static_cast<int>(rec.dataSource.sic) << std::endl;
            std::cout << "    Target Status: " << static_cast<int>(rec.targetStatus) << std::endl;
            std::cout << "    Status Flags: 0x" << std::hex << static_cast<int>(rec.statusFlags)
                      << std::dec << std::endl;
        }
    }

    // Display Category 4 records
    if (!output.cat4.empty()) {
        std::cout << "\n--- Category 4 Records (" << output.cat4.size() << ") ---" << std::endl;
        for (size_t i = 0; i < output.cat4.size(); ++i) {
            const Category4Record& rec = output.cat4[i];
            std::cout << "  Record " << (i + 1) << ":" << std::endl;
            std::cout << "    Data Source: SAC=" << static_cast<int>(rec.dataSource.sac)
                      << " SIC=" << static_cast<int>(rec.dataSource.sic) << std::endl;
            std::cout << "    Tracks (" << rec.tracks.size() << "):" << std::endl;
            for (size_t j = 0; j < rec.tracks.size(); ++j) {
                std::cout << "      Track " << (j + 1) << ": ID=" << rec.tracks[j].trackId
                          << " Status=0x" << std::hex << rec.tracks[j].trackStatus << std::dec << std::endl;
            }
        }
    }

    // Display Category 5 records
    if (!output.cat5.empty()) {
        std::cout << "\n--- Category 5 Records (" << output.cat5.size() << ") ---" << std::endl;
        for (size_t i = 0; i < output.cat5.size(); ++i) {
            const Category5Record& rec = output.cat5[i];
            std::cout << "  Record " << (i + 1) << ":" << std::endl;
            std::cout << "    Data Source: SAC=" << static_cast<int>(rec.dataSource.sac)
                      << " SIC=" << static_cast<int>(rec.dataSource.sic) << std::endl;
            std::cout << "    Position (WGS-84): Lat=" << rec.position.latitude << "°, Lon="
                      << rec.position.longitude << "°" << std::endl;
            std::cout << "    Status: Bit7=" << static_cast<int>(rec.bit7)
                      << " Field1=" << static_cast<int>(rec.field1)
                      << " Field2=" << static_cast<int>(rec.field2)
                      << " Field3=" << static_cast<int>(rec.field3) << std::endl;
        }
    }

    // Display Category 21 records (ADS-B)
    if (!output.cat21.empty()) {
        std::cout << "\n--- Category 21 ADS-B Records (" << output.cat21.size() << ") ---" << std::endl;
        for (size_t i = 0; i < output.cat21.size(); ++i) {
            const Category21Record& rec = output.cat21[i];
            std::cout << "  Record " << (i + 1) << ":" << std::endl;
            std::cout << "    Data Source: SAC=" << static_cast<int>(rec.dataSource.sac)
                      << " SIC=" << static_cast<int>(rec.dataSource.sic) << std::endl;
            std::cout << "    Position: Lat=" << rec.position.latitude << "°, Lon="
                      << rec.position.longitude << "°" << std::endl;
            std::cout << "    Altitude: " << rec.altitude << " ft" << std::endl;
            std::cout << "    Velocity: Vx=" << rec.velocity.vx << " m/s, Vy="
                      << rec.velocity.vy << " m/s" << std::endl;
            std::cout << "    Time of Day: " << rec.timeOfDay << " seconds" << std::endl;
            std::cout << "    Target Address: 0x" << std::hex << rec.targetAddress << std::dec << std::endl;
            if (!rec.callsign.empty()) {
                std::cout << "    Callsign: " << rec.callsign << std::endl;
            }
            std::cout << "    Emitter Category: " << static_cast<int>(rec.emitterCategory) << std::endl;
        }
    }

    // Display other categories (6-20) if present
    int totalGeneric = output.cat6.size() + output.cat7.size() + output.cat8.size() +
                       output.cat9.size() + output.cat10.size() + output.cat11.size() +
                       output.cat12.size() + output.cat13.size() + output.cat14.size() +
                       output.cat15.size() + output.cat16.size() + output.cat17.size() +
                       output.cat18.size() + output.cat19.size() + output.cat20.size();

    if (totalGeneric > 0) {
        std::cout << "\n--- Categories 6-20 (Generic) ---" << std::endl;
        std::cout << "Total generic records: " << totalGeneric << std::endl;
    }

    std::cout << "\n====================================\n" << std::endl;

    return 0;
}
