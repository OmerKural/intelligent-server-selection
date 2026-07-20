cmake_minimum_required(VERSION 3.10)
project(intelligent-server-selection)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(intelligent-server-selection 
    src/main.cpp
    src/icmp_ping.cpp
    src/server.cpp
    src/server_record.cpp
    src/server_pool.cpp
    src/icmp_header.cpp
    src/icmp_socket.cpp
    src/printer.cpp
)

target_include_directories(intelligent-server-selection PRIVATE includes)
target_include_directories(intelligent-server-selection PRIVATE utils)

include(FetchContent)

FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

target_link_libraries(intelligent-server-selection PRIVATE nlohmann_json::nlohmann_json)