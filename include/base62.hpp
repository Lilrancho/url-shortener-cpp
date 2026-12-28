#pragma once
#include <cstdint>
#include <string>

namespace shortener {

std::string encode_base62(uint64_t value);

}  // namespace shortener
