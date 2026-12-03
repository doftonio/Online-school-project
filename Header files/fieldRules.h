#ifndef FIELD_RULES_H
#define FIELD_RULES_H

#include <string_view>
#include <format>
#include "../Exceptions/exceptions.h"

// Text fields are stored in a '|'-delimited, line-based file format, so they must not
// contain the delimiter or line breaks. Checking this when an object is created keeps
// the in-memory state always savable and restorable without loss.
inline void requireStorableText(std::string_view value, std::string_view fieldName) {
    if (value.find_first_of("|\r\n") != std::string_view::npos) {
        throw InvalidInputDataException(std::format(
            R"(Field "{}" must not contain the '|' character or line breaks.)", fieldName));
    }
}

#endif
