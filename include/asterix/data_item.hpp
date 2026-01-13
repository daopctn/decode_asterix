#ifndef ASTERIX_DATA_ITEM_HPP
#define ASTERIX_DATA_ITEM_HPP

#include "types.hpp"
#include <string>

namespace asterix {

// Represents a decoded data item at runtime
class DataItem {
public:
    DataItem(const DataItemId& id, const std::string& name);

    // Getters
    const DataItemId& getId() const { return id_; }
    const std::string& getName() const { return name_; }
    const ByteVector& getRawBytes() const { return rawBytes_; }

    // Decoded values as strings (simplified for display)
    void setValueString(const std::string& val) { valueString_ = val; }
    std::string getValueAsString() const { return valueString_; }

    // Store as integer if needed
    void setValueInt(int64_t val) { valueInt_ = val; }
    int64_t getValueInt() const { return valueInt_; }

    // Set raw bytes
    void setRawBytes(const ByteVector& bytes) { rawBytes_ = bytes; }

private:
    DataItemId id_;
    std::string name_;
    ByteVector rawBytes_;        // Original bytes
    std::string valueString_;    // Decoded as string
    int64_t valueInt_;           // Decoded as integer
};

} // namespace asterix

#endif // ASTERIX_DATA_ITEM_HPP
