#include "asterix/xml_parser.hpp"
#include "asterix/exceptions.hpp"
#include <QFile>
#include <QDomElement>

namespace asterix {

XmlParser::XmlParser() {
}

XmlParser::~XmlParser() {
}

XmlCategory XmlParser::parseFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw XmlParseException("Cannot open file: " + filePath.toStdString());
    }

    QDomDocument doc;
    QString errorMsg;
    int errorLine, errorColumn;

    if (!doc.setContent(&file, &errorMsg, &errorLine, &errorColumn)) {
        file.close();
        throw XmlParseException("Parse error at line " +
                               QString::number(errorLine).toStdString() +
                               ", column " + QString::number(errorColumn).toStdString() +
                               ": " + errorMsg.toStdString());
    }

    file.close();

    QDomElement root = doc.documentElement();

    // Support both formats: <TLV> or <Category>
    QDomElement categoryElement;
    if (root.tagName() == "TLV") {
        // New format: <TLV><category>
        categoryElement = root.firstChildElement("category");
    } else if (root.tagName() == "Category" || root.tagName() == "category") {
        // Old format: <Category> as root
        categoryElement = root;
    } else {
        // Try to find Category child
        categoryElement = root.firstChildElement("Category");
        if (categoryElement.isNull()) {
            categoryElement = root.firstChildElement("category");
        }
    }

    if (categoryElement.isNull()) {
        throw XmlParseException("No category element found");
    }

    return parseCategory(categoryElement);
}

std::vector<XmlCategory> XmlParser::parseAllCategories(const QString& filePath) {
    std::vector<XmlCategory> categories;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw XmlParseException("Cannot open file: " + filePath.toStdString());
    }

    QDomDocument doc;
    QString errorMsg;
    int errorLine, errorColumn;

    if (!doc.setContent(&file, &errorMsg, &errorLine, &errorColumn)) {
        file.close();
        throw XmlParseException("Parse error at line " +
                               QString::number(errorLine).toStdString() +
                               ", column " + QString::number(errorColumn).toStdString() +
                               ": " + errorMsg.toStdString());
    }

    file.close();

    QDomElement root = doc.documentElement();

    // Find all category elements
    QDomElement categoryElement;

    if (root.tagName() == "TLV") {
        // New format: <TLV><category>...</category><category>...</category>
        categoryElement = root.firstChildElement("category");
        while (!categoryElement.isNull()) {
            XmlCategory cat = parseCategory(categoryElement);
            categories.push_back(cat);
            categoryElement = categoryElement.nextSiblingElement("category");
        }
    } else if (root.tagName() == "Category" || root.tagName() == "category") {
        // Single category as root
        XmlCategory cat = parseCategory(root);
        categories.push_back(cat);
    } else {
        // Try to find all Category children
        categoryElement = root.firstChildElement("Category");
        while (!categoryElement.isNull()) {
            XmlCategory cat = parseCategory(categoryElement);
            categories.push_back(cat);
            categoryElement = categoryElement.nextSiblingElement("Category");
        }

        // Also try lowercase
        if (categories.empty()) {
            categoryElement = root.firstChildElement("category");
            while (!categoryElement.isNull()) {
                XmlCategory cat = parseCategory(categoryElement);
                categories.push_back(cat);
                categoryElement = categoryElement.nextSiblingElement("category");
            }
        }
    }

    if (categories.empty()) {
        throw XmlParseException("No category elements found");
    }

    return categories;
}

XmlCategory XmlParser::parseString(const QString& xmlContent) {
    QDomDocument doc;
    QString errorMsg;
    int errorLine, errorColumn;

    if (!doc.setContent(xmlContent, &errorMsg, &errorLine, &errorColumn)) {
        throw XmlParseException("Parse error at line " +
                               QString::number(errorLine).toStdString() +
                               ", column " + QString::number(errorColumn).toStdString() +
                               ": " + errorMsg.toStdString());
    }

    QDomElement root = doc.documentElement();

    // Handle both cases: <Category> as root or under <AsterixSpecification>
    QDomElement categoryElement;
    if (root.tagName() == "Category") {
        categoryElement = root;
    } else {
        categoryElement = root.firstChildElement("Category");
    }

    if (categoryElement.isNull()) {
        throw XmlParseException("No Category element found");
    }

    return parseCategory(categoryElement);
}

XmlCategory XmlParser::parseCategory(const QDomElement& categoryElement) {
    XmlCategory category;

    // Parse category attributes - support both "id" and "cat"
    QString catAttr = getAttribute(categoryElement, "cat", "");
    if (catAttr.isEmpty()) {
        catAttr = getAttribute(categoryElement, "id", "0");
    }
    category.id = static_cast<CategoryId>(catAttr.toUInt());

    category.name = getAttribute(categoryElement, "name", "").toStdString();
    category.version = getAttribute(categoryElement, "version", "").toStdString();

    // Parse DataItems - support both <DataItem> and <dataitem>
    // First try old format with <DataItems> wrapper
    QDomElement dataItemsElement = categoryElement.firstChildElement("DataItems");
    QDomElement dataItemElement;

    if (!dataItemsElement.isNull()) {
        // Old format: <DataItems><DataItem>...</DataItem></DataItems>
        dataItemElement = dataItemsElement.firstChildElement("DataItem");
    } else {
        // New format: direct children <dataitem>
        dataItemElement = categoryElement.firstChildElement("dataitem");
        if (dataItemElement.isNull()) {
            dataItemElement = categoryElement.firstChildElement("DataItem");
        }
    }

    while (!dataItemElement.isNull()) {
        XmlDataItem item = parseDataItem(dataItemElement);
        category.dataItems[item.id] = item;

        // Auto-build UAP from FRN
        if (item.frn > 0) {
            category.uap[item.frn] = item.id;
        }

        dataItemElement = dataItemElement.nextSiblingElement(dataItemElement.tagName());
    }

    return category;
}

