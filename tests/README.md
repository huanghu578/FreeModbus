# MODBUS 测试套件

这个目录包含nanoMODBUS库的完整测试套件，包括单元测试和集成测试。

## 测试结构

### 单元测试 (unit_tests.cpp)
- CRC16/LRC计算验证
- RTU/ASCII编码解码测试
- 协议基础功能测试
- 边界条件测试

### 集成测试 (integration_tests.cpp)
- 完整的客户端-服务器交互测试
- 错误条件和异常处理测试
- 性能基准测试
- 压力测试和内存使用测试
- 多客户端场景测试

## 运行测试

### 使用CMake
```bash
mkdir build
cd build
cmake .. -DBUILD_TESTS=ON
make
./nanoMODBUS_tests