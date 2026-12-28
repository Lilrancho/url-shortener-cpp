cmake_minimum_required(VERSION 3.16)
project(url_shortener_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(shortener_core
  src/base62.cpp
  src/url_validator.cpp
  src/rate_limiter.cpp
  src/url_store.cpp
  src/http_utils.cpp
)
target_include_directories(shortener_core PUBLIC include)
target_compile_options(shortener_core PRIVATE -Wall -Wextra -Wpedantic -O2)

add_executable(url_shortener src/main.cpp)
target_link_libraries(url_shortener PRIVATE shortener_core pthread)

enable_testing()
add_executable(test_shortener tests/test_shortener.cpp)
target_link_libraries(test_shortener PRIVATE shortener_core pthread)
add_test(NAME ShortenerTests COMMAND test_shortener)
