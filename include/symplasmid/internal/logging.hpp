#pragma once

#include <iostream>
#include <string>

#include <initializer_list>

#ifdef SYMPLASMID_DEBUG_MODE
namespace symplasmid::internal {
template <typename... Args> void printDebugMsgLn(Args... args) {
  (void)std::initializer_list<int>{(std::cout << args << " ", 0)...};
  std::cout << std::endl;
}
}; // namespace symplasmid::internal
#define SYMPLASMID_DEBUG(...)                                                  \
  symplasmid::internal::printDebugMsgLn(                                       \
      std::string{"[symplasmid] ["} + __FILE__ + ":" +                         \
          std::to_string(__LINE__) + ":" + __func__ + "]",                     \
      __VA_ARGS__);
#endif