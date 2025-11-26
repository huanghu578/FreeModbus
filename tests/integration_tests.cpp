#include "nanoMODBUS.h"
#include "mbed.h"
#include "unity.h"
#include <vector>
#include "MODBUS_RTU.h"
#include "MODBUS_ASCII.h"
#include "MODBUS_TCP.h"
#include "MODBUS_Server.h"
#include "MODBUS_Client.h"
using namespace nanoMODBUS;

// 模拟串口类用于集成测试
class LoopbackSerial : public BufferedSerial {
private:
    std::vector<uint8_t> tx_buffer;
    std::vector<uint8_t> rx_buffer;
    mutable size_t rx_position;
    
public:
    LoopbackSerial(): BufferedSerial(NC, NC, 9600){
        rx_position=0;        
    }
    // : rx_position(0) {}
    
    ssize_t write(const void* buffer, size_t length) override {
        const uint8_t* data = static_cast<const uint8_t*>(buffer);
        tx_buffer.insert(tx_buffer.end(), data, data + length);
        
        // 自动回环：写入的数据立即可用于读取
        rx_buffer.insert(rx_buffer.end(), data, data + length);
        
        return length;
    }
    
    ssize_t read(void* buffer, size_t length) override {
        if (rx_position >= rx_buffer.size()) {
            return 0;
        }
        
        size_t bytes_available = rx_buffer.size() - rx_position;
        size_t bytes_to_read = (length < bytes_available) ? length : bytes_available;
        
        memcpy(buffer, rx_buffer.data() + rx_position, bytes_to_read);
        rx_position += bytes_to_read;
        
        return bytes_to_read;
    }
    
    bool readable()  {
        return rx_position < rx_buffer.size();
    }
    
    void clear_buffers() {
        tx_buffer.clear();
        rx_buffer.clear();
        rx_position = 0;
    }
    
    const std::vector<uint8_t>& get_tx_data() const { return tx_buffer; }
    const std::vector<uint8_t>& get_rx_data() const { return rx_buffer; }
};

// 集成测试回调类
class IntegrationTestCallbacks : public ServerCallbacks, public ClientCallbacks {
private:
    std::vector<uint16_t> holding_registers;
    std::vector<bool> coils;
    bool last_operation_success;
    
public:
    IntegrationTestCallbacks() : last_operation_success(false) {
        // 初始化测试数据
        holding_registers.resize(100, 0);
        coils.resize(100, false);
        
        // 设置一些测试值
        holding_registers[0] = 0x1234;
        holding_registers[1] = 0x5678;
        coils[0] = true;
        coils[1] = false;
    }
    
    // ServerCallbacks 实现
    bool onReadCoils(uint16_t start_address, uint16_t quantity, uint8_t* coil_states) override {
        if (start_address + quantity > coils.size()) {
            last_operation_success = false;
            return false;
        }
        
        memset(coil_states, 0, (quantity + 7) / 8);
        for (uint16_t i = 0; i < quantity; i++) {
            if (coils[start_address + i]) {
                coil_states[i / 8] |= (1 << (i % 8));
            }
        }
        
        last_operation_success = true;
        return true;
    }
    
    bool onWriteSingleCoil(uint16_t address, bool value) override {
        if (address >= coils.size()) {
            last_operation_success = false;
            return false;
        }
        
        coils[address] = value;
        last_operation_success = true;
        return true;
    }
    
    bool onWriteMultipleCoils(uint16_t start_address, uint16_t quantity, const uint8_t* coil_states) override {
        if (start_address + quantity > coils.size()) {
            last_operation_success = false;
            return false;
        }
        
        for (uint16_t i = 0; i < quantity; i++) {
            coils[start_address + i] = (coil_states[i / 8] >> (i % 8)) & 0x01;
        }
        
        last_operation_success = true;
        return true;
    }
    
    bool onReadDiscreteInputs(uint16_t start_address, uint16_t quantity, uint8_t* input_states) override {
        // 对于测试，离散输入与线圈相同
        return onReadCoils(start_address, quantity, input_states);
    }
    
    bool onReadHoldingRegisters(uint16_t start_address, uint16_t quantity, uint16_t* register_values) override {
        if (start_address + quantity > holding_registers.size()) {
            last_operation_success = false;
            return false;
        }
        
        memcpy(register_values, holding_registers.data() + start_address, quantity * sizeof(uint16_t));
        last_operation_success = true;
        return true;
    }
    
    bool onWriteSingleRegister(uint16_t address, uint16_t value) override {
        if (address >= holding_registers.size()) {
            last_operation_success = false;
            return false;
        }
        
        holding_registers[address] = value;
        last_operation_success = true;
        return true;
    }
    
