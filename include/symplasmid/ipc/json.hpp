#pragma once

#include "symplasmid/export.hpp"
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
#include <yyjson.h>

namespace symplasmid {

class JSONDocument;

/// @brief A mutable JSON value that tracks its position within a document.
/// @details Copy-assigning to a Value obtained from a JSONDocument updates the
///          underlying yyjson_mut_doc, so the change is reflected in toJson().
class SYMPLASMID_EXPORT Value {
public:
  /// @brief Constructs a null Value.
  Value() = default;

  /// @brief Constructs a standalone Value holding the given C++ value.
  /// @tparam T A type convertible to a JSON value (bool, integer, float,
  ///           std::string, const char*, or std::vector<Value>).
  template <typename T> explicit Value(T &&value);

  /// @brief Copy constructor. Deep-copies the value and, if standalone, the
  ///        owning document.
  Value(const Value &other);

  /// @brief Move constructor.
  Value(Value &&other) noexcept;

  /// @brief Copy assignment. Replaces the value inside its document when
  ///        this Value refers to a document location.
  Value &operator=(const Value &other);

  /// @brief Move assignment.
  Value &operator=(Value &&other) noexcept;

  /// @brief Assigns a C++ value, replacing the value inside its document
  ///        when this Value refers to a document location.
  template <typename T> Value &operator=(T &&value);

  /// @brief Returns the value converted to the requested C++ type.
  /// @tparam T One of bool, int64_t, double, std::string,
  ///           std::vector<Value>, or std::vector<U>.
  /// @return The converted value, or a default-constructed T on failure.
  template <typename T> T as() const;

  /// @brief Returns true if the value is an array.
  bool isArray() const;

  /// @brief Returns true if the value is an object.
  bool isObject() const;

  /// @brief Returns the number of elements in an array or object.
  size_t size() const;

  /// @brief Returns the element at the given index of an array.
  Value operator[](size_t index);

  /// @brief Returns the value associated with the given key of an object.
  Value operator[](const std::string &key);

  /// @brief Returns an iterator to the first array element.
  class iterator;
  iterator begin();
  iterator end();

  /// @brief Converts an array to a vector of Value objects.
  std::vector<Value> toVector() const;

  /// @brief Converts an array to a vector of the requested element type.
  template <typename T> std::vector<T> toVector() const;

  /// @brief Serializes this value to a JSON string.
  std::string toString() const;

  /// @brief Returns the underlying yyjson mutable value pointer.
  yyjson_mut_val *raw() const { return val; }

private:
  friend class JSONDocument;

  /// @brief Internal constructor used by JSONDocument and array iteration.
  Value(yyjson_mut_doc *docPtr, yyjson_mut_val *valPtr,
        yyjson_mut_val *containerPtr, std::string keyStr, size_t indexVal);

  yyjson_mut_doc *doc = nullptr;
  yyjson_mut_val *val = nullptr;
  yyjson_mut_val *container = nullptr; // parent object or array
  std::string key;                     // key when parent is an object
  size_t index = 0;                    // index when parent is an array
  bool ownsDoc = false;                // standalone Values own doc
};

/// @brief An iterator over a JSON array's elements.
class SYMPLASMID_EXPORT Value::iterator {
public:
  using iterator_category = std::input_iterator_tag;
  using value_type = Value;
  using difference_type = std::ptrdiff_t;
  using pointer = Value *;
  using reference = Value;

  iterator() = default;

  /// @brief Dereferences the iterator, returning a Value bound to the array.
  Value operator*() const;

  /// @brief Advances to the next element.
  iterator &operator++();

  /// @brief Returns true if the iterators point to different positions.
  bool operator!=(const iterator &other) const;

private:
  friend class Value;

  iterator(yyjson_mut_doc *docPtr, yyjson_mut_val *arrPtr, size_t idx,
           size_t sz);

  yyjson_mut_doc *doc = nullptr;
  yyjson_mut_val *arr = nullptr;
  size_t index = 0;
  size_t sizeVal = 0;
};

/// @brief Manages a mutable yyjson document parsed from a JSON string.
class SYMPLASMID_EXPORT JSONDocument {
public:
  /// @brief Parses the given JSON string into a mutable document.
  /// @param json JSON text. An empty string creates an empty document.
  explicit JSONDocument(const std::string &json = "");

  /// @brief Frees the underlying yyjson document.
  ~JSONDocument();

  JSONDocument(const JSONDocument &) = delete;
  JSONDocument &operator=(const JSONDocument &) = delete;

  /// @brief Move constructor.
  JSONDocument(JSONDocument &&other) noexcept;

  /// @brief Move assignment.
  JSONDocument &operator=(JSONDocument &&other) noexcept;

  /// @brief Returns the value at the given object key, bound to this document.
  Value operator[](const std::string &key);

  /// @brief Returns the value at the given array index, bound to this document.
  Value operator[](size_t index);

  /// @brief Returns the root value, bound to this document.
  Value root() const;

  /// @brief Serializes the document to a JSON string.
  std::string toJson() const;

