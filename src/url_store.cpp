#include "url_store.hpp"
#include "base62.hpp"
#include <functional>

namespace shortener {

size_t ShardedUrlStore::shard_index(const std::string& code) const {
  return std::hash<std::string>{}(code) % kNumShards;
}

std::string ShardedUrlStore::shorten(const std::string& long_url) {
  uint64_t id = counter_.fetch_add(1, std::memory_order_relaxed);
  std::string code = encode_base62(id);
  auto& shard = shards_[shard_index(code)];
  std::unique_lock<std::shared_mutex> lock(shard.mu);
  shard.code_to_url.emplace(code, long_url);
  return code;
}

std::optional<std::string> ShardedUrlStore::resolve(
    const std::string& code) const {
  const auto& shard = shards_[shard_index(code)];
  std::shared_lock<std::shared_mutex> lock(shard.mu);
  auto it = shard.code_to_url.find(code);
  if (it == shard.code_to_url.end()) {
    return std::nullopt;
  }
  return it->second;
}

size_t ShardedUrlStore::size() const {
  size_t total = 0;
  for (const auto& shard : shards_) {
    std::shared_lock<std::shared_mutex> lock(shard.mu);
    total += shard.code_to_url.size();
  }
  return total;
}

}  // namespace shortener
