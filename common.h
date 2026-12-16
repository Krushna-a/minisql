#pragma once
#include <variant>
#include <string>
#include <unordered_map>
#include <cstdint>
#include <stdexcept>

// Value type using C++17 variant
using Value = std::variant<std::monostate, int64_t, double, std::string>;

// Row is a map of column names to values
using Row = std::unordered_map<std::string, Value>;

// Rowid type (page_no << 16 | slot_no)
using Rowid = uint64_t;

// Rowid helpers
inline Rowid make_rowid(uint32_t page_no, uint32_t slot_no) {
    return (static_cast<Rowid>(page_no) << 16) | slot_no;
}

inline void split_rowid(Rowid rowid, uint32_t& page_no, uint32_t& slot_no) {
    page_no = rowid >> 16;
    slot_no = rowid & 0xFFFF;
}

// Utility to convert Value to string
std::string value_to_string(const Value& v);

// Check if value is NULL
inline bool is_null(const Value& v) {
    return std::holds_alternative<std::monostate>(v);
}

// Exception class
class SQLException : public std::runtime_error {
public:
    explicit SQLException(const std::string& msg) : std::runtime_error(msg) {}
};
