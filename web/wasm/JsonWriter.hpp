#pragma once
#include <string>
#include <vector>

namespace colo::web {

// Builds compact JSON text. Commas between members and elements are added
// automatically, so callers only open, write and close.
class JsonWriter {
public:
    JsonWriter& beginObject();
    JsonWriter& endObject();
    JsonWriter& beginArray();
    JsonWriter& endArray();
    JsonWriter& key(const char* name);

    JsonWriter& value(double v);
    JsonWriter& value(int v);
    JsonWriter& value(bool v);
    JsonWriter& null();
    JsonWriter& values(const std::vector<double>& v);
    JsonWriter& values(const std::vector<int>& v);

    const std::string& text() const { return text_; }
    void clear();

private:
    void separate();

    std::string text_;
    bool needComma_ = false;
};

}  // namespace colo::web
