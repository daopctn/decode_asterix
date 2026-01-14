#include "asterix/semantic_decoder.hpp"
#include "asterix/data_item.hpp"
#include <cmath>

namespace asterix {

// Helper to extract field value by name from decoded record
bool getFieldValue(const DecodedRecord& record, const std::string& itemId,
                   const std::string& fieldName, uint64_t& value) {
    for (size_t i = 0; i < record.dataItems.size(); ++i) {
        const DataItem& item = record.dataItems[i];
        if (item.getId() == itemId) {
            const FieldValue* field = item.getField(fieldName);
            if (field != NULL) {
                value = field->rawValue;
                return true;
            }
        }
    }
    return false;
}

// Convert two's complement to signed integer
int64_t twosComplementToSigned(uint64_t value, int bits) {
    uint64_t signBit = 1ULL << (bits - 1);
    if (value & signBit) {
        // Negative number - extend sign
        uint64_t mask = ~((1ULL << bits) - 1);
        return static_cast<int64_t>(value | mask);
    }
    return static_cast<int64_t>(value);
}

Category1Record convertToCategory1(const DecodedRecord& record) {
    Category1Record result;

    uint64_t sac = 0, sic = 0, typ = 0;
    getFieldValue(record, "010", "SAC", sac);
    getFieldValue(record, "010", "SIC", sic);
    getFieldValue(record, "020", "TYP", typ);

    result.dataSource.sac = static_cast<uint8_t>(sac);
    result.dataSource.sic = static_cast<uint8_t>(sic);
    result.messageType = static_cast<uint8_t>(typ);

    return result;
}

Category2Record convertToCategory2(const DecodedRecord& record) {
    Category2Record result;

    uint64_t sac = 0, sic = 0, tod = 0, x = 0, y = 0;
    getFieldValue(record, "010", "SAC", sac);
    getFieldValue(record, "010", "SIC", sic);
    getFieldValue(record, "030", "TOD", tod);
    getFieldValue(record, "040", "X", x);
    getFieldValue(record, "040", "Y", y);

    result.dataSource.sac = static_cast<uint8_t>(sac);
    result.dataSource.sic = static_cast<uint8_t>(sic);

    // TOD: LSB = 1/128 seconds
    result.timeOfDay = static_cast<double>(tod) / 128.0;

    // Position (assuming 16-bit signed, no scale specified - use raw values)
    result.position.x = static_cast<double>(twosComplementToSigned(x, 16));
    result.position.y = static_cast<double>(twosComplementToSigned(y, 16));

    return result;
}

Category3Record convertToCategory3(const DecodedRecord& record) {
    Category3Record result;

    uint64_t sac = 0, sic = 0, sts = 0, flags = 0;
    getFieldValue(record, "010", "SAC", sac);
    getFieldValue(record, "010", "SIC", sic);
    getFieldValue(record, "020", "STS", sts);
    getFieldValue(record, "020", "FLAGS", flags);

    result.dataSource.sac = static_cast<uint8_t>(sac);
    result.dataSource.sic = static_cast<uint8_t>(sic);
    result.targetStatus = static_cast<uint8_t>(sts);
    result.statusFlags = static_cast<uint8_t>(flags);

    return result;
}

Category4Record convertToCategory4(const DecodedRecord& record) {
    Category4Record result;

    uint64_t sac = 0, sic = 0;
    getFieldValue(record, "010", "SAC", sac);
    getFieldValue(record, "010", "SIC", sic);

    result.dataSource.sac = static_cast<uint8_t>(sac);
    result.dataSource.sic = static_cast<uint8_t>(sic);

    // Find repetitive track data (I030)
    for (size_t i = 0; i < record.dataItems.size(); ++i) {
        const DataItem& item = record.dataItems[i];
        if (item.getId() == "030") {
            // Repetitive item - each repetition is a track
            const std::vector<FieldValue>& fields = item.getFields();
            for (size_t j = 0; j < fields.size(); j += 2) {
                TrackData track;
                if (j < fields.size() && fields[j].name == "TRACK_ID") {
                    track.trackId = static_cast<uint16_t>(fields[j].rawValue);
                }
                if (j + 1 < fields.size() && fields[j + 1].name == "TRACK_STATUS") {
                    track.trackStatus = static_cast<uint16_t>(fields[j + 1].rawValue);
                }
                result.tracks.push_back(track);
            }
        }
    }

    return result;
}

Category5Record convertToCategory5(const DecodedRecord& record) {
    Category5Record result;

    uint64_t sac = 0, sic = 0, bit7 = 0, field1 = 0, field2 = 0, field3 = 0;
    uint64_t lat = 0, lon = 0;

    getFieldValue(record, "010", "SAC", sac);
    getFieldValue(record, "010", "SIC", sic);
    getFieldValue(record, "020", "BIT7", bit7);
    getFieldValue(record, "020", "FIELD1", field1);
    getFieldValue(record, "020", "FIELD2", field2);
    getFieldValue(record, "020", "FIELD3", field3);
    getFieldValue(record, "030", "LAT", lat);
    getFieldValue(record, "030", "LON", lon);

    result.dataSource.sac = static_cast<uint8_t>(sac);
    result.dataSource.sic = static_cast<uint8_t>(sic);
    result.bit7 = static_cast<uint8_t>(bit7);
    result.field1 = static_cast<uint8_t>(field1);
    result.field2 = static_cast<uint8_t>(field2);
    result.field3 = static_cast<uint8_t>(field3);

    // Position: LSB = 180/2^23 degrees (24-bit signed)
    double lsbDegrees = 180.0 / 8388608.0;  // 180 / 2^23
    result.position.latitude = static_cast<double>(twosComplementToSigned(lat, 24)) * lsbDegrees;
    result.position.longitude = static_cast<double>(twosComplementToSigned(lon, 24)) * lsbDegrees;

    return result;
}

Category21Record convertToCategory21(const DecodedRecord& record) {
    Category21Record result;

    uint64_t sac = 0, sic = 0;
    uint64_t lat = 0, lon = 0, alt = 0;
    uint64_t vx = 0, vy = 0;
    uint64_t tod = 0, addr = 0, emcat = 0;

    getFieldValue(record, "010", "SAC", sac);
    getFieldValue(record, "010", "SIC", sic);
    getFieldValue(record, "130", "LAT", lat);
    getFieldValue(record, "130", "LON", lon);
    getFieldValue(record, "140", "ALT", alt);
    getFieldValue(record, "160", "VX", vx);
    getFieldValue(record, "160", "VY", vy);
    getFieldValue(record, "073", "TOD", tod);
    getFieldValue(record, "080", "ADDR", addr);
    getFieldValue(record, "020", "EMCAT", emcat);

    result.dataSource.sac = static_cast<uint8_t>(sac);
    result.dataSource.sic = static_cast<uint8_t>(sic);

    // Position (typically WGS-84, LSB varies by spec)
    // Common: LSB = 180/2^23 degrees for 24-bit values
    double lsbDegrees = 180.0 / 8388608.0;
    result.position.latitude = static_cast<double>(twosComplementToSigned(lat, 24)) * lsbDegrees;
    result.position.longitude = static_cast<double>(twosComplementToSigned(lon, 24)) * lsbDegrees;

    // Altitude (typically in feet, may need conversion)
    result.altitude = static_cast<double>(twosComplementToSigned(alt, 16));

    // Velocity (typically m/s)
    result.velocity.vx = static_cast<double>(twosComplementToSigned(vx, 16));
    result.velocity.vy = static_cast<double>(twosComplementToSigned(vy, 16));

    // Time of day (typically 1/128 second LSB)
    result.timeOfDay = static_cast<double>(tod) / 128.0;

    // Target address (24-bit ICAO)
    result.targetAddress = static_cast<uint32_t>(addr);

    // Emitter category
    result.emitterCategory = static_cast<uint8_t>(emcat);

    // Callsign extraction (if present)
    for (size_t i = 0; i < record.dataItems.size(); ++i) {
        const DataItem& item = record.dataItems[i];
        if (item.getId() == "170") {  // Callsign data item
            const FieldValue* cs = item.getField("CS");
            if (cs != NULL) {
                result.callsign = cs->formattedValue;
            }
        }
    }

    return result;
}

GenericRecord convertToGeneric(const DecodedRecord& record) {
    GenericRecord result;

    uint64_t sac = 0, sic = 0;
    getFieldValue(record, "010", "SAC", sac);
    getFieldValue(record, "010", "SIC", sic);

    result.dataSource.sac = static_cast<uint8_t>(sac);
    result.dataSource.sic = static_cast<uint8_t>(sic);

    // Store raw data (simplified - just copy all field values)
    for (size_t i = 0; i < record.dataItems.size(); ++i) {
        const DataItem& item = record.dataItems[i];
        const std::vector<FieldValue>& fields = item.getFields();
        for (size_t j = 0; j < fields.size(); ++j) {
            // Store first byte of each field value
            result.rawData.push_back(static_cast<uint8_t>(fields[j].rawValue & 0xFF));
        }
    }

    return result;
}

DecodeStatus decodeAsterixToStruct(AsterixDecoder& decoder,
                                   const ByteVector& data,
                                   size_t size,
                                   AsterixOutput* output) {
    if (output == NULL) {
        return InvalidFormat;
    }

    // Clear output structure
    output->cat1.clear();
    output->cat2.clear();
    output->cat3.clear();
    output->cat4.clear();
    output->cat5.clear();
    output->cat6.clear();
    output->cat7.clear();
    output->cat8.clear();
    output->cat9.clear();
    output->cat10.clear();
    output->cat11.clear();
    output->cat12.clear();
    output->cat13.clear();
    output->cat14.clear();
    output->cat15.clear();
    output->cat16.clear();
    output->cat17.clear();
    output->cat18.clear();
    output->cat19.clear();
    output->cat20.clear();
    output->cat21.clear();
    output->success = true;
    output->errorMessage.clear();

    // Decode using existing decoder
    DecodedMessage message = decoder.decode(data, size);

    if (message.status != Success) {
        output->success = false;
        output->errorMessage = message.errorMessage;
        return message.status;
    }

    // Convert each record to semantic struct based on category
    for (size_t i = 0; i < message.records.size(); ++i) {
        const DecodedRecord& record = message.records[i];

        switch (record.category) {
            case 1:
                output->cat1.push_back(convertToCategory1(record));
                break;
            case 2:
                output->cat2.push_back(convertToCategory2(record));
                break;
            case 3:
                output->cat3.push_back(convertToCategory3(record));
                break;
            case 4:
                output->cat4.push_back(convertToCategory4(record));
                break;
            case 5:
                output->cat5.push_back(convertToCategory5(record));
                break;
            case 6:
                output->cat6.push_back(convertToGeneric(record));
                break;
            case 7:
                output->cat7.push_back(convertToGeneric(record));
                break;
            case 8:
                output->cat8.push_back(convertToGeneric(record));
                break;
            case 9:
                output->cat9.push_back(convertToGeneric(record));
                break;
            case 10:
                output->cat10.push_back(convertToGeneric(record));
                break;
            case 11:
                output->cat11.push_back(convertToGeneric(record));
                break;
            case 12:
                output->cat12.push_back(convertToGeneric(record));
                break;
            case 13:
                output->cat13.push_back(convertToGeneric(record));
                break;
            case 14:
                output->cat14.push_back(convertToGeneric(record));
                break;
            case 15:
                output->cat15.push_back(convertToGeneric(record));
                break;
            case 16:
                output->cat16.push_back(convertToGeneric(record));
                break;
            case 17:
                output->cat17.push_back(convertToGeneric(record));
                break;
            case 18:
                output->cat18.push_back(convertToGeneric(record));
                break;
            case 19:
                output->cat19.push_back(convertToGeneric(record));
                break;
            case 20:
                output->cat20.push_back(convertToGeneric(record));
                break;
            case 21:
                output->cat21.push_back(convertToCategory21(record));
                break;
            default:
                // Unknown category - skip
                break;
        }
    }

    return Success;
}

} // namespace asterix
