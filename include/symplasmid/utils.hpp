#pragma once

#include "symplasmid/export.hpp"
#include <string>
#include <vector>

namespace symplasmid::string_utils {
SYMPLASMID_EXPORT std::vector<std::string> split(const std::string &str,
                                                 const std::string &delim);
} // namespace symplasmid::string_utils