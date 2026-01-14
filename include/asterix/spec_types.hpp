#ifndef ASTERIX_SPEC_TYPES_HPP
#define ASTERIX_SPEC_TYPES_HPP

#include "types.hpp"
#include <map>
#include <string>
#include <vector>

namespace asterix {

// Represents a field within a data item
struct XmlField {
    std::string name;        // e.g., "SAC", "SIC", "STS"
    std::string description; // Field description
    std::string octet;       // e.g., "1", "1-2", "1-3"
    int msb;                 // Most significant bit position
    int lsb;                 // Least significant bit position
    std::string group;       // Optional: group name (e.g., "Data Source", "Position")

    // Computed values
    int startByte;           // Starting byte (0-indexed)
    int endByte;             // Ending byte (0-indexed)
    int bitLength;           // Total bits in this field

    XmlField() : msb(0), lsb(0), startByte(0), endByte(0), bitLength(0) {}
};

// Represents a parsed data item from XML specification
struct XmlDataItem {
    DataItemId id;           // e.g., "010", "040"
    FRN frn;                 // Field Reference Number
    std::string name;        // Human-readable name
    DataItemType type;       // Item type classification

    // For Fixed type (0 = not set)
    size_t fixedLength;

    // For Extended type
    size_t primaryLength;        // 0 = not set
    size_t extensionLength;      // 0 = not set

    // For Repetitive type
    bool isRepetitive;
    size_t repetitiveItemLength; // 0 = not set

    // Additional metadata
    std::string description;
    std::string unit;

    // Field definitions (parsed from <field> elements)
    std::vector<XmlField> fields;

    XmlDataItem()
        : frn(0), type(Fixed), fixedLength(0),
          primaryLength(0), extensionLength(0),
          isRepetitive(false), repetitiveItemLength(0) {}
};

// Represents a parsed category from XML specification
struct XmlCategory {
    CategoryId id;           // e.g., 21
    std::string name;        // e.g., "ADS-B"
    std::string version;     // e.g., "2.5"

    // Map: DataItemId -> XmlDataItem
    std::map<DataItemId, XmlDataItem> dataItems;

    // Map: FRN -> DataItemId (for FSPEC lookup)
    std::map<FRN, DataItemId> uap;  // User Application Profile

    XmlCategory() : id(0) {}

    // Helper to get data item by FRN
    const XmlDataItem* getDataItemByFRN(FRN frn) const {
        std::map<FRN, DataItemId>::const_iterator it = uap.find(frn);
        if (it != uap.end()) {
            std::map<DataItemId, XmlDataItem>::const_iterator itemIt = dataItems.find(it->second);
            if (itemIt != dataItems.end()) {
                return &itemIt->second;
            }
        }
        return NULL;
    }
};

} // namespace asterix

#endif // ASTERIX_SPEC_TYPES_HPP
