#include "http_utils.hpp"
#include <sys/socket.h>
#include <sstream>

namespace shortener {

void send_http_response(int fd, int status, const std::string& status_text,
                        const std::string& content_type,
                        const std::string& body,
                        const std::string& extra_headers) {
  std::ostringstream oss;
  oss << "HTTP/1.1 " << status << " " << status_text << "\r\n"
      << "Content-Type: " << content_type << "\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "Connection: close\r\n"
      << "X-Content-Type-Options: nosniff\r\n"
      << extra_headers << "\r\n"
      << body;
  std::string raw = oss.str();
  size_t sent = 0;
  while (sent < raw.size()) {
    ssize_t n = ::send(fd, raw.data() + sent, raw.size() - sent, 0);
    if (n <= 0) break;
    sent += static_cast<size_t>(n);
  }
}

std::string extract_json_url(const std::string& body) {
  auto key_pos = body.find("\"url\"");
  if (key_pos == std::string::npos) return "";
  auto colon = body.find(':', key_pos + 5);
  if (colon == std::string::npos) return "";
  auto q1 = body.find('"', colon + 1);
  if (q1 == std::string::npos) return "";
  auto q2 = body.find('"', q1 + 1);
  if (q2 == std::string::npos) return "";
  return body.substr(q1 + 1, q2 - q1 - 1);
}

}  // namespace shortener
