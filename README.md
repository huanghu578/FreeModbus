# nanoMODBUS for mbed OS 6

一个专为mbed OS 6设计的轻量级、高性能MODBUS库，支持RTU、ASCII和TCP模式。

## 特性

- ✅ 完整的MODBUS协议实现
- ✅ 支持RTU、ASCII、TCP传输模式
- ✅ 同时支持服务器(从站)和客户端(主站)
- ✅ 基于mbed OS 6和BufferedSerial
- ✅ 分层架构，易于移植
- ✅ 生产环境就绪
- ✅ 完整的错误处理和超时控制
- ✅ 线程安全设计

## 支持的MODBUS功能码

### 位操作
- 0x01: 读取线圈
- 0x02: 读取离散输入
- 0x05: 写单个线圈
- 0x0F: 写多个线圈

### 字操作
- 0x03: 读保持寄存器
- 0x04: 读输入寄存器
- 0x06: 写单个寄存器
- 0x10: 写多个寄存器
- 0x17: 读写多个寄存器

## 快速开始

### 安装

1. 将本库添加到您的mbed项目中
2. 在`mbed_app.json`中添加串口配置
3. 包含头文件：`#include "nanoMODBUS.h"`

### 服务器示例

```cpp
#include "nanoMODBUS.h"
#include "mbed.h"

// 创建串口
BufferedSerial serial(PA_9, PA_10, 9600);

// 创建RTU传输
nanoMODBUS::RTUTransport transport(&serial, 9600);

// 创建服务器回调
class MyCallbacks : public nanoMODBUS::ServerCallbacks {
    // 实现回调方法...
};

MyCallbacks callbacks;

// 创建服务器
nanoMODBUS::Server server(&transport, &callbacks);

int main() {
    server.init();
    
    while (true) {
        server.processRequest();
        ThisThread::sleep_for(10ms);
    }
}