#include "jsonoutput.hpp"
#include <charconv>
#include <iterator>
#include <ostream>

AsmParser::JsonOutput::JsonOutput(std::ostream &stream) : stream(stream)
{
    this->buffer.reserve(flushThreshold + 1024);
}

AsmParser::JsonOutput::~JsonOutput()
{
    this->flush();
}

void AsmParser::JsonOutput::flush()
{
    if (!this->buffer.empty())
    {
        this->stream.write(this->buffer.data(), static_cast<std::streamsize>(this->buffer.size()));
        this->buffer.clear();
    }
}

void AsmParser::JsonOutput::maybeFlush()
{
    if (this->buffer.size() >= flushThreshold)
        this->flush();
}

AsmParser::JsonOutput &AsmParser::JsonOutput::operator<<(const std::string_view text)
{
    this->buffer.append(text);
    this->maybeFlush();
    return *this;
}

AsmParser::JsonOutput &AsmParser::JsonOutput::operator<<(const char c)
{
    this->buffer.push_back(c);
    this->maybeFlush();
    return *this;
}

AsmParser::JsonOutput &AsmParser::JsonOutput::operator<<(const int value)
{
    return *this << static_cast<int64_t>(value);
}

AsmParser::JsonOutput &AsmParser::JsonOutput::operator<<(const int64_t value)
{
    char digits[24];
    const auto result = std::to_chars(std::begin(digits), std::end(digits), value);
    this->buffer.append(digits, result.ptr);
    this->maybeFlush();
    return *this;
}

void AsmParser::JsonOutput::appendEscaped(const std::string_view text)
{
    // copy everything that doesn't need escaping in one go
    auto runStart = text.begin();
    for (auto it = text.begin(); it != text.end(); ++it)
    {
        const auto c = static_cast<unsigned char>(*it);
        if (c >= 0x20 && c != '\\' && c != '"')
            continue;

        this->buffer.append(runStart, it);
        runStart = it + 1;

        if (c == '\t')
        {
            this->buffer += "\\t";
        }
        else if (c == '\\')
        {
            this->buffer += "\\\\";
        }
        else if (c == '"')
        {
            this->buffer += "\\\"";
        }
        else
        {
            // other control characters aren't allowed in a JSON string, e.g. a broken symbol table can put them in names
            constexpr char hexdigits[] = "0123456789abcdef";
            this->buffer += "\\u00";
            this->buffer += hexdigits[(c >> 4) & 0xF];
            this->buffer += hexdigits[c & 0xF];
        }
    }
    this->buffer.append(runStart, text.end());

    this->maybeFlush();
}
