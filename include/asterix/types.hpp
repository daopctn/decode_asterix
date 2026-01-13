#ifndef ASTERIX_TYPES_HPP
#define ASTERIX_TYPES_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace asterix {

// Type aliases for clarity
typedef uint8_t Byte;
typedef std::vector<Byte> ByteVector;
typedef uint8_t CategoryId;
typedef std::string DataItemId;  // e.g., "010", "040", "161"
typedef uint8_t FRN;  // Field Reference Number (1-based)

// Data item type classifications
enum DataItemType {
    Fixed,      // Fixed length
    Extended,   // Variable length with FX bits
    Repetitive, // Starts with REP count
    Compound    // Complex nested structure
};

// Decoding result status
enum DecodeStatus {
    Success,
    InsufficientData,
    InvalidFormat,
    UnknownCategory,
    UnknownDataItem,
    SpecificationError
};

} // namespace asterix

#endif // ASTERIX_TYPES_HPP
