#ifndef ASTERIX_SPEC_TYPES_HPP
#define ASTERIX_SPEC_TYPES_HPP

#include "types.hpp"
#include <map>
#include <string>

namespace asterix {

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