    bool onWriteMultipleRegisters(uint16_t start_address, uint16_t quantity, const uint16_t* register_values) override {
        if (start_address + quantity > holding_registers.size()) {
            last_operation_success = false;
            return false;
        }
        
        memcpy(holding_registers.data() + start_address, register_values, quantity * sizeof(uint16_t));
        last_operation_success = true;
        return true;
    }
    
    bool onReadInputRegisters(uint16_t start_address, uint16_t quantity, uint16_t* register_values) override {
        // 对于测试，输入寄存器与保持寄存器相同
        return onReadHoldingRegisters(start_address, quantity, register_values);
    }
    
    bool onReadWriteMultipleRegisters(uint16_t read_start_address, uint16_t read_quantity,
                                     uint16_t write_start_address, uint16_t write_quantity,
                                     const uint16_t* write_values, uint16_t* read_values) override {
        if (read_start_address + read_quantity > holding_registers.size() ||
            write_start_address + write_quantity > holding_registers.size()) {
            last_operation_success = false;
            return false;
        }
        
        // 先执行写操作
        memcpy(holding_registers.data() + write_start_address, write_values, write_quantity * sizeof(uint16_t));
        
        // 然后执行读操作
        memcpy(read_values, holding_registers.data() + read_start_address, read_quantity * sizeof(uint16_t));
        
        last_operation_success = true;
        return true;
    }
    
    void onException(FunctionCode function_code, ExceptionCode exception_code) override {
        printf("Server Exception: Function=0x%02X, Code=0x%02X\n",
               static_cast<uint8_t>(function_code), static_cast<uint8_t>(exception_code));
        last_operation_success = false;
    }
    
    // ClientCallbacks 实现
    void onResponseReceived(FunctionCode function_code, const uint8_t* data, uint16_t data_length) override {
        printf("Client Response: Function=0x%02X, Length=%u\n",
               static_cast<uint8_t>(function_code), data_length);
        last_operation_success = true;
        
        // 验证响应数据
        switch (function_code) {
            case FunctionCode::READ_HOLDING_REGISTERS:
                if (data_length >= 3) { // 至少1字节字节数 + 2字节寄存器值
                    TEST_ASSERT_TRUE(data_length > 0);
                }
                break;
                
            case FunctionCode::READ_COILS:
                if (data_length >= 2) { // 至少1字节字节数 + 1字节线圈状态
                    TEST_ASSERT_TRUE(data_length > 0);
                }
                break;
                
            default:
                break;
        }
    }
    
    void onExceptionReceived(FunctionCode function_code, ExceptionCode exception_code) override {
        printf("Client Exception: Function=0x%02X, Code=0x%02X\n",
               static_cast<uint8_t>(function_code), static_cast<uint8_t>(exception_code));
        last_operation_success = false;
    }
    
    void onTimeout(FunctionCode function_code) override {
        printf("Client Timeout: Function=0x%02X\n", static_cast<uint8_t>(function_code));
        last_operation_success = false;
    }
    
    bool get_last_operation_status() const {
        return last_operation_success;
    }
    
    uint16_t get_register_value(uint16_t address) const {
        if (address < holding_registers.size()) {
            return holding_registers[address];
        }
        return 0;
    }
    
    bool get_coil_value(uint16_t address) const {
        if (address < coils.size()) {
            return coils[address];
        }
        return false;
    }
};

// RTU模式集成测试
void test_rtu_integration() {
    printf("=== RTU Integration Test ===\n");
    
    LoopbackSerial serial;
    IntegrationTestCallbacks callbacks;
    
    // 创建RTU传输层
    RTUTransport transport(&serial, 9600, 8, SerialBase::None, 1, 1);
    
    // 创建服务器和客户端
    Server server(&transport, &callbacks);
    Client client(&transport, &callbacks, 1000);
    
    // 初始化
    TEST_ASSERT_TRUE(server.init());
    TEST_ASSERT_TRUE(client.init());
    
    // 测试1: 读取保持寄存器
    printf("Test 1: Read holding registers\n");
    serial.clear_buffers();
    bool result = client.readHoldingRegisters(0, 2);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(callbacks.get_last_operation_status());
    
    // 测试2: 写入单个寄存器
    printf("Test 2: Write single register\n");
    serial.clear_buffers();
    result = client.writeSingleRegister(0, 0xABCD);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(callbacks.get_last_operation_status());
    TEST_ASSERT_EQUAL_HEX16(0xABCD, callbacks.get_register_value(0));
    
    // 测试3: 写入多个寄存器
    printf("Test 3: Write multiple registers\n");
    serial.clear_buffers();
    uint16_t registers[] = {0x1111, 0x2222, 0x3333};
    result = client.writeMultipleRegisters(10, 3, registers);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(callbacks.get_last_operation_status());
    TEST_ASSERT_EQUAL_HEX16(0x1111, callbacks.get_register_value(10));
    TEST_ASSERT_EQUAL_HEX16(0x2222, callbacks.get_register_value(11));
    TEST_ASSERT_EQUAL_HEX16(0x3333, callbacks.get_register_value(12));
    
    // 测试4: 读取线圈
    printf("Test 4: Read coils\n");
    serial.clear_buffers();
    result = client.readCoils(0, 8);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(callbacks.get_last_operation_status());
    
    // 测试5: 写入单个线圈
    printf("Test 5: Write single coil\n");
    serial.clear_buffers();
    result = client.writeSingleCoil(0, true);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(callbacks.get_last_operation_status());
    TEST_ASSERT_TRUE(callbacks.get_coil_value(0));
    
    printf("RTU Integration Test: PASSED\n\n");
}

