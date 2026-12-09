cmake_minimum_required(VERSION 3.16)

project(RMschool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)

# 配图目录：构建期可覆盖（cmake -B build -DRM_IMAGES_DIR=/path/to/photos）
set(RM_IMAGES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/identify_photos"
    CACHE PATH "RMschool 配图目录")

# 统一给每个可执行目标配置 OpenCV 与配图目录宏
function(rm_target name src)
    add_executable(${name} ${src})
    target_include_directories(${name} PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(${name} PRIVATE ${OpenCV_LIBS})
    target_compile_definitions(${name} PRIVATE RM_IMAGES_DIR="${RM_IMAGES_DIR}")
endfunction()

rm_target(opencv_demo main.cpp)
rm_target(identify Programs/identify.cpp)
rm_target(road Programs/road.cpp)
