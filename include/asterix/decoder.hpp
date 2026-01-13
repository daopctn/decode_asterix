#ifndef ASTERIX_DECODER_HPP
#define ASTERIX_DECODER_HPP

#include "types.hpp"
#include "category_manager.hpp"
#include "category_decoder.hpp"
#include <QString>
#include <map>

namespace asterix {

// Represents a complete decoded ASTERIX message/datagram
struct DecodedMessage {
    std::vector<DecodedRecord> records;
    DecodeStatus status;
    std::string errorMessage;

    DecodedMessage() : status(Success) {}
};

class AsterixDecoder {
public:
    AsterixDecoder();
    ~AsterixDecoder();

    // Get category manager
    CategoryManager& getCategoryManager() { return categoryManager_; }
    const CategoryManager& getCategoryManager() const { return categoryManager_; }

    // Load category specification from XML file (loads first category only)
    bool loadSpecification(const QString& xmlFilePath);

    // Load ALL categories from XML file
    bool loadAllSpecifications(const QString& xmlFilePath);

    // Decode ASTERIX message(s) from byte vector
    // This extracts real data from input and passes to real decode function
    DecodedMessage decode(const ByteVector& data, size_t size);

    // Decode single record (if you know it's one record)
    DecodedRecord decodeSingleRecord(const ByteVector& data, size_t size);

    // Check if category is loaded
    bool hasCategory(CategoryId catId) const;

private:
    // Category manager stores all categories
    CategoryManager categoryManager_;

    // Map: CategoryId -> CategoryDecoder
    std::map<CategoryId, CategoryDecoder*> categoryDecoders_;

    // Real decode function - decodes actual ASTERIX data
    DecodedMessage realDecode(const ByteVector& data, size_t offset, size_t size);

    // Parse ASTERIX message header (category + length)
    struct MessageHeader {
        CategoryId category;
        size_t length;  // Total record length including header
        DecodeStatus status;

        MessageHeader() : category(0), length(0), status(Success) {}
    };

    MessageHeader parseHeader(const ByteVector& data, size_t offset);

    // Get or create decoder for category
    CategoryDecoder* getDecoderForCategory(CategoryId catId);
};

} // namespace asterix

#endif // ASTERIX_DECODER_HPP
