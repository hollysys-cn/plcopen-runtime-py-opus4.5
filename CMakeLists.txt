cmake_minimum_required(VERSION 3.16)
project(plcopen_runtime VERSION 1.0.0 LANGUAGES C)

# C11 标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 跨平台配置
if(WIN32)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    # Windows特定配置
elseif(APPLE)
    # macOS特定配置
    set(CMAKE_MACOSX_RPATH ON)
elseif(UNIX)
    # Linux特定配置
endif()

# 选项
option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(BUILD_PYTHON_MODULE "Build Python extension module" ON)
option(BUILD_TESTS "Build tests" ON)
option(BUILD_FOR_ARM "Cross-compile for ARM Cortex-M4" OFF)

# ARM交叉编译
if(BUILD_FOR_ARM)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_SOURCE_DIR}/toolchain/arm-cortex-m4.cmake)
endif()

# 查找Python（用于构建扩展模块）
if(BUILD_PYTHON_MODULE)
    find_package(Python3 COMPONENTS Interpreter Development REQUIRED)
    message(STATUS "Python3 found: ${Python3_EXECUTABLE}")
    message(STATUS "Python3 include dirs: ${Python3_INCLUDE_DIRS}")
    message(STATUS "Python3 libraries: ${Python3_LIBRARIES}")
endif()

# 源文件
set(CORE_SOURCES
    src/core/function_block.c
    src/core/block_registry.c
)

set(BLOCKS_SOURCES
    src/blocks/pid.c
    src/blocks/pt1.c
)

set(PYTHON_SOURCES
    src/python/pyext_plcopen.c
    src/python/script_loader.c
)

# 核心库
add_library(plcopen_core ${CORE_SOURCES} ${BLOCKS_SOURCES})
target_include_directories(plcopen_core PUBLIC
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/blocks
)

# Python扩展模块
if(BUILD_PYTHON_MODULE)
    Python3_add_library(plcopen MODULE ${PYTHON_SOURCES})
    target_link_libraries(plcopen PRIVATE plcopen_core)
    target_include_directories(plcopen PRIVATE
        ${Python3_INCLUDE_DIRS}
        ${CMAKE_SOURCE_DIR}/src/core
        ${CMAKE_SOURCE_DIR}/src/blocks
        ${CMAKE_SOURCE_DIR}/src/python
    )
    
    # 设置Python模块属性
    set_target_properties(plcopen PROPERTIES
        PREFIX ""
        OUTPUT_NAME "plcopen"
    )
    if(WIN32)
        set_target_properties(plcopen PROPERTIES SUFFIX ".pyd")
    endif()
endif()

# 主程序（用于测试）
if(BUILD_PYTHON_MODULE)
    add_executable(plcopen_main src/main.c src/python/script_loader.c)
    target_link_libraries(plcopen_main PRIVATE plcopen_core ${Python3_LIBRARIES})
    target_include_directories(plcopen_main PRIVATE 
        ${Python3_INCLUDE_DIRS}
        ${CMAKE_SOURCE_DIR}/src/python
    )
    target_compile_definitions(plcopen_main PRIVATE WITH_PYTHON)
else()
    add_executable(plcopen_main src/main.c)
    target_link_libraries(plcopen_main PRIVATE plcopen_core)
endif()

# 测试
if(BUILD_TESTS)
    enable_testing()
    
    add_executable(test_pid tests/test_pid.c)
    target_link_libraries(test_pid PRIVATE plcopen_core)
    add_test(NAME test_pid COMMAND test_pid)
    
    add_executable(test_pt1 tests/test_pt1.c)
    target_link_libraries(test_pt1 PRIVATE plcopen_core)
    add_test(NAME test_pt1 COMMAND test_pt1)
endif()

# 安装
install(TARGETS plcopen_core
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY src/core/ src/blocks/
    DESTINATION include/plcopen
    FILES_MATCHING PATTERN "*.h"
)

if(BUILD_PYTHON_MODULE)
    install(TARGETS plcopen
        LIBRARY DESTINATION lib/python
        RUNTIME DESTINATION lib/python
    )
endif()

# 打印配置信息
message(STATUS "")
message(STATUS "PLCOpen Runtime Configuration:")
message(STATUS "  C Standard: C${CMAKE_C_STANDARD}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Shared libs: ${BUILD_SHARED_LIBS}")
message(STATUS "  Python module: ${BUILD_PYTHON_MODULE}")
message(STATUS "  Tests: ${BUILD_TESTS}")
message(STATUS "  ARM build: ${BUILD_FOR_ARM}")
message(STATUS "")
