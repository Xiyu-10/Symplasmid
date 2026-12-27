#include "symplasmid/utils.hpp"

std::vector<std::string>
symplasmid::string_utils::split(const std::string &str,
                                const std::string &delim) {
  std::vector<std::string> tokens;
  size_t start = 0, end = 0;
  while ((end = str.find(delim, start)) != std::string::npos) {
    if (end != start)
      tokens.push_back(str.substr(start, end - start));
    start = end + delim.length();
  }
  if (start < str.length())
    tokens.push_back(str.substr(start));
  return tokens;
}