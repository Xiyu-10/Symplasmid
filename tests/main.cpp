#include <gtest/gtest.h>
#include <string>

#include "symplasmid/ipc/json.hpp"
#include "symplasmid/windows/utils.hpp"

using namespace symplasmid;

// ============================================================================
// JSONDocument construction & serialization
// ============================================================================

TEST(JSONDocumentTest, ParsesSimpleObject) {
  JSONDocument doc(R"({"name":"Test","age":20})");
  EXPECT_EQ(doc["name"].as<std::string>(), "Test");
  EXPECT_EQ(doc["age"].as<int64_t>(), 20);
}

TEST(JSONDocumentTest, ParsesSimpleArray) {
  JSONDocument doc("[1,2,3]");
  EXPECT_TRUE(doc.root().isArray());
  EXPECT_EQ(doc.root().size(), 3u);
  EXPECT_EQ(doc[0].as<int64_t>(), 1);
  EXPECT_EQ(doc[2].as<int64_t>(), 3);
}

TEST(JSONDocumentTest, ParsesEmptyString) {
  JSONDocument doc("");
  EXPECT_NO_THROW((void)doc.toJson());
}

TEST(JSONDocumentTest, ParsesInvalidJson) {
  JSONDocument doc("{not valid json}");
  EXPECT_NO_THROW((void)doc.toJson());
  auto r = doc.toJson().empty();
  EXPECT_TRUE(r);
}

TEST(JSONDocumentTest, ParsesNested) {
  JSONDocument doc(R"({"a":{"b":{"c":42}}})");
  EXPECT_EQ(doc["a"]["b"]["c"].as<int64_t>(), 42);
}

TEST(JSONDocumentTest, ToJsonRoundTrip) {
  JSONDocument doc(R"({"k":"v","n":1,"arr":[true,false]})");
  std::string s = doc.toJson();

  JSONDocument doc2(s);
  EXPECT_EQ(doc2["k"].as<std::string>(), "v");
  EXPECT_EQ(doc2["n"].as<int64_t>(), 1);
  EXPECT_TRUE(doc2["arr"][0].as<bool>());
  EXPECT_FALSE(doc2["arr"][1].as<bool>());
}

TEST(JSONDocumentTest, RootValue) {
  JSONDocument doc(R"({"a":1})");
  Value root = doc.root();
  EXPECT_TRUE(root.isObject());
  EXPECT_EQ(root.size(), 1u);
}

// ============================================================================
// Value::as<T>
// ============================================================================

TEST(ValueAsTest, Primitives) {
  JSONDocument doc(R"({"b":true,"i":42,"d":3.14,"s":"hello"})");
  EXPECT_TRUE(doc["b"].as<bool>());
  EXPECT_EQ(doc["i"].as<int64_t>(), 42);
  EXPECT_DOUBLE_EQ(doc["d"].as<double>(), 3.14);
  EXPECT_EQ(doc["s"].as<std::string>(), "hello");
}

TEST(ValueAsTest, VectorOfInt) {
  JSONDocument doc("[10,20,30]");
  auto v = doc.root().as<std::vector<int64_t>>();
  ASSERT_EQ(v.size(), 3u);
  EXPECT_EQ(v[0], 10);
  EXPECT_EQ(v[1], 20);
  EXPECT_EQ(v[2], 30);
}

TEST(ValueAsTest, VectorOfString) {
  JSONDocument doc(R"(["a","b","c"])");
  auto v = doc.root().as<std::vector<std::string>>();
  ASSERT_EQ(v.size(), 3u);
  EXPECT_EQ(v[0], "a");
  EXPECT_EQ(v[1], "b");
  EXPECT_EQ(v[2], "c");
}

TEST(ValueAsTest, VectorOfDouble) {
  JSONDocument doc("[1.5,2.5]");
  auto v = doc.root().as<std::vector<double>>();
  ASSERT_EQ(v.size(), 2u);
  EXPECT_DOUBLE_EQ(v[0], 1.5);
  EXPECT_DOUBLE_EQ(v[1], 2.5);
}

TEST(ValueAsTest, VectorOfValue) {
  JSONDocument doc(R"([1,"two",true])");
  auto v = doc.root().as<std::vector<Value>>();
  ASSERT_EQ(v.size(), 3u);
  EXPECT_EQ(v[0].as<int64_t>(), 1);
  EXPECT_EQ(v[1].as<std::string>(), "two");
  EXPECT_TRUE(v[2].as<bool>());
}

