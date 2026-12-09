cmake_minimum_required(VERSION 3.16)

project(RMschool LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)

# quirc：单文件 QR 解码库（OpenCV 的 QRCodeDetector 在部分发行版里没编解码器）
set(QUIRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/quirc")
add_library(quirc STATIC
    ${QUIRC_DIR}/quirc.c
    ${QUIRC_DIR}/decode.c
    ${QUIRC_DIR}/identify.c
    ${QUIRC_DIR}/version_db.c)
target_include_directories(quirc PUBLIC ${QUIRC_DIR})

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
target_include_directories(road PRIVATE ${QUIRC_DIR})
target_link_libraries(road PRIVATE quirc)
