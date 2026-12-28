#include "url_validator.hpp"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace shortener {

namespace {

std::string to_lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return s;
}

bool is_private_ipv4(const std::string& host) {
  int octets[4] = {0, 0, 0, 0};
  std::istringstream iss(host);
  std::string part;
  int idx = 0;
  while (std::getline(iss, part, '.')) {
    if (idx >= 4 || part.empty()) return false;
    for (unsigned char c : part) {
      if (!std::isdigit(c)) return false;
    }
    int val = std::stoi(part);
    if (val < 0 || val > 255) return false;
    octets[idx++] = val;
  }
  if (idx != 4) return false;

  // Block loopback (127.0.0.0/8), 10.0.0.0/8, 172.16.0.0/12, 192.168.0.0/16, link-local (169.254.0.0/16)
  if (octets[0] == 127 || octets[0] == 10 || octets[0] == 0) return true;
  if (octets[0] == 172 && octets[1] >= 16 && octets[1] <= 31) return true;
  if (octets[0] == 192 && octets[1] == 168) return true;
  if (octets[0] == 169 && octets[1] == 254) return true;
  return false;
}

}  // namespace

ValidationResult validate_url(const std::string& url) {
  if (url.empty() || url.size() > 2048) {
    return {false, "URL must be between 1 and 2048 characters"};
  }
  for (unsigned char c : url) {
    if (c <= 0x1F || c == 0x7F || std::isspace(c)) {
      return {false, "URL contains invalid whitespace or control characters"};
    }
  }

  auto scheme_pos = url.find("://");
  if (scheme_pos == std::string::npos) {
    return {false, "URL must include http:// or https://"};
  }

  std::string scheme = to_lower(url.substr(0, scheme_pos));
  if (scheme != "http" && scheme != "https") {
    return {false, "Only http and https schemes are allowed"};
  }

  size_t host_start = scheme_pos + 3;
  size_t host_end = url.find_first_of("/?#", host_start);
  std::string authority = url.substr(host_start, host_end - host_start);
  if (authority.empty()) {
    return {false, "URL host cannot be empty"};
  }

  // Strip optional port
  auto colon_pos = authority.rfind(':');
  std::string host = to_lower(colon_pos == std::string::npos
                                  ? authority
                                  : authority.substr(0, colon_pos));

  if (host == "localhost" || host.ends_with(".local") || is_private_ipv4(host)) {
    return {false, "Private or localhost URLs are blocked"};
  }

  return {true, ""};
}

}  // namespace shortener
