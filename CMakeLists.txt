cmake_minimum_required(VERSION 3.20)
project(car_parking_system LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.18.3
    GIT_SHALLOW TRUE
)
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(httplib nlohmann_json)

add_executable(parking_server
    src/main.cpp
    src/parking_lot.cpp
    src/json_file_storage.cpp
    src/api_server.cpp
)
target_include_directories(parking_server PRIVATE include)
target_link_libraries(parking_server PRIVATE httplib::httplib nlohmann_json::nlohmann_json)
