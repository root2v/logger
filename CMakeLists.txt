cmake_minimum_required(VERSION 3.16)

project(logger_demo C)

# 可选：默认用较新的C标准（你的代码用到localtime_r等，C11更稳）
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# 生成库：logger
add_library(logger STATIC
    logger.c
)

target_include_directories(logger
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# Linux/POSIX: 给一些常用的特性宏（可选，但推荐）
if(UNIX AND NOT APPLE)
    target_compile_definitions(logger PRIVATE _POSIX_C_SOURCE=200809L)
endif()

# 编译警告（按需）
if(MSVC)
    target_compile_options(logger PRIVATE /W4)
else()
    target_compile_options(logger PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 生成可执行文件：demo
add_executable(demo
    main.c
)

target_link_libraries(demo PRIVATE logger)