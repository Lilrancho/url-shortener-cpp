#pragma once
#include <string>

namespace shortener {

struct ValidationResult {
  bool valid;
  std::string error;
};

// Validates scheme (http/https), length, and blocks localhost/private IPv4 ranges.
ValidationResult validate_url(const std::string& url);

}  // namespace shortener
