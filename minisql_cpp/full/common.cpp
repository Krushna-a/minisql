#include "common.h"
#include <sstream>

std::string value_to_string(const Value& v) {
    if (std::holds_alternative<std::monostate>(v)) {
        return "NULL";
    }
    if (std::holds_alternative<int64_t>(v)) {
        return std::to_string(std::get<int64_t>(v));
    }
    if (std::holds_alternative<double>(v)) {
        return std::to_string(std::get<double>(v));
    }
    return std::get<std::string>(v);
}
