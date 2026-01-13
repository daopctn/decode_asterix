#ifndef ASTERIX_CATEGORY_HPP
#define ASTERIX_CATEGORY_HPP

#include "types.hpp"
#include "spec_types.hpp"
#include <map>
#include <string>

namespace asterix {

// Runtime Category class (different from XmlCategory which is spec)
class Category {
public:
    Category();
    explicit Category(const XmlCategory& xmlSpec);

    // Getters
    CategoryId getId() const { return id_; }
    const std::string& getName() const { return name_; }
    const std::string& getVersion() const { return version_; }

    // Get data item spec by FRN
    const XmlDataItem* getDataItemByFRN(FRN frn) const;

    // Get data item spec by ID
    const XmlDataItem* getDataItemById(const DataItemId& id) const;

    // Check if data item exists
    bool hasDataItem(const DataItemId& id) const;
    bool hasFRN(FRN frn) const;

    // Get all FRNs
    std::vector<FRN> getAllFRNs() const;

private:
    CategoryId id_;
    std::string name_;
    std::string version_;

    // Map: FRN -> DataItemId
    std::map<FRN, DataItemId> uap_;

    // Map: DataItemId -> XmlDataItem spec
    std::map<DataItemId, XmlDataItem> dataItems_;
};

} // namespace asterix

#endif // ASTERIX_CATEGORY_HPP