  /// @brief Returns the underlying yyjson mutable document pointer.
  yyjson_mut_doc *raw() const { return doc; }

private:
  yyjson_mut_doc *doc = nullptr;
};

namespace detail {

/// @brief Creates a yyjson_mut_val from a C++ value inside the given document.
template <typename T>
SYMPLASMID_EXPORT yyjson_mut_val *makeValue(yyjson_mut_doc *doc, T &&value);

/// @brief Creates a yyjson_mut_val from a std::vector of elements.
template <typename T>
SYMPLASMID_EXPORT yyjson_mut_val *makeVector(yyjson_mut_doc *doc,
                                             const std::vector<T> &vec);

/// @brief Finds the yyjson_mut_val key inside an object by key string.
SYMPLASMID_EXPORT yyjson_mut_val *findKeyVal(yyjson_mut_val *obj,
                                             const std::string &key);

} // namespace detail

// ============================================================================
// Inline template definitions
// ============================================================================

namespace detail {

template <typename T>
yyjson_mut_val *makeValue(yyjson_mut_doc *doc, T &&value) {
  using U = std::decay_t<T>;
  if constexpr (std::is_same_v<U, bool>) {
    return yyjson_mut_bool(doc, value);
  } else if constexpr (std::is_integral_v<U> && std::is_signed_v<U>) {
    return yyjson_mut_sint(doc, static_cast<int64_t>(value));
  } else if constexpr (std::is_integral_v<U> && std::is_unsigned_v<U>) {
    return yyjson_mut_uint(doc, static_cast<uint64_t>(value));
  } else if constexpr (std::is_floating_point_v<U>) {
    return yyjson_mut_double(doc, static_cast<double>(value));
  } else if constexpr (std::is_same_v<U, std::string> ||
                       std::is_same_v<U, std::string_view>) {
    return yyjson_mut_strcpy(doc, std::string(value).c_str());
  } else if constexpr (std::is_same_v<U, const char *> ||
                       std::is_same_v<U, char *>) {
    return yyjson_mut_strcpy(doc, value);
  } else if constexpr (std::is_same_v<U, Value>) {
    return yyjson_mut_val_mut_copy(doc, value.raw());
  } else {
    static_assert(sizeof(U) == 0, "Unsupported value type");
  }
}

template <typename T>
yyjson_mut_val *makeVector(yyjson_mut_doc *doc, const std::vector<T> &vec) {
  yyjson_mut_val *arr = yyjson_mut_arr(doc);
  for (const auto &item : vec) {
    yyjson_mut_arr_append(arr, makeValue(doc, item));
  }
  return arr;
}

} // namespace detail

template <typename T> Value::Value(T &&value) {
  doc = yyjson_mut_doc_new(nullptr);
  ownsDoc = true;
  val = detail::makeValue(doc, std::forward<T>(value));
  yyjson_mut_doc_set_root(doc, val);
}

template <typename T> Value &Value::operator=(T &&value) {
  if (!doc) {
    doc = yyjson_mut_doc_new(nullptr);
    ownsDoc = true;
    val = detail::makeValue(doc, std::forward<T>(value));
    yyjson_mut_doc_set_root(doc, val);
    return *this;
  }

  yyjson_mut_val *newVal = detail::makeValue(doc, std::forward<T>(value));
  if (!newVal)
    return *this;

  if (container) {
    if (yyjson_mut_is_obj(container)) {
      yyjson_mut_val *kv = detail::findKeyVal(container, key);
      if (kv)
        yyjson_mut_obj_replace(container, kv, newVal);
    } else if (yyjson_mut_is_arr(container)) {
      yyjson_mut_arr_replace(container, index, newVal);
    }
  } else if (val == yyjson_mut_doc_get_root(doc)) {
    yyjson_mut_doc_set_root(doc, newVal);
  }
  val = newVal;
  return *this;
}

template <typename T> T Value::as() const {
  if (!val)
    return T{};

  if constexpr (std::is_same_v<T, bool>) {
    return yyjson_mut_get_bool(val);
  } else if constexpr (std::is_same_v<T, int64_t>) {
    return yyjson_mut_get_sint(val);
  } else if constexpr (std::is_same_v<T, double>) {
    return yyjson_mut_get_real(val);
  } else if constexpr (std::is_same_v<T, std::string>) {
    const char *s = yyjson_mut_get_str(val);
    return s ? std::string(s, yyjson_mut_get_len(val)) : std::string{};
  } else if constexpr (std::is_same_v<T, std::vector<Value>>) {
    return toVector();
  } else if constexpr (std::is_same_v<T, std::vector<int64_t>>) {
    return toVector<int64_t>();
  } else if constexpr (std::is_same_v<T, std::vector<double>>) {
    return toVector<double>();
  } else if constexpr (std::is_same_v<T, std::vector<std::string>>) {
    return toVector<std::string>();
  } else {
    static_assert(sizeof(T) == 0, "Unsupported as<T>() type");
  }
}

template <typename T> std::vector<T> Value::toVector() const {
  std::vector<T> result;
  if (!val || !yyjson_mut_is_arr(val))
    return result;

  size_t n = yyjson_mut_arr_size(val);
  result.reserve(n);
  for (size_t i = 0; i < n; ++i) {
    yyjson_mut_val *elem = yyjson_mut_arr_get(val, i);
    result.push_back(Value(const_cast<yyjson_mut_doc *>(doc), elem,
                           const_cast<yyjson_mut_val *>(val), std::string{}, i)
                         .template as<T>());
  }
  return result;
}

} // namespace symplasmid