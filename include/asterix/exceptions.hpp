#ifndef ASTERIX_EXCEPTIONS_HPP
#define ASTERIX_EXCEPTIONS_HPP

#include <exception>
#include <string>

namespace asterix {

class AsterixException : public std::exception {
public:
    explicit AsterixException(const std::string& message)
        : message_(message) {}

    virtual ~AsterixException() throw() {}

    virtual const char* what() const throw() {
        return message_.c_str();
    }

protected:
    std::string message_;
};

class XmlParseException : public AsterixException {
public:
    explicit XmlParseException(const std::string& message)
        : AsterixException("XML Parse Error: " + message) {}
};

class DecodeException : public AsterixException {
public:
    explicit DecodeException(const std::string& message)
        : AsterixException("Decode Error: " + message) {}
};

class SpecificationException : public AsterixException {
public:
    explicit SpecificationException(const std::string& message)
        : AsterixException("Specification Error: " + message) {}
};

class InsufficientDataException : public DecodeException {
public:
    InsufficientDataException()
        : DecodeException("Insufficient data to decode") {}
};

} // namespace asterix

#endif // ASTERIX_EXCEPTIONS_HPP