TEST(ValueAsTest, AsOnMissingKeyReturnsDefault) {
  JSONDocument doc(R"({"present":1})");
  Value missing = doc["absent"];
  EXPECT_EQ(missing.as<int64_t>(), 0);
  EXPECT_EQ(missing.as<double>(), 0.0);
  EXPECT_EQ(missing.as<std::string>(), "");
  EXPECT_FALSE(missing.as<bool>());
}

// ============================================================================
// Value assignment writes through to document
// ============================================================================

TEST(ValueAssignTest, AssignStringToObject) {
  JSONDocument doc(R"({"name":"Test"})");
  doc["name"] = std::string("Updated");
  EXPECT_EQ(doc.toJson(), R"({"name":"Updated"})");
}

TEST(ValueAssignTest, AssignIntToObject) {
  JSONDocument doc(R"({"age":20})");
  doc["age"] = 21;
  EXPECT_EQ(doc["age"].as<int64_t>(), 21);
  EXPECT_EQ(doc.toJson(), R"({"age":21})");
}

TEST(ValueAssignTest, AssignBool) {
  JSONDocument doc(R"({"ok":false})");
  doc["ok"] = true;
  EXPECT_TRUE(doc["ok"].as<bool>());
}

TEST(ValueAssignTest, AssignDouble) {
  JSONDocument doc(R"({"pi":3.0})");
  doc["pi"] = 3.14;
  EXPECT_DOUBLE_EQ(doc["pi"].as<double>(), 3.14);
}

TEST(ValueAssignTest, AssignConstChar) {
  JSONDocument doc(R"({"s":"old"})");
  doc["s"] = "new";
  EXPECT_EQ(doc["s"].as<std::string>(), "new");
}

TEST(ValueAssignTest, AssignToArrayElement) {
  JSONDocument doc("[1,2,3]");
  doc[1] = 200;
  EXPECT_EQ(doc.toJson(), "[1,200,3]");
}

TEST(ValueAssignTest, AssignNested) {
  JSONDocument doc(R"({"a":{"b":1}})");
  doc["a"]["b"] = 2;
  EXPECT_EQ(doc["a"]["b"].as<int64_t>(), 2);
  EXPECT_EQ(doc.toJson(), R"({"a":{"b":2}})");
}

TEST(ValueAssignTest, AssignRoot) {
  JSONDocument doc(R"({"a":1})");
  doc.root() = std::string("replaced");
  EXPECT_EQ(doc.toJson(), R"("replaced")");
}

TEST(ValueAssignTest, AssignValueToDocBound) {
  JSONDocument doc(R"({"a":1,"b":2})");
  Value bVal = doc["b"];
  doc["a"] = bVal;
  EXPECT_EQ(doc["a"].as<int64_t>(), 2);
}

// ============================================================================
// Array vector & iterator
// ============================================================================

TEST(ArrayTest, ToVector) {
  JSONDocument doc("[1,2,3]");
  auto vec = doc.root().toVector();
  ASSERT_EQ(vec.size(), 3u);
  EXPECT_EQ(vec[0].as<int64_t>(), 1);
  EXPECT_EQ(vec[1].as<int64_t>(), 2);
  EXPECT_EQ(vec[2].as<int64_t>(), 3);
}

TEST(ArrayTest, ToVectorTyped) {
  JSONDocument doc("[1,2,3]");
  auto vec = doc.root().toVector<int64_t>();
  ASSERT_EQ(vec.size(), 3u);
  EXPECT_EQ(vec[0], 1);
  EXPECT_EQ(vec[2], 3);
}

TEST(ArrayTest, IteratorRead) {
  JSONDocument doc("[10,20,30]");
  int64_t sum = 0;
  for (auto v : doc.root()) {
    sum += v.as<int64_t>();
  }
  EXPECT_EQ(sum, 60);
}

TEST(ArrayTest, IteratorWrite) {
  JSONDocument doc("[1,2,3]");
  for (auto v : doc.root()) {
    v = v.as<int64_t>() * 2;
  }
  EXPECT_EQ(doc.toJson(), "[2,4,6]");
}

TEST(ArrayTest, IteratorWriteRangeInObject) {
  JSONDocument doc(R"({"hits":[2,2,1,3]})");
  for (auto v : doc["hits"]) {
    v = v.as<int64_t>() + 10;
  }
  auto hits = doc["hits"].as<std::vector<int64_t>>();
  ASSERT_EQ(hits.size(), 4u);
  EXPECT_EQ(hits[0], 12);
  EXPECT_EQ(hits[1], 12);
  EXPECT_EQ(hits[2], 11);
  EXPECT_EQ(hits[3], 13);
}

