#pragma once
#include <string>

// The flash file system, or a stand-in for it on a PC. All return false on failure.
class Files {
 public:
  virtual ~Files() = default;
  virtual bool read(const char* path, std::string& out) = 0;
  virtual bool replace(const char* path, const std::string& content) = 0;  // all or nothing
  virtual bool append(const char* path, const std::string& content) = 0;
};
