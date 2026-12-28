#pragma once
#include <array>
#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

namespace shortener {

// Sharded token-bucket rate limiter per client IP.
class RateLimiter {
 public:
  RateLimiter(double capacity, double refill_per_sec);
  bool allow(const std::string& client_ip);

 private:
  struct Bucket {
    double tokens;
    std::chrono::steady_clock::time_point last_refill;
  };
  struct Shard {
    std::mutex mu;
    std::unordered_map<std::string, Bucket> buckets;
  };

  static constexpr size_t kNumShards = 64;
  double capacity_;
  double refill_per_sec_;
  std::array<Shard, kNumShards> shards_;
};

}  // namespace shortener
