cmake_minimum_required(VERSION 3.24)
project(expense_tracker C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Dependencies: use the version installed on the system if there is one,
# otherwise download it (FIND_PACKAGE_ARGS requires CMake 3.24+).
FetchContent_Declare(json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  FIND_PACKAGE_ARGS NAMES nlohmann_json)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
  FIND_PACKAGE_ARGS NAMES GTest)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(json googletest)

# cpp-httplib: distro packages (e.g. Ubuntu's libcpp-httplib-dev) ship it as a compiled
# library without a CMake config, so look for it by hand before downloading it.
find_path(HTTPLIB_INCLUDE_DIR httplib.h)
find_library(HTTPLIB_LIBRARY cpp-httplib)
if(HTTPLIB_INCLUDE_DIR AND HTTPLIB_LIBRARY)
  add_library(httplib_system INTERFACE)
  target_include_directories(httplib_system INTERFACE ${HTTPLIB_INCLUDE_DIR})
  find_package(Threads REQUIRED)
  target_link_libraries(httplib_system INTERFACE ${HTTPLIB_LIBRARY} Threads::Threads)
  add_library(httplib::httplib ALIAS httplib_system)
else()
  FetchContent_Declare(httplib
    URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.18.1.tar.gz)
  FetchContent_MakeAvailable(httplib)
endif()

find_package(SQLite3 REQUIRED)

# Core logic as a library so it can be unit tested without the HTTP server
add_library(expense_core src/expense_repository.cpp src/validation.cpp)
target_include_directories(expense_core PUBLIC src)
target_link_libraries(expense_core PUBLIC SQLite::SQLite3 nlohmann_json::nlohmann_json)
target_compile_options(expense_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(expense_server src/main.cpp)
target_link_libraries(expense_server PRIVATE expense_core httplib::httplib)
target_compile_options(expense_server PRIVATE -Wall -Wextra)

enable_testing()
add_executable(expense_tests tests/repository_test.cpp tests/validation_test.cpp)
target_link_libraries(expense_tests PRIVATE expense_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(expense_tests)
