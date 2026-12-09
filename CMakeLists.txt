
cmake_minimum_required(VERSION 3.16)
project(opencv_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)

add_executable(opencv_demo main.cpp)
target_include_directories(opencv_demo PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(opencv_demo PRIVATE ${OpenCV_LIBS})

add_executable(identify Programs/identify.cpp)
target_include_directories(identify PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(identify PRIVATE ${OpenCV_LIBS})

add_executable(road Programs/road.cpp)
target_include_directories(road PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(road PRIVATE ${OpenCV_LIBS})
