#pragma once
// Minimal host stand-in for Arduino's String, enough for FsHelpers' extension helpers.
#include <cstring>
#include <string>
class String : public std::string {
 public:
  String() = default;
  String(const char* s) : std::string(s ? s : "") {}
  String(const std::string& s) : std::string(s) {}
  unsigned length() const { return static_cast<unsigned>(size()); }
  char charAt(unsigned i) const { return (*this)[i]; }
};