// ============================================================================
// Standalone Value construction
// ============================================================================

TEST(StandaloneValueTest, ConstructFromInt) {
  Value v(42);
  EXPECT_EQ(v.as<int64_t>(), 42);
  EXPECT_EQ(v.toString(), "42");
}

TEST(StandaloneValueTest, ConstructFromString) {
  Value v(std::string("hello"));
  EXPECT_EQ(v.as<std::string>(), "hello");
  EXPECT_EQ(v.toString(), R"("hello")");
}

TEST(StandaloneValueTest, ConstructFromConstChar) {
  Value v("hello");
  EXPECT_EQ(v.as<std::string>(), "hello");
}

TEST(StandaloneValueTest, ConstructFromBool) {
  Value v(true);
  EXPECT_TRUE(v.as<bool>());
}

TEST(StandaloneValueTest, ConstructFromDouble) {
  Value v(3.14);
  EXPECT_DOUBLE_EQ(v.as<double>(), 3.14);
}

TEST(StandaloneValueTest, ReassignNewType) {
  Value v(42);
  v = std::string("now a string");
  EXPECT_EQ(v.as<std::string>(), "now a string");
}

// ============================================================================
// Value copy semantics
// ============================================================================

TEST(ValueCopyTest, CopyStandaloneIsIndependent) {
  Value a(42);
  Value b = a;
  EXPECT_EQ(b.as<int64_t>(), 42);

  b = 99;
  EXPECT_EQ(a.as<int64_t>(), 42);
  EXPECT_EQ(b.as<int64_t>(), 99);
}

TEST(ValueCopyTest, CopyDocBoundDoesNotAffectDocument) {
  JSONDocument doc(R"({"a":1})");
  Value a = doc["a"];
  Value b = a;
  EXPECT_EQ(b.as<int64_t>(), 1);

  b = 99;
  EXPECT_EQ(doc["a"].as<int64_t>(), 1);
  EXPECT_EQ(b.as<int64_t>(), 99);
}

// ============================================================================
// Value type queries
// ============================================================================

TEST(ValueTypeTest, IsArrayIsObject) {
  JSONDocument doc(R"({"obj":{"k":1},"arr":[1,2],"num":3})");
  EXPECT_TRUE(doc["obj"].isObject());
  EXPECT_FALSE(doc["obj"].isArray());
  EXPECT_TRUE(doc["arr"].isArray());
  EXPECT_FALSE(doc["arr"].isObject());
  EXPECT_FALSE(doc["num"].isArray());
  EXPECT_FALSE(doc["num"].isObject());
}

TEST(ValueTypeTest, SizeOfArrayAndObject) {
  JSONDocument doc(R"({"arr":[1,2,3],"obj":{"a":1,"b":2}})");
  EXPECT_EQ(doc["arr"].size(), 3u);
  EXPECT_EQ(doc["obj"].size(), 2u);
  EXPECT_EQ(doc["arr"][0].size(), 0u);
}

// ============================================================================
// Nested structures
// ============================================================================

TEST(NestedTest, DeepNestedRead) {
  JSONDocument doc(R"({"a":{"b":{"c":[1,2,3]}}})");
  EXPECT_EQ(doc["a"]["b"]["c"][1].as<int64_t>(), 2);
}

TEST(NestedTest, DeepNestedWrite) {
  JSONDocument doc(R"({"a":{"b":{"c":[1,2,3]}}})");
  doc["a"]["b"]["c"][1] = 20;
  EXPECT_EQ(doc["a"]["b"]["c"][1].as<int64_t>(), 20);
  EXPECT_EQ(doc.toJson(), R"({"a":{"b":{"c":[1,20,3]}}})");
}

// ============================================================================
// Value::toString standalone
// ============================================================================

TEST(ValueToStringTest, StandaloneToString) {
  Value v(42);
  EXPECT_EQ(v.toString(), "42");

  Value s(std::string("hi"));
  EXPECT_EQ(s.toString(), R"("hi")");
}

#ifdef WIN32
// ============================================================================
// Wide string on Windows
// ============================================================================

TEST(Win32Test, WideString) {
  std::wstring wide =
      LR"({"message":"this is a wide string!还有中文和emoji😎👍","someData":[1,2,3,"test"]})";
  std::string str = string_utils::wstringToUtf8(wide);
  JSONDocument doc(str);
  EXPECT_EQ(
      doc.toJson(),
      R"({"message":"this is a wide string!还有中文和emoji😎👍","someData":[1,2,3,"test"]})");
}
#endif