#include "asterix/category_manager.hpp"
#include "asterix/xml_parser.hpp"
#include "asterix/exceptions.hpp"

namespace asterix {

CategoryManager::CategoryManager() {
}

CategoryManager::~CategoryManager() {
}

bool CategoryManager::loadCategoryFromXml(const QString& xmlFilePath) {
    try {
        XmlParser parser;
        XmlCategory xmlSpec = parser.parseFile(xmlFilePath);
        addCategory(xmlSpec);
        return true;
    } catch (const XmlParseException&) {
        return false;
    }
}

bool CategoryManager::loadAllCategoriesFromXml(const QString& xmlFilePath) {
    try {
        XmlParser parser;
        std::vector<XmlCategory> xmlSpecs = parser.parseAllCategories(xmlFilePath);
        addCategories(xmlSpecs);
        return true;
    } catch (const XmlParseException&) {
        return false;
    }
}

void CategoryManager::addCategory(const XmlCategory& xmlSpec) {
    // Check if category already exists
    int index = findCategoryIndex(xmlSpec.id);

    if (index >= 0) {
        // Replace existing category
        categories_[index] = Category(xmlSpec);
    } else {
        // Add new category
        categories_.push_back(Category(xmlSpec));
    }
}

void CategoryManager::addCategories(const std::vector<XmlCategory>& xmlSpecs) {
    for (size_t i = 0; i < xmlSpecs.size(); ++i) {
        addCategory(xmlSpecs[i]);
    }
}

Category* CategoryManager::getCategory(CategoryId catId) {
    int index = findCategoryIndex(catId);
    if (index >= 0) {
        return &categories_[index];
    }
    return NULL;
}

const Category* CategoryManager::getCategory(CategoryId catId) const {
    int index = findCategoryIndex(catId);
    if (index >= 0) {
        return &categories_[index];
    }
    return NULL;
}

bool CategoryManager::hasCategory(CategoryId catId) const {
    return findCategoryIndex(catId) >= 0;
}

void CategoryManager::clear() {
    categories_.clear();
}

int CategoryManager::findCategoryIndex(CategoryId catId) const {
    for (size_t i = 0; i < categories_.size(); ++i) {
        if (categories_[i].getId() == catId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

} // namespace asterix
