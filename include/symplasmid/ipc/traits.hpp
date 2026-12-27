#pragma once

#include "json.hpp"
#include <string>
#include <tuple>

namespace symplasmid {
// Forward declaration
template <typename F> struct function_traits;

// Plain functions
template <typename R, typename... Args> struct function_traits<R(Args...)> {
  using return_type = R;
  using args_tuple = std::tuple<Args...>;
  static constexpr std::size_t arity = sizeof...(Args);
};

// Function pointers
template <typename R, typename... Args>
struct function_traits<R (*)(Args...)> : function_traits<R(Args...)> {};

// Lambda
template <typename R, typename C, typename... Args>
struct function_traits<R (C::*)(Args...) const> {
  using return_type = R;
  using args_tuple = std::tuple<Args...>;
  static constexpr std::size_t arity = sizeof...(Args);
};

template <typename R, typename C, typename... Args>
struct function_traits<R (C::*)(Args...)> {
  using return_type = R;
  using args_tuple = std::tuple<Args...>;
  static constexpr std::size_t arity = sizeof...(Args);
};

template <typename F>
struct function_traits : function_traits<decltype(&F::operator())> {};

template <typename T> struct js_traits;

template <> struct js_traits<int> {
  static int fromValue(const Value &v) { return v.as<int64_t>(); }
  static Value toValue(int64_t i) { return Value(i); }
};

template <> struct js_traits<double> {
  static double fromValue(const Value &v) { return v.as<double>(); }
  static Value toValue(double d) { return Value(d); }
};

template <> struct js_traits<bool> {
  static bool fromValue(const Value &v) { return v.as<bool>(); }
  static Value toValue(bool b) { return Value(b); }
};

template <> struct js_traits<std::string> {
  static std::string fromValue(const Value &v) { return v.as<std::string>(); }
  static Value toValue(const std::string &s) { return Value(s); }
};

template <> struct js_traits<void> {
  static Value toValue() { return Value(); }
};

template <> struct js_traits<Value> {
  static Value fromValue(const Value &v) { return v; }
  static Value toValue(const Value &s) { return s; }
};
}; // namespace symplasmid