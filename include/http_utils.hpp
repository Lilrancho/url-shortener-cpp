#pragma once
#include <string>

namespace shortener {

void send_http_response(int fd, int status, const std::string& status_text,
                        const std::string& content_type,
                        const std::string& body,
                        const std::string& extra_headers = "");

std::string extract_json_url(const std::string& body);

}  // namespace shortener
