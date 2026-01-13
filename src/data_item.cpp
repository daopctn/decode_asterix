#include "asterix/data_item.hpp"

namespace asterix {

DataItem::DataItem(const DataItemId& id, const std::string& name)
    : id_(id), name_(name), valueInt_(0) {
}

} // namespace asterix