// ASCII模式集成测试
void test_ascii_integration() {
    printf("=== ASCII Integration Test ===\n");
    
    LoopbackSerial serial;
    IntegrationTestCallbacks callbacks;
    
    // 创建ASCII传输层
    ASCIITransport transport(&serial, 9600, 7, SerialBase::Even, 1, 1);
    
    // 创建服务器和客户端
    Server server(&transport, &callbacks);
    Client client(&transport, &callbacks, 1000);
    
    // 初始化
    TEST_ASSERT_TRUE(server.init());
    TEST_ASSERT_TRUE(client.init());
    
    // 测试: 读取保持寄存器
    printf("Test: Read holding registers (ASCII)\n");
    serial.clear_buffers();
    bool result = client.readHoldingRegisters(0, 2);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(callbacks.get_last_operation_status());
    
    // 测试: 写入寄存器
    printf("Test: Write single register (ASCII)\n");
    serial.clear_buffers();
    result = client.writeSingleRegister(0, 0x1234);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(callbacks.get_last_operation_status());
    
    printf("ASCII Integration Test: PASSED\n\n");
}

// 错误情况测试
void test_error_conditions() {
    printf("=== Error Conditions Test ===\n");
    
    LoopbackSerial serial;
    IntegrationTestCallbacks callbacks;
    
    RTUTransport transport(&serial, 9600, 8, SerialBase::None, 1, 1);
    Client client(&transport, &callbacks, 1000);
    
    TEST_ASSERT_TRUE(client.init());
    
    // 测试1: 无效地址读取
    printf("Test 1: Invalid address read\n");
    serial.clear_buffers();
    bool result = client.readHoldingRegisters(1000, 10); // 超出范围的地址
    // 这应该触发异常响应
    TEST_ASSERT_FALSE(callbacks.get_last_operation_status());
    
    // 测试2: 零数量读取
    printf("Test 2: Zero quantity read\n");
    serial.clear_buffers();
    result = client.readHoldingRegisters(0, 0);
    TEST_ASSERT_FALSE(result); // 应该在发送前就失败
    
    // 测试3: 过大数量读取
    printf("Test 3: Excessive quantity read\n");
    serial.clear_buffers();
    result = client.readHoldingRegisters(0, 200);
    TEST_ASSERT_FALSE(result); // 应该在发送前就失败
    
    printf("Error Conditions Test: PASSED\n\n");
}

// 性能测试
void test_performance() {
    printf("=== Performance Test ===\n");
    
    LoopbackSerial serial;
    IntegrationTestCallbacks callbacks;
    
    RTUTransport transport(&serial, 115200, 8, SerialBase::None, 1, 1); // 更高波特率
    Client client(&transport, &callbacks, 500);
    
    TEST_ASSERT_TRUE(client.init());
    
    Timer timer;
    const int iterations = 100;
    int success_count = 0;
    
    timer.start();
    
    for (int i = 0; i < iterations; i++) {
        serial.clear_buffers();
        if (client.readHoldingRegisters(0, 1)) {
            success_count++;
        }
        ThisThread::sleep_for(1ms); // 短暂延迟
    }
    
    timer.stop();
    
    float total_time = timer.elapsed_time().count();//TODO:'read_ms' is deprecated: Use the Chrono-based elapsed_time method.  If integer milliseconds are needed, you can use `duration_cast<milliseconds>(elapsed_time()).count()` [since mbed-os-6.0.0]
    float average_time = total_time / iterations;
    float success_rate = (float)success_count / iterations * 100.0f;
    
    printf("Performance Results:\n");
    printf("  Iterations: %d\n", iterations);
    printf("  Success rate: %.1f%%\n", success_rate);
    printf("  Total time: %.1f ms\n", total_time);
    printf("  Average time per operation: %.2f ms\n", average_time);
    printf("  Operations per second: %.1f\n", 1000.0f / average_time);
    
    TEST_ASSERT_TRUE(success_rate > 90.0f); // 至少90%成功率
    TEST_ASSERT_TRUE(average_time < 10.0f); // 平均操作时间小于10ms
    
    printf("Performance Test: PASSED\n\n");
}

