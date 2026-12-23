cmake_minimum_required(VERSION 3.16)
project(nvxk_install_smoke LANGUAGES CXX)

find_package(NVXK REQUIRED)

add_executable(nvxk_install_smoke main.cpp)
target_link_libraries(nvxk_install_smoke PRIVATE NVXK::nvxk_core)
