#ifndef MODBUS_SERVER_H
#define MODBUS_SERVER_H

#include "MODBUS_Device.h"
#include "nanoMODBUS.h"
namespace nanoMODBUS {

// 线圈和寄存器数量定义
const uint16_t MAX_COILS = 2000;
const uint16_t MAX_DISCRETE_INPUTS = 2000;
const uint16_t MAX_HOLDING_REGISTERS = 125;
const uint16_t MAX_INPUT_REGISTERS = 125;

/**
 * @brief MODBUS服务器回调接口
 */
class ServerCallbacks {
public:
    virtual ~ServerCallbacks() = default;
    
    // 线圈操作回调
    virtual bool onReadCoils(uint16_t start_address, uint16_t quantity, uint8_t* coil_states) = 0;
    virtual bool onWriteSingleCoil(uint16_t address, bool value) = 0;
    virtual bool onWriteMultipleCoils(uint16_t start_address, uint16_t quantity, const uint8_t* coil_states) = 0;
    
    // 离散输入操作回调
    virtual bool onReadDiscreteInputs(uint16_t start_address, uint16_t quantity, uint8_t* input_states) = 0;
    
    // 保持寄存器操作回调
    virtual bool onReadHoldingRegisters(uint16_t start_address, uint16_t quantity, uint16_t* register_values) = 0;
    virtual bool onWriteSingleRegister(uint16_t address, uint16_t value) = 0;
    virtual bool onWriteMultipleRegisters(uint16_t start_address, uint16_t quantity, const uint16_t* register_values) = 0;
    virtual bool onReadWriteMultipleRegisters(uint16_t read_start_address, uint16_t read_quantity,
                                             uint16_t write_start_address, uint16_t write_quantity,
                                             const uint16_t* write_values, uint16_t* read_values) = 0;
    
    // 输入寄存器操作回调
    virtual bool onReadInputRegisters(uint16_t start_address, uint16_t quantity, uint16_t* register_values) = 0;    
    // 异常回调
    virtual void onException(FunctionCode function_code, ExceptionCode exception_code) = 0;
};

/**
 * @brief MODBUS服务器实现
 */
class Server : public Device {
private:
    ServerCallbacks* callbacks_;
    uint8_t rx_buffer_[256];
    uint8_t tx_buffer_[256];
    
public:
    Server(Transport* transport, ServerCallbacks* callbacks);
    virtual ~Server() = default;
    
    bool processRequest(uint32_t timeout_ms = 100) override;
    
private:
    bool handleRequest(const PDU& request_pdu, PDU& response_pdu);
    bool validateAddressRange(uint16_t start_address, uint16_t quantity, uint16_t max_address);
    
    // 功能码处理函数
    bool handleReadCoils(const PDU& request, PDU& response);
    bool handleReadDiscreteInputs(const PDU& request, PDU& response);
    bool handleReadHoldingRegisters(const PDU& request, PDU& response);
    bool handleReadInputRegisters(const PDU& request, PDU& response);
    bool handleWriteSingleCoil(const PDU& request, PDU& response);
    bool handleWriteSingleRegister(const PDU& request, PDU& response);
    bool handleWriteMultipleCoils(const PDU& request, PDU& response);
    bool handleWriteMultipleRegisters(const PDU& request, PDU& response);
    bool handleReadWriteMultipleRegisters(const PDU& request, PDU& response);
    
    void buildExceptionResponse(const PDU& request, PDU& response, ExceptionCode exception_code);
};

} // namespace nanoMODBUS

#endif // MODBUS_SERVER_H