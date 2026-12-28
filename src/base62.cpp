#include "base62.hpp"
#include <algorithm>

namespace shortener {

namespace {
constexpr char kAlphabet[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
}

std::string encode_base62(uint64_t value) {
  if (value == 0) {
    return "0";
  }
  std::string out;
  while (value > 0) {
    out.push_back(kAlphabet[value % 62]);
    value /= 62;
  }
  std::reverse(out.begin(), out.end());
  return out;
}

}  // namespace shortener
