#include "http_utils.hpp"
#include "rate_limiter.hpp"
#include "url_store.hpp"
#include "url_validator.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <queue>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

volatile std::sig_atomic_t g_running = 1;

void handle_signal(int) { g_running = 0; }

void handle_client(int client_fd, const std::string& client_ip,
                   shortener::ShardedUrlStore& store,
                   shortener::RateLimiter& limiter,
                   const std::string& base_url) {
  if (!limiter.allow(client_ip)) {
    shortener::send_http_response(client_fd, 429, "Too Many Requests", "application/json",
                  R"({"error":"Rate limit exceeded"})",
                  "Retry-After: 1\r\n");
    ::close(client_fd);
    return;
  }

  constexpr size_t kMaxRequestBytes = 8192;
  std::string req;
  req.reserve(2048);
  char buf[2048];
  while (req.size() < kMaxRequestBytes) {
    ssize_t n = ::recv(client_fd, buf, sizeof(buf), 0);
    if (n <= 0) break;
    req.append(buf, static_cast<size_t>(n));
    if (req.find("\r\n\r\n") != std::string::npos) break;
  }

  if (req.empty() || req.size() >= kMaxRequestBytes) {
    shortener::send_http_response(client_fd, 413, "Payload Too Large", "application/json",
                  R"({"error":"Request too large or empty"})");
    ::close(client_fd);
    return;
  }

  auto line_end = req.find("\r\n");
  std::istringstream first_line(req.substr(0, line_end));
  std::string method, path;
  first_line >> method >> path;

  if (method == "GET" && path == "/health") {
    shortener::send_http_response(client_fd, 200, "OK", "application/json",
                  R"({"status":"ok"})");
  } else if (method == "POST" && path == "/shorten") {
    auto header_end = req.find("\r\n\r\n");
    std::string body =
        header_end == std::string::npos ? "" : req.substr(header_end + 4);
    std::string long_url = shortener::extract_json_url(body);
    auto check = shortener::validate_url(long_url);
    if (!check.valid) {
      shortener::send_http_response(client_fd, 400, "Bad Request", "application/json",
                    "{\"error\":\"" + check.error + "\"}");
    } else {
      std::string code = store.shorten(long_url);
      shortener::send_http_response(client_fd, 201, "Created", "application/json",
                    "{\"code\":\"" + code + "\",\"shortUrl\":\"" + base_url +
                        "/" + code + "\"}");
    }
  } else if (method == "GET" && path.size() > 1) {
    std::string code = path.substr(1);
    auto resolved = store.resolve(code);
    if (!resolved.has_value()) {
      shortener::send_http_response(client_fd, 404, "Not Found", "application/json",
                    R"({"error":"Short code not found"})");
    } else {
      shortener::send_http_response(client_fd, 302, "Found", "text/plain", "",
                    "Location: " + *resolved + "\r\n");
    }
  } else {
    shortener::send_http_response(client_fd, 404, "Not Found", "application/json",
                  R"({"error":"Route not found"})");
  }

  ::close(client_fd);
}

}  // namespace

int main() {
  std::signal(SIGINT, handle_signal);
  std::signal(SIGTERM, handle_signal);

  const int port = std::getenv("PORT") ? std::atoi(std::getenv("PORT")) : 8080;
  const std::string base_url =
      "http://localhost:" + std::to_string(port);

  int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) {
    std::cerr << "Failed to create socket\n";
    return 1;
  }

  int opt = 1;
  ::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(static_cast<uint16_t>(port));

  if (::bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0 ||
      ::listen(server_fd, 128) < 0) {
    std::cerr << "Failed to bind/listen on port " << port << "\n";
    ::close(server_fd);
    return 1;
  }

  shortener::ShardedUrlStore store;
  shortener::RateLimiter limiter(/*capacity=*/20.0, /*refill_per_sec=*/10.0);

  std::mutex queue_mu;
  std::queue<std::pair<int, std::string>> work_queue;
  constexpr size_t kMaxQueueSize = 1024;

  unsigned int num_threads = std::max(4u, std::thread::hardware_concurrency());
  std::vector<std::thread> workers;
  workers.reserve(num_threads);
  for (unsigned int i = 0; i < num_threads; ++i) {
    workers.emplace_back([&]() {
      while (g_running) {
        std::pair<int, std::string> item{-1, ""};
        {
          std::lock_guard<std::mutex> lock(queue_mu);
          if (!work_queue.empty()) {
            item = std::move(work_queue.front());
            work_queue.pop();
          }
        }
        if (item.first >= 0) {
          handle_client(item.first, item.second, store, limiter, base_url);
        } else {
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
      }
    });
  }

  std::cout << "URL Shortener listening on 0.0.0.0:" << port << " ("
            << num_threads << " worker threads)\n";

  while (g_running) {
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    int client_fd = ::accept(
        server_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
    if (client_fd < 0) continue;

    char ip_buf[INET_ADDRSTRLEN] = "unknown";
    ::inet_ntop(AF_INET, &client_addr.sin_addr, ip_buf, sizeof(ip_buf));

    std::lock_guard<std::mutex> lock(queue_mu);
    if (work_queue.size() >= kMaxQueueSize) {
      shortener::send_http_response(client_fd, 503, "Service Unavailable", "application/json",
                    R"({"error":"Server busy"})");
      ::close(client_fd);
    } else {
      work_queue.emplace(client_fd, std::string(ip_buf));
    }
  }

  ::close(server_fd);
  for (auto& w : workers) {
    if (w.joinable()) w.join();
  }
  return 0;
}
