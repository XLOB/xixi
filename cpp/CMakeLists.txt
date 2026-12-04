cmake_minimum_required(VERSION 3.16)
project(xixi LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

# ---- 静态库（脑核 + 语言中枢，链接进进程内使用）----
add_library(xixi STATIC
    src/Brain.cpp
    src/LanguageCenter.cpp)
target_include_directories(xixi PUBLIC include)

# ---- C ABI 静态层（任何语言经 extern "C" 调用）----
add_library(xixi_c STATIC
    src/NodeBrainC.cpp)
target_include_directories(xixi_c PUBLIC include)
target_link_libraries(xixi_c PUBLIC xixi)

# ---- 动态库（SHARED：导出 C ABI，手机加载）----
add_library(xixi_shared SHARED
    src/Brain.cpp
    src/LanguageCenter.cpp
    src/NodeBrainC.cpp)
target_include_directories(xixi_shared PUBLIC include)
target_compile_definitions(xixi_shared PRIVATE XIXI_BUILD_SHARED)

# ---- 演示程序 ----
add_executable(xixi_demo src/main.cpp)
target_link_libraries(xixi_demo PRIVATE xixi)

add_executable(xixi_c_demo src/main_c.c)
target_link_libraries(xixi_c_demo PRIVATE xixi_c)

# ---- CLI 聊天机器人（最小形态）----
add_executable(xixi_cli src/cli.cpp)
target_link_libraries(xixi_cli PRIVATE xixi)

if (MSVC)
    target_compile_options(xixi PRIVATE /W4)
else()
    target_compile_options(xixi PRIVATE -Wall -Wextra)
endif()
