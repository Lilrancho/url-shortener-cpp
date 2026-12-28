#include "rate_limiter.hpp"
#include <algorithm>
#include <functional>

namespace shortener {

RateLimiter::RateLimiter(double capacity, double refill_per_sec)
    : capacity_(capacity), refill_per_sec_(refill_per_sec) {}

bool RateLimiter::allow(const std::string& client_ip) {
  size_t idx = std::hash<std::string>{}(client_ip) % kNumShards;
  auto& shard = shards_[idx];
  std::lock_guard<std::mutex> lock(shard.mu);

  auto now = std::chrono::steady_clock::now();
  auto [it, inserted] = shard.buckets.try_emplace(
      client_ip, Bucket{capacity_, now});
  if (inserted) {
    it->second.tokens -= 1.0;
    return true;
  }

  double elapsed =
      std::chrono::duration<double>(now - it->second.last_refill).count();
  it->second.tokens =
      std::min(capacity_, it->second.tokens + elapsed * refill_per_sec_);
  it->second.last_refill = now;

  if (it->second.tokens < 1.0) {
    return false;
  }
  it->second.tokens -= 1.0;
  return true;
}

}  // namespace shortener
