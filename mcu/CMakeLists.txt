cmake_minimum_required(VERSION 3.16)
project(xixi_mcu LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# MCU 纯 C 版：脑核 + 语言中枢，模块互相导入
add_library(xixi_brain STATIC src/xixi_brain.c)
target_include_directories(xixi_brain PUBLIC include)

add_library(xixi_talk STATIC src/xixi_talk.c)
target_include_directories(xixi_talk PUBLIC include)
target_link_libraries(xixi_talk PUBLIC xixi_brain)

# 测试（桌面验证用；上 MCU 只取 xixi_brain + xixi_talk + include）
add_executable(xixi_mcu_test test/xixi_test.c)
target_include_directories(xixi_mcu_test PRIVATE include)
target_link_libraries(xixi_mcu_test PRIVATE xixi_talk)

add_executable(xixi_mcu_test_lib test/xixi_test_lib.c)
target_include_directories(xixi_mcu_test_lib PRIVATE include)
target_link_libraries(xixi_mcu_test_lib PRIVATE xixi_talk)

if (NOT MSVC)
    target_compile_options(xixi_brain PRIVATE -Wall -Wextra -std=c11)
    target_compile_options(xixi_talk PRIVATE -Wall -Wextra -std=c11)
endif()