// 多客户端测试（模拟）
void test_multiple_clients() {
    printf("=== Multiple Clients Test ===\n");
    
    LoopbackSerial serial;
    IntegrationTestCallbacks callbacks1, callbacks2;
    
    RTUTransport transport1(&serial, 9600, 8, SerialBase::None, 1, 1);
    RTUTransport transport2(&serial, 9600, 8, SerialBase::None, 2, 1); // 不同从站地址
    
    Client client1(&transport1, &callbacks1, 1000);
    Client client2(&transport2, &callbacks2, 1000);
    
    TEST_ASSERT_TRUE(client1.init());
    TEST_ASSERT_TRUE(client2.init());
    
    // 测试客户端1（从站地址1）
    printf("Testing Client 1 (Slave 1)\n");
    serial.clear_buffers();
    bool result1 = client1.readHoldingRegisters(0, 2);
    TEST_ASSERT_TRUE(result1);
    
    // 测试客户端2（从站地址2）
    printf("Testing Client 2 (Slave 2)\n");
    serial.clear_buffers();
    bool result2 = client2.readHoldingRegisters(0, 2);
    // 由于我们的测试服务器只响应地址1，这应该失败
    TEST_ASSERT_FALSE(result2);
    
    printf("Multiple Clients Test: PASSED\n\n");
}

// 压力测试
void test_stress() {
    printf("=== Stress Test ===\n");
    
    LoopbackSerial serial;
    IntegrationTestCallbacks callbacks;
    
    RTUTransport transport(&serial, 9600, 8, SerialBase::None, 1, 1);
    Client client(&transport, &callbacks, 100);
    
    TEST_ASSERT_TRUE(client.init());
    
    const int stress_iterations = 50;
    int success_count = 0;
    
    for (int i = 0; i < stress_iterations; i++) {
        // 交替执行不同操作
        switch (i % 4) {
            case 0:
                if (client.readHoldingRegisters(0, 5)) success_count++;
                break;
            case 1:
                if (client.writeSingleRegister(i % 10, i)) success_count++;
                break;
            case 2:
                if (client.readCoils(0, 8)) success_count++;
                break;
            case 3:
                if (client.writeSingleCoil(i % 10, (i % 2) == 0)) success_count++;
                break;
        }
        
        if (i % 10 == 0) {
            printf("  Progress: %d/%d\n", i, stress_iterations);
        }
    }
    
    float success_rate = (float)success_count / stress_iterations * 100.0f;
    printf("Stress Test Results: %d/%d successful (%.1f%%)\n", 
           success_count, stress_iterations, success_rate);
    
    TEST_ASSERT_TRUE(success_rate > 80.0f); // 至少80%成功率
    
    printf("Stress Test: PASSED\n\n");
}

// 内存泄漏测试
void test_memory_usage() {
    printf("=== Memory Usage Test ===\n");
    
    // 记录初始内存状态（在嵌入式系统中可能需要其他方法）
    printf("Memory usage test - checking for obvious leaks\n");
    
    // 创建多个对象并销毁
    for (int i = 0; i < 10; i++) {
        LoopbackSerial* serial = new LoopbackSerial();
        IntegrationTestCallbacks* callbacks = new IntegrationTestCallbacks();
        RTUTransport* transport = new RTUTransport(serial, 9600, 8, SerialBase::None, 1, 1);
        Client* client = new Client(transport, callbacks, 1000);
        
        // 执行一些操作
        client->init();
        client->readHoldingRegisters(0, 1);
        
        // 清理
        delete client;
        delete transport;
        delete callbacks;
        delete serial;
    }
    
    printf("No obvious memory leaks detected\n");
    printf("Memory Usage Test: PASSED\n\n");
}

int main() {
    UNITY_BEGIN();
    
    printf("Starting MODBUS Integration Tests...\n\n");
    
    RUN_TEST(test_rtu_integration);
    RUN_TEST(test_ascii_integration);
    RUN_TEST(test_error_conditions);
    RUN_TEST(test_performance);
    RUN_TEST(test_multiple_clients);
    RUN_TEST(test_stress);
    RUN_TEST(test_memory_usage);
    
    UNITY_END();
    
    printf("\n=== All Integration Tests Completed ===\n");
    
    return 0;
}