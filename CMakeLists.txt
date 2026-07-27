cmake_minimum_required(VERSION 3.10)
project(intelligent-server-selection)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(json)


# Reusable library
add_library(core
    src/ping_engine.cpp
    src/ping_session.cpp
    src/server.cpp
    src/server_record.cpp
    src/server_pool.cpp
    src/icmp_header.cpp
    src/icmp_socket.cpp
    src/output.cpp
    src/dns_resolver.cpp
)

target_include_directories(core PUBLIC
    ${PROJECT_SOURCE_DIR}/includes
    ${PROJECT_SOURCE_DIR}/utils
)

target_link_libraries(core PUBLIC
    nlohmann_json::nlohmann_json
)


# Main executable
add_executable(intelligent-server-selection
    src/main.cpp
)

target_link_libraries(intelligent-server-selection PRIVATE
    core
)


# Tests
add_subdirectory(tests)