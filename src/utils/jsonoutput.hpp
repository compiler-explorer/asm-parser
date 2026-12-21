#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>

namespace AsmParser
{

// Collects the output in a buffer and hands it to the stream in large chunks, every separate << on an ostream is
//  relatively expensive and the JSON is written in many tiny pieces
class JsonOutput
{
    private:
    static constexpr size_t flushThreshold = 64 * 1024;

    std::ostream &stream;
    std::string buffer;

    void maybeFlush();

    public:
    explicit JsonOutput(std::ostream &stream);
    ~JsonOutput();

    JsonOutput(const JsonOutput &) = delete;
    JsonOutput &operator=(const JsonOutput &) = delete;

    void flush();

    JsonOutput &operator<<(std::string_view text);
    JsonOutput &operator<<(char c);

    JsonOutput &operator<<(int value);
    JsonOutput &operator<<(int64_t value);

    // Appends the text as the contents of a JSON string
    void appendEscaped(std::string_view text);
};

} // namespace AsmParser
