#ifndef MODBUS_CLIENT_H
#define MODBUS_CLIENT_H

#include "MODBUS_Device.h"

namespace nanoMODBUS {

/**
 * @brief MODBUS客户端回调接口
 */
class ClientCallbacks {
public:
    virtual ~ClientCallbacks() = default;
    
    virtual void onResponseReceived(FunctionCode function_code, const uint8_t* data, uint16_t data_length) = 0;
    virtual void onExceptionReceived(FunctionCode function_code, ExceptionCode exception_code) = 0;
    virtual void onTimeout(FunctionCode function_code) = 0;
};

/**
 * @brief MODBUS客户端实现
 */
class Client : public Device {
private:
    ClientCallbacks* callbacks_;
    uint8_t tx_buffer_[256];
    uint8_t rx_buffer_[256];
    uint32_t response_timeout_ms_;
    
public:
    Client(Transport* transport, ClientCallbacks* callbacks, uint32_t response_timeout_ms = 1000);
    virtual ~Client() = default;
    
    // 读取操作
    bool readCoils(uint16_t start_address, uint16_t quantity);
    bool readDiscreteInputs(uint16_t start_address, uint16_t quantity);
    bool readHoldingRegisters(uint16_t start_address, uint16_t quantity);
    bool readInputRegisters(uint16_t start_address, uint16_t quantity);
    
    // 写入操作
    bool writeSingleCoil(uint16_t address, bool value);
    bool writeSingleRegister(uint16_t address, uint16_t value);
    bool writeMultipleCoils(uint16_t start_address, uint16_t quantity, const uint8_t* coil_states);
    bool writeMultipleRegisters(uint16_t start_address, uint16_t quantity, const uint16_t* register_values);
    bool readWriteMultipleRegisters(uint16_t read_start_address, uint16_t read_quantity,
                                   uint16_t write_start_address, uint16_t write_quantity,
                                   const uint16_t* write_values);
    
    // 设置响应超时时间
    void setResponseTimeout(uint32_t timeout_ms) {
        response_timeout_ms_ = timeout_ms;
    }
    
    uint32_t getResponseTimeout() const {
        return response_timeout_ms_;
    }
    
private:
    bool sendRequest(const PDU& request_pdu);
    bool waitForResponse(PDU& response_pdu, FunctionCode expected_function_code);
};

} // namespace nanoMODBUS

#endif // MODBUS_CLIENT_H