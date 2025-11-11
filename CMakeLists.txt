cmake_minimum_required(VERSION 3.16)
project(wire-defect-detection LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# find OpenCV
find_package(OpenCV REQUIRED COMPONENTS core imgproc highgui imgcodecs photo)

message(STATUS "OpenCV version: ${OpenCV_VERSION}")
include_directories(${OpenCV_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/include) 

# Source files
file(GLOB_RECURSE SRC_FILES src/*.cpp)
list(FILTER SRC_FILES EXCLUDE REGEX ".*test.*")
add_executable(wire-defect-detection ${SRC_FILES})

target_link_libraries(wire-defect-detection ${OpenCV_LIBS})

file(GLOB TEST_FILES test/*_test.cpp)

foreach(TEST_FILE ${TEST_FILES})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    string(REGEX REPLACE "_test$" "" SOURCE_NAME ${TEST_NAME})
    add_executable(${TEST_NAME} ${TEST_FILE} src/${SOURCE_NAME}.cpp)
    target_link_libraries(${TEST_NAME} ${OpenCV_LIBS})
endforeach()