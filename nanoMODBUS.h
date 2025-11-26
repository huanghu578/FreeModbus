#ifndef NANO_MODBUS_H
#define NANO_MODBUS_H
#include <cstdint>
#include <cstring>

#define NANO_MODBUS_VERSION_MAJOR 1
#define NANO_MODBUS_VERSION_MINOR 0
#define NANO_MODBUS_VERSION_PATCH 0

namespace nanoMODBUS {
/**
 * @brief MODBUS功能码
 */
enum class FunctionCode : uint8_t {
    READ_COILS = 0x01,
    READ_DISCRETE_INPUTS = 0x02,
    READ_HOLDING_REGISTERS = 0x03,
    READ_INPUT_REGISTERS = 0x04,
    WRITE_SINGLE_COIL = 0x05,
    WRITE_SINGLE_REGISTER = 0x06,
    WRITE_MULTIPLE_COILS = 0x0F,
    WRITE_MULTIPLE_REGISTERS = 0x10,
    READ_WRITE_MULTIPLE_REGISTERS = 0x17,
    MASK_WRITE_REGISTER = 0x16,
    READ_FIFO_QUEUE = 0x18
};
/**
 * @brief MODBUS异常代码
 */
enum class ExceptionCode : uint8_t {
    NO_ERROR = 0x00,
    ILLEGAL_FUNCTION = 0x01,
    ILLEGAL_DATA_ADDRESS = 0x02,
    ILLEGAL_DATA_VALUE = 0x03,
    SERVER_DEVICE_FAILURE = 0x04,
    ACKNOWLEDGE = 0x05,
    SERVER_DEVICE_BUSY = 0x06,
    MEMORY_PARITY_ERROR = 0x08,
    GATEWAY_PATH_UNAVAILABLE = 0x0A,
    GATEWAY_TARGET_FAILED = 0x0B
};
/**
 * @brief MODBUS传输模式
 */
enum class Mode: uint8_t {
    RTU,
    ASCII,
    TCP
};
/**
 * @brief MODBUS设备类型
 */
enum class DeviceType: uint8_t {
    SERVER,
    CLIENT
};
/**
 * @brief MODBUS PDU (协议数据单元)
 */
struct PDU {
    FunctionCode function_code;
    uint8_t data[253]; // 最大PDU长度 - 功能码
    uint8_t data_length;    
    PDU() : function_code(FunctionCode::READ_COILS), data_length(0) {
        memset(data, 0, sizeof(data));
    }
};
/**
 * @brief MODBUS地址范围
 */
struct AddressRange {
    uint16_t start_address;
    uint16_t quantity;    
    AddressRange(uint16_t start = 0, uint16_t count = 0) 
        : start_address(start), quantity(count) {}
};

} // namespace nanoMODBUS

#endif // NANO_MODBUS_H