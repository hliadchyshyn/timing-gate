#pragma once
#include <LittleFS.h>

#include "files.h"

class FlashFiles : public Files {
 public:
  bool read(const char* path, std::string& out) override {
    if (!LittleFS.exists(path)) return false;
    File file = LittleFS.open(path, "r");
    if (!file) return false;
    out.resize(file.size());
    return file.read(reinterpret_cast<uint8_t*>(&out[0]), out.size()) == out.size();
  }

  // Renaming over the old file is atomic, so losing power leaves one or the other.
  bool replace(const char* path, const std::string& content) override {
    const char* draft = "/draft";
    return put(draft, "w", content) && LittleFS.rename(draft, path);
  }

  bool append(const char* path, const std::string& content) override { return put(path, "a", content); }

 private:
  static bool put(const char* path, const char* how, const std::string& content) {
    File file = LittleFS.open(path, how);
    if (!file) return false;
    const size_t written = file.write(reinterpret_cast<const uint8_t*>(content.data()), content.size());
    file.close();
    return written == content.size();
  }
};