XmlDataItem XmlParser::parseDataItem(const QDomElement& dataItemElement) {
    XmlDataItem item;

    // Parse basic attributes
    item.id = getAttribute(dataItemElement, "id", "").toStdString();
    item.frn = static_cast<FRN>(getAttribute(dataItemElement, "frn", "0").toUInt());

    // Parse child elements
    item.name = getChildText(dataItemElement, "name", "").toStdString();

    // Support both "description" and "definition"
    item.description = getChildText(dataItemElement, "description", "").toStdString();
    if (item.description.empty()) {
        item.description = getChildText(dataItemElement, "definition", "").toStdString();
    }

    item.unit = getChildText(dataItemElement, "unit", "").toStdString();

    // Parse type - support both <type> element and "format" attribute
    QString typeStr = getAttribute(dataItemElement, "format", "");
    if (typeStr.isEmpty()) {
        typeStr = getChildText(dataItemElement, "type", "Fixed");
    }
    item.type = parseDataItemType(typeStr);

    // Parse length - support both attribute and child element
    QString lengthStr = getAttribute(dataItemElement, "length", "");
    if (!lengthStr.isEmpty()) {
        item.fixedLength = lengthStr.toUInt();
    } else {
        item.fixedLength = getChildText(dataItemElement, "length", "0").toUInt();
    }

    // Parse type-specific attributes
    switch (item.type) {
        case Fixed:
            // fixedLength already parsed above
            break;

        case Extended:
            item.primaryLength = getChildText(dataItemElement, "primaryLength", "1").toUInt();
            item.extensionLength = getChildText(dataItemElement, "extensionLength", "1").toUInt();
            break;

        case Repetitive:
            item.isRepetitive = true;
            item.repetitiveItemLength = getChildText(dataItemElement, "itemLength", "0").toUInt();
            break;

        case Compound:
            // Compound items would need more complex parsing
            break;
    }

    // Parse field definitions
    QDomElement fieldElement = dataItemElement.firstChildElement("field");
    while (!fieldElement.isNull()) {
        XmlField field = parseField(fieldElement);
        item.fields.push_back(field);
        fieldElement = fieldElement.nextSiblingElement("field");
    }

    return item;
}

DataItemType XmlParser::parseDataItemType(const QString& typeStr) {
    if (typeStr.compare("Fixed", Qt::CaseInsensitive) == 0) {
        return Fixed;
    } else if (typeStr.compare("Extended", Qt::CaseInsensitive) == 0) {
        return Extended;
    } else if (typeStr.compare("Repetitive", Qt::CaseInsensitive) == 0) {
        return Repetitive;
    } else if (typeStr.compare("Compound", Qt::CaseInsensitive) == 0) {
        return Compound;
    }

    return Fixed; // Default
}

XmlField XmlParser::parseField(const QDomElement& fieldElement) {
    XmlField field;

    // Parse attributes
    field.octet = getAttribute(fieldElement, "octet", "").toStdString();
    field.msb = getAttribute(fieldElement, "msb", "0").toInt();
    field.lsb = getAttribute(fieldElement, "lsb", "0").toInt();
    field.group = getAttribute(fieldElement, "group", "").toStdString();  // Optional group name

    // Parse child elements
    field.name = getChildText(fieldElement, "name", "").toStdString();

    // Support both "desc" and "description"
    field.description = getChildText(fieldElement, "desc", "").toStdString();
    if (field.description.empty()) {
        field.description = getChildText(fieldElement, "description", "").toStdString();
    }

    // Group can also be specified as child element
    if (field.group.empty()) {
        field.group = getChildText(fieldElement, "group", "").toStdString();
    }

    // Compute derived values from octet string
    // Examples: "1", "1-2", "1-3"
    if (!field.octet.empty()) {
        size_t dashPos = field.octet.find('-');
        if (dashPos != std::string::npos) {
            // Multi-byte field: "1-3"
            field.startByte = std::stoi(field.octet.substr(0, dashPos)) - 1;  // Convert to 0-indexed
            field.endByte = std::stoi(field.octet.substr(dashPos + 1)) - 1;
        } else {
            // Single byte field: "1"
            field.startByte = std::stoi(field.octet) - 1;  // Convert to 0-indexed
            field.endByte = field.startByte;
        }
    }

    // Calculate bit length
    field.bitLength = field.msb - field.lsb + 1;

    return field;
}

QString XmlParser::getChildText(const QDomElement& parent,
                                 const QString& tagName,
                                 const QString& defaultValue) const {
    QDomElement child = parent.firstChildElement(tagName);
    if (child.isNull()) {
        return defaultValue;
    }
    return child.text();
}

QString XmlParser::getAttribute(const QDomElement& element,
                                const QString& attrName,
                                const QString& defaultValue) const {
    if (element.hasAttribute(attrName)) {
        return element.attribute(attrName);
    }
    return defaultValue;
}

} // namespace asterix
