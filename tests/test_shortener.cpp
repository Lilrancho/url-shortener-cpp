#include "base62.hpp"
#include "rate_limiter.hpp"
#include "url_store.hpp"
#include "url_validator.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

int main() {
  // 1. Base62 encoding
  assert(shortener::encode_base62(0) == "0");
  assert(shortener::encode_base62(61) == "z");
  assert(shortener::encode_base62(62) == "10");

  // 2. URL validation & SSRF protection
  assert(shortener::validate_url("https://example.com/path?a=1").valid);
  assert(!shortener::validate_url("ftp://example.com").valid);
  assert(!shortener::validate_url("http://localhost:3000/admin").valid);
  assert(!shortener::validate_url("http://127.0.0.1/secret").valid);
  assert(!shortener::validate_url("http://169.254.169.254/latest/meta-data").valid);
  assert(!shortener::validate_url("http://192.168.1.1").valid);

  // 3. Token-bucket rate limiter
  shortener::RateLimiter limiter(3.0, 0.0);
  assert(limiter.allow("203.0.113.10"));
  assert(limiter.allow("203.0.113.10"));
  assert(limiter.allow("203.0.113.10"));
  assert(!limiter.allow("203.0.113.10"));
  assert(limiter.allow("203.0.113.11"));

  // 4. Sharded concurrent URL store stress test
  shortener::ShardedUrlStore store;
  constexpr int kThreads = 8;
  constexpr int kPerThread = 500;
  std::vector<std::thread> threads;
  threads.reserve(kThreads);
  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&, t]() {
      for (int i = 0; i < kPerThread; ++i) {
        std::string url =
            "https://example.com/" + std::to_string(t) + "/" + std::to_string(i);
        std::string code = store.shorten(url);
        auto resolved = store.resolve(code);
        assert(resolved.has_value() && *resolved == url);
      }
    });
  }
  for (auto& th : threads) th.join();
  assert(store.size() == kThreads * kPerThread);

  std::cout << "All URL shortener tests passed (" << store.size()
            << " concurrent inserts/reads verified).\n";
  return 0;
}
