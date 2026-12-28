#pragma once
#include <array>
#include <atomic>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>

namespace shortener {

// 64-shard concurrent URL store using shared_mutex for high-throughput reads.
class ShardedUrlStore {
 public:
  ShardedUrlStore() : counter_(100000) {}

  std::string shorten(const std::string& long_url);
  std::optional<std::string> resolve(const std::string& code) const;
  size_t size() const;

 private:
  struct Shard {
    mutable std::shared_mutex mu;
    std::unordered_map<std::string, std::string> code_to_url;
  };

  static constexpr size_t kNumShards = 64;
  std::atomic<uint64_t> counter_;
  std::array<Shard, kNumShards> shards_;

  size_t shard_index(const std::string& code) const;
};

}  // namespace shortener
