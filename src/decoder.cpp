#include "asterix/decoder.hpp"
#include "asterix/exceptions.hpp"

namespace asterix {

AsterixDecoder::AsterixDecoder() {
}

AsterixDecoder::~AsterixDecoder() {
    // Clean up decoder pointers
    for (std::map<CategoryId, CategoryDecoder*>::iterator it = categoryDecoders_.begin();
         it != categoryDecoders_.end(); ++it) {
        delete it->second;
    }
    categoryDecoders_.clear();
}

bool AsterixDecoder::loadSpecification(const QString& xmlFilePath) {
    return categoryManager_.loadCategoryFromXml(xmlFilePath);
}

bool AsterixDecoder::loadAllSpecifications(const QString& xmlFilePath) {
    return categoryManager_.loadAllCategoriesFromXml(xmlFilePath);
}

bool AsterixDecoder::hasCategory(CategoryId catId) const {
    return categoryManager_.hasCategory(catId);
}

DecodedMessage AsterixDecoder::decode(const ByteVector& data, size_t size) {
    // Extract real data from input
    // In this simple implementation, the input IS the real data
    // But you can add preprocessing here if needed (e.g., removing headers, etc.)

    // Pass to real decode function
    return realDecode(data, 0, size);
}

DecodedMessage AsterixDecoder::realDecode(const ByteVector& data, size_t offset, size_t size) {
    DecodedMessage message;

    // Decode multiple category blocks
    while (offset < size) {
        // Parse category block header
        MessageHeader header = parseHeader(data, offset);
        if (header.status != Success) {
            message.status = header.status;
            message.errorMessage = "Failed to parse message header";
            break;
        }

        // Get decoder for this category
        CategoryDecoder* decoder = getDecoderForCategory(header.category);
        if (decoder == NULL) {
            message.status = UnknownCategory;
            message.errorMessage = "No decoder loaded for category";
            break;
        }

        // Calculate end of this category block
        size_t blockEnd = offset + header.length;
        size_t recordOffset = offset + 3;  // Skip CAT(1) + LEN(2)

        // Decode ALL records within this category block
        while (recordOffset < blockEnd) {
            DecodedRecord record = decoder->decodeRecord(data, recordOffset);

            if (record.status != Success) {
                message.status = record.status;
                message.errorMessage = record.errorMessage;
                break;
            }

            record.category = header.category;
            message.records.push_back(record);

            // Move to next record within this block
            recordOffset += record.totalLength;
        }

        // Move to next category block
        offset = blockEnd;
    }

    if (message.records.empty() && message.status == Success) {
        message.status = InvalidFormat;
        message.errorMessage = "No records decoded";
    }

    return message;
}

DecodedRecord AsterixDecoder::decodeSingleRecord(const ByteVector& data, size_t size) {
    DecodedMessage message = decode(data, size);

    if (message.records.empty()) {
        DecodedRecord record;
        record.status = message.status;
        record.errorMessage = message.errorMessage;
        return record;
    }

    return message.records[0];
}

AsterixDecoder::MessageHeader AsterixDecoder::parseHeader(const ByteVector& data, size_t offset) {
    MessageHeader header;

    // Need at least 3 bytes: CAT(1) + LEN(2)
    if (offset + 3 > data.size()) {
        header.status = InsufficientData;
        return header;
    }

    // Parse category (1 byte)
    header.category = data[offset];

    // Parse length (2 bytes, big-endian)
    header.length = (static_cast<size_t>(data[offset + 1]) << 8) |
                     static_cast<size_t>(data[offset + 2]);

    // Validate length
    if (header.length < 3) {
        header.status = InvalidFormat;
        return header;
    }

    if (offset + header.length > data.size()) {
        header.status = InsufficientData;
        return header;
    }

    header.status = Success;
    return header;
}

CategoryDecoder* AsterixDecoder::getDecoderForCategory(CategoryId catId) {
    // Check if decoder already exists
    std::map<CategoryId, CategoryDecoder*>::iterator it = categoryDecoders_.find(catId);
    if (it != categoryDecoders_.end()) {
        return it->second;
    }

    // Get category from manager
    const Category* category = categoryManager_.getCategory(catId);
    if (category == NULL) {
        return NULL;
    }

    // Create new decoder
    CategoryDecoder* decoder = new CategoryDecoder(*category);
    categoryDecoders_[catId] = decoder;

    return decoder;
}

} // namespace asterix
