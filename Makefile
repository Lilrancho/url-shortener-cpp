CXX ?= clang++
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -O2 -Iinclude
LDFLAGS ?= -pthread

CORE_SRCS = src/base62.cpp src/url_validator.cpp src/rate_limiter.cpp src/url_store.cpp src/http_utils.cpp

.PHONY: all test clean

all: url_shortener

url_shortener: $(CORE_SRCS) src/main.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

test: $(CORE_SRCS) tests/test_shortener.cpp
	$(CXX) $(CXXFLAGS) $^ -o test_shortener $(LDFLAGS)
	./test_shortener

clean:
	rm -f url_shortener test_shortener
