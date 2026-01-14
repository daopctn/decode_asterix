#ifndef ASTERIX_XML_PARSER_HPP
#define ASTERIX_XML_PARSER_HPP

#include "spec_types.hpp"
#include <QString>
#include <QDomDocument>

namespace asterix {

class XmlParser {
public:
    XmlParser();
    ~XmlParser();

    // Parse XML file and return FIRST category specification
    XmlCategory parseFile(const QString& filePath);

    // Parse ALL categories from XML file
    std::vector<XmlCategory> parseAllCategories(const QString& filePath);

    // Parse XML from string
    XmlCategory parseString(const QString& xmlContent);

private:
    // Parse category element
    XmlCategory parseCategory(const QDomElement& categoryElement);

    // Parse data item element
    XmlDataItem parseDataItem(const QDomElement& dataItemElement);

    // Parse field element
    XmlField parseField(const QDomElement& fieldElement);

    // Parse data item type from XML
    DataItemType parseDataItemType(const QString& typeStr);

    // Helper: get text content of child element
    QString getChildText(const QDomElement& parent,
                         const QString& tagName,
                         const QString& defaultValue = QString()) const;

    // Helper: get attribute value
    QString getAttribute(const QDomElement& element,
                        const QString& attrName,
                        const QString& defaultValue = QString()) const;
};

} // namespace asterix

#endif // ASTERIX_XML_PARSER_HPP
