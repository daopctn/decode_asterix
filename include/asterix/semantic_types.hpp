#ifndef ASTERIX_SEMANTIC_TYPES_HPP
#define ASTERIX_SEMANTIC_TYPES_HPP

#include <vector>
#include <string>
#include <cstdint>

namespace asterix {

// Common structures used across categories
struct DataSourceId {
    uint8_t sac;  // System Area Code
    uint8_t sic;  // System Identification Code

    DataSourceId() : sac(0), sic(0) {}
};

struct Position {
    double latitude;   // degrees
    double longitude;  // degrees

    Position() : latitude(0.0), longitude(0.0) {}
};

struct CartesianPosition {
    double x;  // meters or other unit
    double y;  // meters or other unit

    CartesianPosition() : x(0.0), y(0.0) {}
};

struct Velocity {
    double vx;  // m/s or other unit
    double vy;  // m/s or other unit

    Velocity() : vx(0.0), vy(0.0) {}
};

// Category 1 Record
struct Category1Record {
    DataSourceId dataSource;
    uint8_t messageType;

    Category1Record() : messageType(0) {}
};

// Category 2 Record
struct Category2Record {
    DataSourceId dataSource;
    double timeOfDay;  // seconds
    CartesianPosition position;

    Category2Record() : timeOfDay(0.0) {}
};

// Category 3 Record
struct Category3Record {
    DataSourceId dataSource;
    uint8_t targetStatus;
    uint8_t statusFlags;

    Category3Record() : targetStatus(0), statusFlags(0) {}
};

// Category 4 Record
struct TrackData {
    uint16_t trackId;
    uint16_t trackStatus;

    TrackData() : trackId(0), trackStatus(0) {}
};

struct Category4Record {
    DataSourceId dataSource;
    std::vector<TrackData> tracks;
};

// Category 5 Record
struct Category5Record {
    DataSourceId dataSource;
    uint8_t bit7;
    uint8_t field1;
    uint8_t field2;
    uint8_t field3;
    Position position;  // WGS-84

    Category5Record() : bit7(0), field1(0), field2(0), field3(0) {}
};

// Categories 6-20: Generic structure (no specs available yet)
struct GenericRecord {
    DataSourceId dataSource;
    std::vector<uint8_t> rawData;
};

// Category 21: ADS-B Target Report
struct Category21Record {
    DataSourceId dataSource;
    Position position;
    double altitude;          // feet or meters
    Velocity velocity;
    std::string callsign;
    uint32_t targetAddress;   // 24-bit ICAO address
    double timeOfDay;         // seconds
    uint8_t emitterCategory;

    Category21Record() : altitude(0.0), targetAddress(0), timeOfDay(0.0), emitterCategory(0) {}
};

// Main output structure containing all decoded records
struct AsterixOutput {
    std::vector<Category1Record> cat1;
    std::vector<Category2Record> cat2;
    std::vector<Category3Record> cat3;
    std::vector<Category4Record> cat4;
    std::vector<Category5Record> cat5;
    std::vector<GenericRecord> cat6;
    std::vector<GenericRecord> cat7;
    std::vector<GenericRecord> cat8;
    std::vector<GenericRecord> cat9;
    std::vector<GenericRecord> cat10;
    std::vector<GenericRecord> cat11;
    std::vector<GenericRecord> cat12;
    std::vector<GenericRecord> cat13;
    std::vector<GenericRecord> cat14;
    std::vector<GenericRecord> cat15;
    std::vector<GenericRecord> cat16;
    std::vector<GenericRecord> cat17;
    std::vector<GenericRecord> cat18;
    std::vector<GenericRecord> cat19;
    std::vector<GenericRecord> cat20;
    std::vector<Category21Record> cat21;

    // Status information
    bool success;
    std::string errorMessage;

    AsterixOutput() : success(true) {}
};

} // namespace asterix

#endif // ASTERIX_SEMANTIC_TYPES_HPP
