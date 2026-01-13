#ifndef ASTERIX_CATEGORY_DECODER_BASE_HPP
#define ASTERIX_CATEGORY_DECODER_BASE_HPP

#include "types.hpp"
#include "category.hpp"
#include "data_item.hpp"
#include <vector>

namespace asterix {

// Forward declaration
struct DecodedRecord;

/**
 * Base class for category decoders.
 *
 * This allows different categories to have custom decode logic.
 *
 * USAGE:
 * 1. Default behavior: Use CategoryDecoder for standard ASTERIX decoding
 * 2. Custom behavior: Inherit from this base class and override decode methods
 *
 * EXAMPLE - Custom decoder for Category 21:
 *
 *   class Category21Decoder : public CategoryDecoderBase {
 *   public:
 *       Category21Decoder(const Category& cat) : CategoryDecoderBase(cat) {}
 *
 *       DecodedRecord decodeRecord(const ByteVector& data, size_t offset) override {
 *           // Custom decode logic for CAT 21
 *           // Can use base class methods or completely override
 *           return CategoryDecoderBase::decodeRecord(data, offset);
 *       }
 *   };
 *
 * Then register in decoder factory or use directly.
 */
class CategoryDecoderBase {
public:
    explicit CategoryDecoderBase(const Category& category);
    virtual ~CategoryDecoderBase();

    // Virtual decode method - can be overridden by subclasses
    virtual DecodedRecord decodeRecord(const ByteVector& data, size_t offset);

    // Get category
    const Category& getCategory() const { return category_; }

protected:
    const Category& category_;

    // Helper methods available to subclasses
    struct FspecResult {
        std::vector<FRN> presentFRNs;
        size_t bytesConsumed;
        DecodeStatus status;
        FspecResult() : bytesConsumed(0), status(Success) {}
    };

    FspecResult parseFspec(const ByteVector& data, size_t offset);

    struct DecodeResult {
        DataItem item;
        size_t bytesConsumed;
        DecodeStatus status;
        DecodeResult() : item("", ""), bytesConsumed(0), status(Success) {}
    };

    DecodeResult decodeDataItem(const XmlDataItem& spec,
                                const ByteVector& data,
                                size_t offset);

    // Type-specific decoders
    DecodeResult decodeFixed(const XmlDataItem& spec,
                            const ByteVector& data,
                            size_t offset);

    DecodeResult decodeExtended(const XmlDataItem& spec,
                               const ByteVector& data,
                               size_t offset);

    DecodeResult decodeRepetitive(const XmlDataItem& spec,
                                 const ByteVector& data,
                                 size_t offset);

    // Utility functions
    uint64_t extractUInt(const ByteVector& data, size_t offset, size_t length);
    int64_t extractInt(const ByteVector& data, size_t offset, size_t length);
    std::string bytesToHex(const ByteVector& bytes);
};

} // namespace asterix

#endif // ASTERIX_CATEGORY_DECODER_BASE_HPP
