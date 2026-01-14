#ifndef ASTERIX_CATEGORY_DECODER_HPP
#define ASTERIX_CATEGORY_DECODER_HPP

#include "types.hpp"
#include "category.hpp"
#include "data_item.hpp"
#include <vector>
#include <string>

namespace asterix {

// Decoded ASTERIX record (single message)
struct DecodedRecord {
    CategoryId category;
    size_t totalLength;           // Including category and length bytes
    std::vector<DataItem> dataItems;
    DecodeStatus status;
    std::string errorMessage;

    DecodedRecord() : category(0), totalLength(0), status(Success) {}
};

class CategoryDecoder {
public:
    explicit CategoryDecoder(const Category& category);

    // Decode a single ASTERIX record
    // Input: data starting AFTER category byte
    // offset: position within data to start decoding
    DecodedRecord decodeRecord(const ByteVector& data, size_t offset = 0);

private:
    const Category& category_;

    // FSPEC parsing (inline, không cần separate class)
    struct FspecResult {
        std::vector<FRN> presentFRNs;  // List of present FRNs
        size_t bytesConsumed;
        DecodeStatus status;

        FspecResult() : bytesConsumed(0), status(Success) {}
    };
    FspecResult parseFspec(const ByteVector& data, size_t offset);

    // Data item decoding
    struct DecodeResult {
        DataItem item;
        size_t bytesConsumed;
        DecodeStatus status;

        DecodeResult() : item("", ""), bytesConsumed(0), status(Success) {}
    };

    DecodeResult decodeDataItem(const XmlDataItem& itemSpec,
                                const ByteVector& data,
                                size_t offset);

    // Type-specific decoders
    DecodeResult decodeFixed(const XmlDataItem& itemSpec,
                            const ByteVector& data,
                            size_t offset);

    DecodeResult decodeExtended(const XmlDataItem& itemSpec,
                               const ByteVector& data,
                               size_t offset);

    DecodeResult decodeRepetitive(const XmlDataItem& itemSpec,
                                 const ByteVector& data,
                                 size_t offset);

    // Helper: extract unsigned integer from bytes (big-endian)
    uint64_t extractUInt(const ByteVector& data,
                         size_t offset,
                         size_t length);

    // Helper: extract signed integer from bytes (big-endian)
    int64_t extractInt(const ByteVector& data,
                       size_t offset,
                       size_t length);

    // Helper: format bytes as hex string
    std::string bytesToHex(const ByteVector& bytes);

    // Helper: extract field value based on bit positions
    FieldValue extractField(const ByteVector& data,
                           size_t offset,
                           const XmlField& fieldSpec);
};

} // namespace asterix

#endif // ASTERIX_CATEGORY_DECODER_HPP
