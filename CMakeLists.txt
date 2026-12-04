cmake_minimum_required(VERSION 3.16)
project(xixi LANGUAGES C CXX)

# 兮兮——大工程套小工程：cpp（桌面/手机）+ mcu（单片机）
add_subdirectory(cpp)
add_subdirectory(mcu)
