#ifndef ASTERIX_DATA_ITEM_HPP
#define ASTERIX_DATA_ITEM_HPP

#include "types.hpp"
#include <string>
#include <map>
#include <vector>

namespace asterix {

// Represents a decoded field value
struct FieldValue {
    std::string name;         // Field name (e.g., "SAC", "SIC")
    std::string description;  // Field description
    uint64_t rawValue;        // Raw integer value
    std::string displayValue; // Formatted display value
    int bitLength;            // Number of bits
    std::string group;        // Optional: group name this field belongs to

    FieldValue() : rawValue(0), bitLength(0) {}
};

// Represents a group of related fields
struct FieldGroup {
    std::string name;         // Group name (e.g., "Data Source", "Position")
    std::string description;  // Group description
    std::map<std::string, FieldValue> fields;  // Fields in this group

    FieldGroup() {}
    FieldGroup(const std::string& n) : name(n) {}
    FieldGroup(const std::string& n, const std::string& d) : name(n), description(d) {}

    // Add field to group
    void addField(const FieldValue& field) {
        fields[field.name] = field;
    }

    // Check if field exists
    bool hasField(const std::string& fieldName) const {
        return fields.find(fieldName) != fields.end();
    }

    // Get field by name
    const FieldValue* getField(const std::string& fieldName) const {
        std::map<std::string, FieldValue>::const_iterator it = fields.find(fieldName);
        return (it != fields.end()) ? &it->second : NULL;
    }
};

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

    // Field management (flat structure - backward compatible)
    void addField(const FieldValue& field) { fields_[field.name] = field; }
    const std::map<std::string, FieldValue>& getFields() const { return fields_; }
    bool hasField(const std::string& fieldName) const {
        return fields_.find(fieldName) != fields_.end();
    }
    const FieldValue* getField(const std::string& fieldName) const {
        std::map<std::string, FieldValue>::const_iterator it = fields_.find(fieldName);
        return (it != fields_.end()) ? &it->second : NULL;
    }

    // Field group management (hierarchical structure)
    void addFieldGroup(const FieldGroup& group) {
        fieldGroups_[group.name] = group;
    }

    void addFieldToGroup(const std::string& groupName, const FieldValue& field) {
        // Create group if it doesn't exist
        if (fieldGroups_.find(groupName) == fieldGroups_.end()) {
            fieldGroups_[groupName] = FieldGroup(groupName);
        }
        fieldGroups_[groupName].addField(field);

        // Also add to flat structure for backward compatibility
        FieldValue fieldCopy = field;
        fieldCopy.group = groupName;
        fields_[field.name] = fieldCopy;
    }

    bool hasGroup(const std::string& groupName) const {
        return fieldGroups_.find(groupName) != fieldGroups_.end();
    }

    const FieldGroup* getGroup(const std::string& groupName) const {
        std::map<std::string, FieldGroup>::const_iterator it = fieldGroups_.find(groupName);
        return (it != fieldGroups_.end()) ? &it->second : NULL;
    }

    const std::map<std::string, FieldGroup>& getGroups() const {
        return fieldGroups_;
    }

    // Get all group names
    std::vector<std::string> getGroupNames() const {
        std::vector<std::string> names;
        for (std::map<std::string, FieldGroup>::const_iterator it = fieldGroups_.begin();
             it != fieldGroups_.end(); ++it) {
            names.push_back(it->first);
        }
        return names;
    }

private:
    DataItemId id_;
    std::string name_;
    ByteVector rawBytes_;        // Original bytes
    std::string valueString_;    // Decoded as string
    int64_t valueInt_;           // Decoded as integer

    // Individual field values (flat structure)
    std::map<std::string, FieldValue> fields_;

    // Field groups (hierarchical structure)
    std::map<std::string, FieldGroup> fieldGroups_;
};

} // namespace asterix

#endif // ASTERIX_DATA_ITEM_HPP
