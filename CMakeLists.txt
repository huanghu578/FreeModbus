
### 2. CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.19)

project(nanoMODBUS VERSION 1.0.0 LANGUAGES C CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加mbed OS支持
find_package(mbed-os REQUIRED)

# 创建库目标
add_library(nanoMODBUS STATIC
    nanoMODBUS.h
    core/MODBUS_Core.h
    core/MODBUS_Core.cpp
    transport/MODBUS_Transport.h
    transport/MODBUS_RTU.h
    transport/MODBUS_RTU.cpp
    transport/MODBUS_ASCII.h
    transport/MODBUS_ASCII.cpp
    transport/MODBUS_TCP.h
    transport/MODBUS_TCP.cpp
    device/MODBUS_Device.h
    device/MODBUS_Server.h
    device/MODBUS_Server.cpp
    device/MODBUS_Client.h
    device/MODBUS_Client.cpp
    platform/MODBUS_Platform.h
    platform/MODBUS_Platform_mbed.cpp
)

# 包含目录
target_include_directories(nanoMODBUS PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/transport
    ${CMAKE_CURRENT_SOURCE_DIR}/device
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# 链接mbed OS
target_link_libraries(nanoMODBUS PUBLIC mbed-os)

# 编译选项
target_compile_options(nanoMODBUS PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -O2
)

# 示例程序
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# 测试程序
if(BUILD_TESTS)
    add_subdirectory(tests)
endif()