#ifndef ASTERIX_SEMANTIC_DECODER_HPP
#define ASTERIX_SEMANTIC_DECODER_HPP

#include "decoder.hpp"
#include "semantic_types.hpp"

namespace asterix {

/**
 * Single function to decode ASTERIX binary data into semantic structs
 *
 * @param decoder - Initialized AsterixDecoder with loaded specifications
 * @param data - Binary input data containing ASTERIX messages
 * @param size - Size of input data in bytes
 * @param output - Pointer to output structure (will be filled with decoded data)
 * @return DecodeStatus - Success or error code
 */
DecodeStatus decodeAsterixToStruct(AsterixDecoder& decoder,
                                   const ByteVector& data,
                                   size_t size,
                                   AsterixOutput* output);

// Helper functions for converting raw records to semantic structs
Category1Record convertToCategory1(const DecodedRecord& record);
Category2Record convertToCategory2(const DecodedRecord& record);
Category3Record convertToCategory3(const DecodedRecord& record);
Category4Record convertToCategory4(const DecodedRecord& record);
Category5Record convertToCategory5(const DecodedRecord& record);
Category21Record convertToCategory21(const DecodedRecord& record);
GenericRecord convertToGeneric(const DecodedRecord& record);

// Helper to extract field value by name
bool getFieldValue(const DecodedRecord& record, const std::string& itemId,
                   const std::string& fieldName, uint64_t& value);

} // namespace asterix

#endif // ASTERIX_SEMANTIC_DECODER_HPP
