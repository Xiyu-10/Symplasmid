// yyjson_wrapper.cpp
#include "symplasmid/ipc/json.hpp"

#include <cstdlib>
#include <cstring>

namespace symplasmid {

namespace detail {

yyjson_mut_val *findKeyVal(yyjson_mut_val *obj, const std::string &key) {
  yyjson_mut_obj_iter iter = yyjson_mut_obj_iter_with(obj);
  yyjson_mut_val *k = nullptr;
  while ((k = yyjson_mut_obj_iter_next(&iter))) {
    const char *ks = yyjson_mut_get_str(k);
    size_t len = yyjson_mut_get_len(k);
    if (ks && len == key.size() && std::memcmp(ks, key.data(), len) == 0) {
      return k;
    }
  }
  return nullptr;
}

} // namespace detail

// ----------------------------------------------------------------------------
// Value
// ----------------------------------------------------------------------------

Value::Value(yyjson_mut_doc *docPtr, yyjson_mut_val *valPtr,
             yyjson_mut_val *containerPtr, std::string keyStr, size_t indexVal)
    : doc(docPtr), val(valPtr), container(containerPtr), key(std::move(keyStr)),
      index(indexVal) {}

Value::Value(const Value &other) : key(other.key), index(other.index) {
  if (other.ownsDoc && other.doc) {
    doc = yyjson_mut_doc_mut_copy(other.doc, nullptr);
    ownsDoc = true;
    val = yyjson_mut_doc_get_root(doc);
    container = nullptr;
  } else if (other.doc && other.val) {
    doc = other.doc;
    val = yyjson_mut_val_mut_copy(doc, other.val);
    container = nullptr;
  }
}

Value::Value(Value &&other) noexcept
    : doc(other.doc), val(other.val), container(other.container),
      key(std::move(other.key)), index(other.index), ownsDoc(other.ownsDoc) {
  other.doc = nullptr;
  other.val = nullptr;
  other.container = nullptr;
  other.ownsDoc = false;
}

Value &Value::operator=(const Value &other) {
  if (this == &other)
    return *this;

  if (ownsDoc && doc) {
    yyjson_mut_doc_free(doc);
    doc = nullptr;
    val = nullptr;
    ownsDoc = false;
  }

  if (!doc) {
    // Standalone Value: deep-copy the other's document
    if (other.doc) {
      doc = yyjson_mut_doc_mut_copy(other.doc, nullptr);
      ownsDoc = true;
      val = yyjson_mut_doc_get_root(doc);
    }
    return *this;
  }

  yyjson_mut_val *newVal = other.doc && other.val
                               ? yyjson_mut_val_mut_copy(doc, other.val)
                               : nullptr;
  if (newVal) {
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
  }
  return *this;
}

Value &Value::operator=(Value &&other) noexcept {
  if (this == &other)
    return *this;
  return operator=(static_cast<const Value &>(other));
}

bool Value::isArray() const { return val && yyjson_mut_is_arr(val); }

bool Value::isObject() const { return val && yyjson_mut_is_obj(val); }

size_t Value::size() const {
  if (!val)
    return 0;
  if (yyjson_mut_is_arr(val))
    return yyjson_mut_arr_size(val);
  if (yyjson_mut_is_obj(val))
    return yyjson_mut_obj_size(val);
  return 0;
}

Value Value::operator[](size_t idx) {
  if (!val || !yyjson_mut_is_arr(val))
    return Value(doc, nullptr, nullptr, {}, 0);
  yyjson_mut_val *elem = yyjson_mut_arr_get(val, idx);
  return Value(doc, elem, val, {}, idx);
}

Value Value::operator[](const std::string &keyStr) {
  if (!val || !yyjson_mut_is_obj(val))
    return Value(doc, nullptr, nullptr, {}, 0);
  yyjson_mut_val *elem =
      yyjson_mut_obj_getn(val, keyStr.c_str(), keyStr.size());
  return Value(doc, elem, val, keyStr, 0);
}

Value::iterator Value::begin() {
  if (!val || !yyjson_mut_is_arr(val))
    return iterator();
  return iterator(doc, val, 0, yyjson_mut_arr_size(val));
}

Value::iterator Value::end() {
  if (!val || !yyjson_mut_is_arr(val))
    return iterator();
  return iterator(doc, val, yyjson_mut_arr_size(val), yyjson_mut_arr_size(val));
}

std::vector<Value> Value::toVector() const {
  std::vector<Value> result;
  if (!val || !yyjson_mut_is_arr(val))
    return result;

  size_t n = yyjson_mut_arr_size(val);
  result.reserve(n);
  for (size_t i = 0; i < n; ++i) {
    yyjson_mut_val *elem = yyjson_mut_arr_get(val, i);
    result.push_back(Value(const_cast<yyjson_mut_doc *>(doc), elem,
                           const_cast<yyjson_mut_val *>(val), std::string{},
                           i));
  }
  return result;
}

std::string Value::toString() const {
  if (!val || !doc)
    return "";
  yyjson_mut_doc *tmp = yyjson_mut_doc_new(nullptr);
  yyjson_mut_val *copy = yyjson_mut_val_mut_copy(tmp, val);
  yyjson_mut_doc_set_root(tmp, copy);
  size_t len = 0;
  char *str = yyjson_mut_write(tmp, 0, &len);
  std::string result = str ? std::string(str, len) : "";
  free(str);
  yyjson_mut_doc_free(tmp);
  return result;
}

Value::iterator::iterator(yyjson_mut_doc *docPtr, yyjson_mut_val *arrPtr,
                          size_t idx, size_t sz)
    : doc(docPtr), arr(arrPtr), index(idx), sizeVal(sz) {}

Value Value::iterator::operator*() const {
  if (!arr || index >= sizeVal)
    return Value();
  yyjson_mut_val *elem = yyjson_mut_arr_get(arr, index);
  return Value(doc, elem, arr, std::string{}, index);
}

Value::iterator &Value::iterator::operator++() {
  ++index;
  return *this;
}

bool Value::iterator::operator!=(const iterator &other) const {
  return index != other.index;
}

JSONDocument::JSONDocument(const std::string &json) {
  if (json.empty()) {
    doc = yyjson_mut_doc_new(nullptr);
    return;
  }

  yyjson_doc *immutable = yyjson_read(json.c_str(), json.size(), 0);
  if (!immutable) {
    doc = yyjson_mut_doc_new(nullptr);
    return;
  }

  doc = yyjson_doc_mut_copy(immutable, nullptr);
  yyjson_doc_free(immutable);

  if (!doc) {
    doc = yyjson_mut_doc_new(nullptr);
  }
}

JSONDocument::~JSONDocument() {
  if (doc)
    yyjson_mut_doc_free(doc);
}

JSONDocument::JSONDocument(JSONDocument &&other) noexcept : doc(other.doc) {
  other.doc = nullptr;
}

JSONDocument &JSONDocument::operator=(JSONDocument &&other) noexcept {
  if (this != &other) {
    if (doc)
      yyjson_mut_doc_free(doc);
    doc = other.doc;
    other.doc = nullptr;
  }
  return *this;
}

Value JSONDocument::operator[](const std::string &keyStr) {
  yyjson_mut_val *rootVal = yyjson_mut_doc_get_root(doc);
  if (!rootVal || !yyjson_mut_is_obj(rootVal))
    return Value(doc, nullptr, nullptr, {}, 0);
  yyjson_mut_val *v =
      yyjson_mut_obj_getn(rootVal, keyStr.c_str(), keyStr.size());
  return Value(doc, v, rootVal, keyStr, 0);
}

Value JSONDocument::operator[](size_t idx) {
  yyjson_mut_val *rootVal = yyjson_mut_doc_get_root(doc);
  if (!rootVal || !yyjson_mut_is_arr(rootVal))
    return Value(doc, nullptr, nullptr, {}, 0);
  yyjson_mut_val *v = yyjson_mut_arr_get(rootVal, idx);
  return Value(doc, v, rootVal, std::string{}, idx);
}

Value JSONDocument::root() const {
  return Value(doc, yyjson_mut_doc_get_root(doc), nullptr, std::string{}, 0);
}

std::string JSONDocument::toJson() const {
  if (!doc)
    return "{}";
  size_t len = 0;
  char *str = yyjson_mut_write(doc, 0, &len);
  if (!str)
    return "";
  std::string result(str, len);
  free(str);
  return result;
}
} // namespace symplasmid