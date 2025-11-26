#include "nanoMODBUS.h"
#include "mbed.h"
#include "MODBUS_Server.h"
#include "MODBUS_RTU.h"
using namespace nanoMODBUS;

class MyServerCallbacks : public ServerCallbacks {
private:
    bool coils[100];
    bool discrete_inputs[100];
    uint16_t holding_registers[100];
    uint16_t input_registers[100];
    
public:
    MyServerCallbacks() {
        // 初始化数据
        memset(coils, 0, sizeof(coils));
        memset(discrete_inputs, 0, sizeof(discrete_inputs));
        memset(holding_registers, 0, sizeof(holding_registers));
        memset(input_registers, 0, sizeof(input_registers));
    }
    
    bool onReadCoils(uint16_t start_address, uint16_t quantity, uint8_t* coil_states) override {
        if (start_address + quantity > 100) return false;
        
        memset(coil_states, 0, (quantity + 7) / 8);
        for (uint16_t i = 0; i < quantity; i++) {
            if (coils[start_address + i]) {
                coil_states[i / 8] |= (1 << (i % 8));
            }
        }
        return true;
    }    
    bool onWriteSingleCoil(uint16_t address, bool value) override {
        if (address >= 100) return false;
        coils[address] = value;
        return true;
    }    
    bool onWriteMultipleCoils(uint16_t start_address, uint16_t quantity, const uint8_t* coil_states) override {
        if (start_address + quantity > 100) return false;        
        for (uint16_t i = 0; i < quantity; i++) {
            bool value = (coil_states[i / 8] >> (i % 8)) & 0x01;
            coils[start_address + i] = value;
        }
        return true;
    }
    
    bool onReadDiscreteInputs(uint16_t start_address, uint16_t quantity, uint8_t* input_states) override {
        if (start_address + quantity > 100) return false;        
        memset(input_states, 0, (quantity + 7) / 8);
        for (uint16_t i = 0; i < quantity; i++) {
            if (discrete_inputs[start_address + i]) {
                input_states[i / 8] |= (1 << (i % 8));
            }
        }
        return true;
    }    
    bool onReadHoldingRegisters(uint16_t start_address, uint16_t quantity, uint16_t* register_values) override {
        if (start_address + quantity > 100) return false;
        
        memcpy(register_values, holding_registers + start_address, quantity * sizeof(uint16_t));
        return true;
    }    
    bool onWriteSingleRegister(uint16_t address, uint16_t value) override {
        if (address >= 100) return false;
        holding_registers[address] = value;
        return true;
    }    
    bool onWriteMultipleRegisters(uint16_t start_address, uint16_t quantity, const uint16_t* register_values) override {
        if (start_address + quantity > 100) return false;        
        memcpy(holding_registers + start_address, register_values, quantity * sizeof(uint16_t));
        return true;
    }    
    bool onReadWriteMultipleRegisters(uint16_t read_start_address, uint16_t read_quantity,
                                     uint16_t write_start_address, uint16_t write_quantity,
                                     const uint16_t* write_values, uint16_t* read_values) override {
        if (read_start_address + read_quantity > 100 || write_start_address + write_quantity > 100) {
            return false;
        }        
        // 先执行写操作
        memcpy(holding_registers + write_start_address, write_values, write_quantity * sizeof(uint16_t));        
        // 然后执行读操作
        memcpy(read_values, holding_registers + read_start_address, read_quantity * sizeof(uint16_t));        
        return true;
    }
    
    bool onReadInputRegisters(uint16_t start_address, uint16_t quantity, uint16_t* register_values) override {
        if (start_address + quantity > 100) return false;        
        memcpy(register_values, input_registers + start_address, quantity * sizeof(uint16_t));
        return true;
    }
    
    void onException(FunctionCode function_code, ExceptionCode exception_code) override {
        printf("MODBUS Exception: Function 0x%02X, Code 0x%02X\n", 
               static_cast<uint8_t>(function_code), static_cast<uint8_t>(exception_code));
    }
};

int main() {
    // 创建串口 (RTU模式)
    BufferedSerial serial(PA_9, PA_10, 9600);
    
    // 创建RTU传输层
    RTUTransport rtu_transport(&serial, 9600, 8, SerialBase::None, 1, 1);
    
    // 创建服务器回调
    MyServerCallbacks callbacks;
    
    // 创建MODBUS服务器
    Server server(&rtu_transport, &callbacks);
    
    // 初始化服务器
    if (!server.init()) {
        printf("Failed to initialize MODBUS server\n");
        return -1;
    }
    
    printf("MODBUS Server started\n");
    
    while (true) {
        // 处理MODBUS请求
        server.processRequest(100);
        
        ThisThread::sleep_for(10ms);
    }
    
    return 0;
}