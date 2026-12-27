#pragma once
#include <Windows.h>
#include <string>

#ifdef _WIN32
namespace symplasmid::string_utils {
inline std::wstring utf8ToWString(const std::string &str) {
  if (str.empty())
    return {};
  int len =
      MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), nullptr, 0);
  std::wstring result((size_t)len, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), result.data(),
                      len);
  return result;
}

inline std::string wstringToUtf8(const std::wstring &str) {
  if (str.empty())
    return {};
  int len = WideCharToMultiByte(CP_UTF8, 0, str.data(), (int)str.size(),
                                nullptr, 0, nullptr, nullptr);
  std::string result((size_t)len, '\0');
  WideCharToMultiByte(CP_UTF8, 0, str.data(), (int)str.size(), result.data(),
                      len, nullptr, nullptr);
  return result;
}
}; // namespace symplasmid::string_utils
#endif