#pragma once

#include <charconv>
#include <concepts>
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../types/filter.hpp"
#include "../types/line.hpp"

namespace AsmParser
{

enum class jsonopt
{
    none,
    trailingcomma,
    prefixwithcomma
};

// Collects the output in a buffer and hands it to the stream in large chunks, every separate << on an ostream is
//  relatively expensive and the JSON is written in many tiny pieces
class JsonOutput
{
    private:
    static constexpr size_t flushThreshold = 64 * 1024;

    std::ostream &stream;
    std::string buffer;

    void maybeFlush()
    {
        if (this->buffer.size() >= flushThreshold)
            this->flush();
    }

    public:
    explicit JsonOutput(std::ostream &stream);
    ~JsonOutput();

    JsonOutput(const JsonOutput &) = delete;
    JsonOutput &operator=(const JsonOutput &) = delete;

    void flush();

    JsonOutput &operator<<(const std::string_view text)
    {
        this->buffer.append(text);
        this->maybeFlush();
        return *this;
    }

    JsonOutput &operator<<(const char c)
    {
        this->buffer.push_back(c);
        this->maybeFlush();
        return *this;
    }

    template <std::integral T>
    JsonOutput &operator<<(const T value)
    {
        char digits[24];
        const auto result = std::to_chars(std::begin(digits), std::end(digits), value);
        this->buffer.append(digits, result.ptr);
        this->maybeFlush();
        return *this;
    }

    // Appends the text as the contents of a JSON string
    void appendEscaped(std::string_view text);
};

class JsonWriter
{
    protected:
    const Filter filter;
    JsonOutput out;
    const std::vector<std::unique_ptr<asm_line_v>> &lines;
    const std::vector<asm_labelpair> labels;

    bool prettyPrint;
    bool reproducible;
    const size_t original_line_count;

    void writeValue(const std::string_view value, const jsonopt opts);
    void writeValue(const std::string &value, const jsonopt opts);
    void writeKeyName(const char *key);
    void writeKeyName(const std::string_view key);
    void writeKvNull(const char *key, const jsonopt opts);
    void writeKv(const std::string_view key, const std::string_view value, const jsonopt opts);
    void writeKv(const char *key, const int64_t value, const jsonopt opts);
    void writeKv(const std::string_view key, const int value, const jsonopt opts);
    void writeKv(const char *key, const std::string &value, const jsonopt opts);
    void writeKv(const char *key, const int value, const jsonopt opts);
    void writeSource(const asm_line_v *line);
    void writeLine(const asm_line_v *line);
    void writeLabelArray(const asm_line_v *line);
    void writeOpcodesArray(const asm_line_v *line);

    public:
    JsonWriter(std::ostream &out, const std::vector<std::unique_ptr<asm_line_v>> &lines, std::vector<asm_labelpair> labels, const Filter filter, const size_t original_line_count);

    virtual void setReproducible();
    virtual void write();
};

class DebugJsonWriter : public JsonWriter
{
    protected:
    const std::unordered_map<std::string_view, std::unordered_set<std::string_view>> used_labels;
    const std::unordered_map<std::string_view, std::unordered_set<std::string_view>> used_weak_labels;
    const std::unordered_map<std::string_view, std::string_view> aliased_labels;
    const std::unordered_map<std::string_view, std::unordered_set<std::string_view>> used_data_labels;

    void writeDebugLine(const asm_line_v *line);

    public:
    DebugJsonWriter(std::ostream &out,
                    const std::vector<std::unique_ptr<asm_line_v>> &lines,
                    const std::vector<asm_labelpair> &labels,
                    const Filter &filter,
                    std::unordered_map<std::string_view, std::unordered_set<std::string_view>> used_labels,
                    std::unordered_map<std::string_view, std::unordered_set<std::string_view>> used_weak_labels,
                    std::unordered_map<std::string_view, std::string_view> aliased_labels,
                    std::unordered_map<std::string_view, std::unordered_set<std::string_view>> used_data_labels,
                    const size_t original_line_count);

    void write() override;
};

} // namespace AsmParser
