cmake_minimum_required(VERSION 3.16)

project(VirtualGroundPoints LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_path(NLOHMANN_JSON_INCLUDE_DIR
    NAMES nlohmann/json.hpp
    HINTS
        "$ENV{CONDA_PREFIX}/Library/include"
        "D:/MiniConda/Library/include"
        "D:/MiniConda/pkgs/nlohmann_json-3.11.2-h6c2663c_0/Library/include"
)

if(NOT NLOHMANN_JSON_INCLUDE_DIR)
    message(FATAL_ERROR "nlohmann/json.hpp was not found. Set NLOHMANN_JSON_INCLUDE_DIR to the include directory that contains nlohmann/json.hpp.")
endif()

add_executable(virtual_ground_points
    src/ConfigLoader.cpp
    src/GroundArcLaneMarkingGenerator.cpp
    src/GroundArrowGenerator.cpp
    src/GroundCrosswalkGenerator.cpp
    src/GroundLaneMarkingGenerator.cpp
    src/GroundPointGenerator.cpp
    src/GroundStopLineGenerator.cpp
    src/JsonConfigLoader.cpp
    src/LasWriter.cpp
    src/RoadLayoutInterpreter.cpp
    src/SceneGenerator.cpp
    src/main.cpp
)

target_include_directories(virtual_ground_points PRIVATE
    ${NLOHMANN_JSON_INCLUDE_DIR}
)

if(MSVC)
    target_compile_options(virtual_ground_points PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(virtual_ground_points PRIVATE -Wall -Wextra -Wpedantic)
endif()
