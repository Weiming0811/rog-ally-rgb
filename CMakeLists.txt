cmake_minimum_required(VERSION 3.16)
project(rog_ally_rgb_gui VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets)

add_executable(rog-ally-rgb-gui main.cpp)
target_link_libraries(rog-ally-rgb-gui PRIVATE Qt5::Widgets)

install(TARGETS rog-ally-rgb-gui RUNTIME DESTINATION bin)
