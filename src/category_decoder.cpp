#include "asterix/category_decoder.hpp"
#include "asterix/exceptions.hpp"
#include <sstream>
#include <iomanip>

namespace asterix {

CategoryDecoder::CategoryDecoder(const Category& category)
    : category_(category) {
}

DecodedRecord CategoryDecoder::decodeRecord(const ByteVector& data, size_t offset) {
    DecodedRecord record;
    record.category = category_.getId();

    size_t currentOffset = offset;

    // Parse FSPEC to determine which data items are present
    FspecResult fspecResult = parseFspec(data, currentOffset);
    if (fspecResult.status != Success) {
        record.status = fspecResult.status;
        record.errorMessage = "FSPEC parsing failed";
        return record;
    }

    currentOffset += fspecResult.bytesConsumed;

    // Decode each present data item
    for (size_t i = 0; i < fspecResult.presentFRNs.size(); ++i) {
        FRN frn = fspecResult.presentFRNs[i];

        // Lookup data item specification
        const XmlDataItem* itemSpec = category_.getDataItemByFRN(frn);
        if (itemSpec == NULL) {
            record.status = UnknownDataItem;
            std::ostringstream oss;
            oss << "Unknown data item for FRN " << static_cast<int>(frn);
            record.errorMessage = oss.str();
            continue;  // Skip unknown items
        }

        // Decode the data item
        DecodeResult decodeResult = decodeDataItem(*itemSpec, data, currentOffset);
        if (decodeResult.status != Success) {
            record.status = decodeResult.status;
            std::ostringstream oss;
            oss << "Failed to decode item " << itemSpec->id;
            record.errorMessage = oss.str();
            break;
        }

        record.dataItems.push_back(decodeResult.item);
        currentOffset += decodeResult.bytesConsumed;
    }

    record.totalLength = currentOffset - offset;
    return record;
}

CategoryDecoder::FspecResult CategoryDecoder::parseFspec(const ByteVector& data, size_t offset) {
    FspecResult result;
    result.status = Success;
    result.bytesConsumed = 0;

    FRN currentFRN = 1;
    bool hasFX = true;

    while (hasFX) {
        // Check if we have enough data
        if (offset + result.bytesConsumed >= data.size()) {
            result.status = InsufficientData;
            return result;
        }

        Byte fspecByte = data[offset + result.bytesConsumed];
        result.bytesConsumed++;

        // Check bits 7-1 (7 presence bits per byte)
        // Bit numbering: bit 7 is MSB, bit 0 is LSB (FX bit)
        for (int bit = 7; bit >= 1; --bit) {
            if (fspecByte & (1 << bit)) {
                result.presentFRNs.push_back(currentFRN);
            }
            currentFRN++;
        }

        // Check FX bit (bit 0 = LSB)
        hasFX = (fspecByte & 0x01) != 0;
    }

    return result;
}

CategoryDecoder::DecodeResult CategoryDecoder::decodeDataItem(const XmlDataItem& itemSpec,
                                                               const ByteVector& data,
                                                               size_t offset) {
    switch (itemSpec.type) {
        case Fixed:
            return decodeFixed(itemSpec, data, offset);

        case Extended:
            return decodeExtended(itemSpec, data, offset);

        case Repetitive:
            return decodeRepetitive(itemSpec, data, offset);

        case Compound:
            // Compound items need special handling - for now, treat as raw bytes
            // This would require recursive parsing in a full implementation
            return decodeFixed(itemSpec, data, offset);

        default:
            break;
    }

    DecodeResult result;
    result.status = InvalidFormat;
    return result;
}

CategoryDecoder::DecodeResult CategoryDecoder::decodeFixed(const XmlDataItem& itemSpec,
                                                            const ByteVector& data,
                                                            size_t offset) {
    DecodeResult result;
    result.item = DataItem(itemSpec.id, itemSpec.name);

    size_t length = itemSpec.fixedLength;

    // Check if we have enough data
    if (offset + length > data.size()) {
        result.status = InsufficientData;
        return result;
    }

    // Extract raw bytes
    ByteVector rawBytes(data.begin() + offset, data.begin() + offset + length);
    result.item.setRawBytes(rawBytes);

    // Try to decode as integer (most common case)
    if (length <= 8) {
        uint64_t value = extractUInt(data, offset, length);
        result.item.setValueInt(static_cast<int64_t>(value));

        // Format as hex string for display
        std::ostringstream oss;
        oss << "0x" << std::hex << std::setw(length * 2) << std::setfill('0') << value;
        result.item.setValueString(oss.str());
    } else {
        // Too large, just show as hex bytes
        result.item.setValueString(bytesToHex(rawBytes));
    }

    result.bytesConsumed = length;
    result.status = Success;
    return result;
}

CategoryDecoder::DecodeResult CategoryDecoder::decodeExtended(const XmlDataItem& itemSpec,
                                                               const ByteVector& data,
                                                               size_t offset) {
    DecodeResult result;
    result.item = DataItem(itemSpec.id, itemSpec.name);

    size_t length = 0;
    bool hasFX = true;

    // Extended items have FX bit in LSB of each byte
    // Continue reading until FX bit is 0
    while (hasFX && offset + length < data.size()) {
        Byte byte = data[offset + length];
        length++;
        hasFX = (byte & 0x01) != 0;

        // Safety limit
        if (length > 100) {
            result.status = InvalidFormat;
            return result;
        }
    }

    if (offset + length > data.size()) {
        result.status = InsufficientData;
        return result;
    }

    // Extract raw bytes
    ByteVector rawBytes(data.begin() + offset, data.begin() + offset + length);
    result.item.setRawBytes(rawBytes);
    result.item.setValueString(bytesToHex(rawBytes));

    result.bytesConsumed = length;
    result.status = Success;
    return result;
}

CategoryDecoder::DecodeResult CategoryDecoder::decodeRepetitive(const XmlDataItem& itemSpec,
                                                                 const ByteVector& data,
                                                                 size_t offset) {
    DecodeResult result;
    result.item = DataItem(itemSpec.id, itemSpec.name);

    // First byte is REP count
    if (offset >= data.size()) {
        result.status = InsufficientData;
        return result;
    }

    Byte repCount = data[offset];
    size_t itemLength = itemSpec.repetitiveItemLength;
    size_t totalLength = 1 + repCount * itemLength;  // 1 for REP byte

    if (offset + totalLength > data.size()) {
        result.status = InsufficientData;
        return result;
    }

    // Extract raw bytes
    ByteVector rawBytes(data.begin() + offset, data.begin() + offset + totalLength);
    result.item.setRawBytes(rawBytes);

    std::ostringstream oss;
    oss << "REP=" << static_cast<int>(repCount) << " items";
    result.item.setValueString(oss.str());

    result.bytesConsumed = totalLength;
    result.status = Success;
    return result;
}

uint64_t CategoryDecoder::extractUInt(const ByteVector& data,
                                      size_t offset,
                                      size_t length) {
    uint64_t value = 0;

    for (size_t i = 0; i < length && i < 8; ++i) {
        value = (value << 8) | data[offset + i];
    }

    return value;
}

int64_t CategoryDecoder::extractInt(const ByteVector& data,
                                    size_t offset,
                                    size_t length) {
    // For signed integers, check MSB for sign extension
    uint64_t uvalue = extractUInt(data, offset, length);

    // Sign extend if MSB is set
    if (length < 8 && (data[offset] & 0x80)) {
        uint64_t signExtend = ~0ULL << (length * 8);
        uvalue |= signExtend;
    }

    return static_cast<int64_t>(uvalue);
}

std::string CategoryDecoder::bytesToHex(const ByteVector& bytes) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');

    for (size_t i = 0; i < bytes.size(); ++i) {
        if (i > 0) oss << " ";
        oss << std::setw(2) << static_cast<int>(bytes[i]);
    }

    return oss.str();
}

} // namespace asterix
