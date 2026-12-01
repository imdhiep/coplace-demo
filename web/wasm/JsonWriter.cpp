#include "JsonWriter.hpp"

#include <cmath>
#include <cstdio>

namespace colo::web {

namespace {
// Enough digits to show four decimals of any score and the exact place ids.
constexpr int kSignificantDigits = 10;
}  // namespace

void JsonWriter::separate() {
    if (needComma_) text_ += ',';
}

JsonWriter& JsonWriter::beginObject() {
    separate();
    text_ += '{';
    needComma_ = false;
    return *this;
}

JsonWriter& JsonWriter::endObject() {
    text_ += '}';
    needComma_ = true;
    return *this;
}

JsonWriter& JsonWriter::beginArray() {
    separate();
    text_ += '[';
    needComma_ = false;
    return *this;
}

JsonWriter& JsonWriter::endArray() {
    text_ += ']';
    needComma_ = true;
    return *this;
}

JsonWriter& JsonWriter::key(const char* name) {
    separate();
    text_ += '"';
    text_ += name;
    text_ += "\":";
    needComma_ = false;
    return *this;
}

JsonWriter& JsonWriter::value(double v) {
    if (!std::isfinite(v)) return null();
    separate();
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*g", kSignificantDigits, v);
    text_ += buf;
    needComma_ = true;
    return *this;
}

JsonWriter& JsonWriter::value(int v) {
    separate();
    text_ += std::to_string(v);
    needComma_ = true;
    return *this;
}

JsonWriter& JsonWriter::value(bool v) {
    separate();
    text_ += v ? "true" : "false";
    needComma_ = true;
    return *this;
}

JsonWriter& JsonWriter::null() {
    separate();
    text_ += "null";
    needComma_ = true;
    return *this;
}

JsonWriter& JsonWriter::values(const std::vector<double>& v) {
    beginArray();
    for (double x : v) value(x);
    return endArray();
}

JsonWriter& JsonWriter::values(const std::vector<int>& v) {
    beginArray();
    for (int x : v) value(x);
    return endArray();
}

void JsonWriter::clear() {
    text_.clear();
    needComma_ = false;
}

}  // namespace colo::web
