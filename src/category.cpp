#include "asterix/category.hpp"

namespace asterix {

Category::Category()
    : id_(0) {
}

Category::Category(const XmlCategory& xmlSpec)
    : id_(xmlSpec.id),
      name_(xmlSpec.name),
      version_(xmlSpec.version),
      uap_(xmlSpec.uap),
      dataItems_(xmlSpec.dataItems) {
}

const XmlDataItem* Category::getDataItemByFRN(FRN frn) const {
    std::map<FRN, DataItemId>::const_iterator uapIt = uap_.find(frn);
    if (uapIt != uap_.end()) {
        std::map<DataItemId, XmlDataItem>::const_iterator itemIt = dataItems_.find(uapIt->second);
        if (itemIt != dataItems_.end()) {
            return &itemIt->second;
        }
    }
    return NULL;
}

const XmlDataItem* Category::getDataItemById(const DataItemId& id) const {
    std::map<DataItemId, XmlDataItem>::const_iterator it = dataItems_.find(id);
    if (it != dataItems_.end()) {
        return &it->second;
    }
    return NULL;
}

bool Category::hasDataItem(const DataItemId& id) const {
    return dataItems_.find(id) != dataItems_.end();
}

bool Category::hasFRN(FRN frn) const {
    return uap_.find(frn) != uap_.end();
}

std::vector<FRN> Category::getAllFRNs() const {
    std::vector<FRN> frns;
    for (std::map<FRN, DataItemId>::const_iterator it = uap_.begin();
         it != uap_.end(); ++it) {
        frns.push_back(it->first);
    }
    return frns;
}

} // namespace asterix
