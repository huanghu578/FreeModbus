#include "nanoMODBUS.h"
#include "mbed.h"
#include "MODBUS_Client.h"
#include "MODBUS_RTU.h"
using namespace nanoMODBUS;

class MyClientCallbacks : public ClientCallbacks {
public:
    void onResponseReceived(FunctionCode function_code, const uint8_t* data, uint16_t data_length) override {
        printf("Response received: Function 0x%02X, Data length: %u\n", 
               static_cast<uint8_t>(function_code), data_length);
        
        // 处理响应数据
        switch (function_code) {
            case FunctionCode::READ_HOLDING_REGISTERS:
                if (data_length >= 1) {
                    uint8_t byte_count = data[0];
                    printf("Register values: ");
                    for (uint16_t i = 0; i < byte_count / 2; i++) {
                        uint16_t value = (data[1 + i * 2] << 8) | data[2 + i * 2];
                        printf("%04X ", value);
                    }
                    printf("\n");
                }
                break;
                
            default:
                break;
        }
    }
    
    void onExceptionReceived(FunctionCode function_code, ExceptionCode exception_code) override {
        printf("Exception received: Function 0x%02X, Code 0x%02X\n",
               static_cast<uint8_t>(function_code), static_cast<uint8_t>(exception_code));
    }
    
    void onTimeout(FunctionCode function_code) override {
        printf("Timeout for function 0x%02X\n", static_cast<uint8_t>(function_code));
    }
};

int main1() {
    // 创建串口 (RTU模式)
    BufferedSerial serial(PA_9, PA_10, 9600);
    
    // 创建RTU传输层
    RTUTransport rtu_transport(&serial, 9600, 8, SerialBase::None, 1, 1);
    
    // 创建客户端回调
    MyClientCallbacks callbacks;
    
    // 创建MODBUS客户端
    Client client(&rtu_transport, &callbacks, 1000);
    
    // 初始化客户端
    if (!client.init()) {
        printf("Failed to initialize MODBUS client\n");
        return -1;
    }
    
    printf("MODBUS Client started\n");
    
    while (true) {
        // 读取保持寄存器
        if (client.readHoldingRegisters(0, 10)) {
            printf("Read holding registers successful\n");
        }
        
        // 写入单个寄存器
        static uint16_t value = 0;
        if (client.writeSingleRegister(0, value++)) {
            printf("Write single register successful\n");
        }
        
        ThisThread::sleep_for(1000ms);
    }
    
    return 0;
}