#ifndef ASTERIX_CATEGORY_MANAGER_HPP
#define ASTERIX_CATEGORY_MANAGER_HPP

#include "category.hpp"
#include "spec_types.hpp"
#include <vector>
#include <QString>

namespace asterix {

// Manages multiple categories
class CategoryManager {
public:
    CategoryManager();
    ~CategoryManager();

    // Load category from XML specification (loads first category)
    bool loadCategoryFromXml(const QString& xmlFilePath);

    // Load ALL categories from XML file
    bool loadAllCategoriesFromXml(const QString& xmlFilePath);

    // Add single category from XmlCategory spec
    void addCategory(const XmlCategory& xmlSpec);

    // Add multiple categories at once
    void addCategories(const std::vector<XmlCategory>& xmlSpecs);

    // Get category by ID
    Category* getCategory(CategoryId catId);
    const Category* getCategory(CategoryId catId) const;

    // Check if category exists
    bool hasCategory(CategoryId catId) const;

    // Get all loaded categories
    const std::vector<Category>& getCategories() const { return categories_; }

    // Get number of loaded categories
    size_t getCategoryCount() const { return categories_.size(); }

    // Clear all categories
    void clear();

private:
    std::vector<Category> categories_;

    // Find index of category by ID (-1 if not found)
    int findCategoryIndex(CategoryId catId) const;
};

} // namespace asterix

#endif // ASTERIX_CATEGORY_MANAGER_HPP
