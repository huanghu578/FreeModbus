#ifndef MODBUS_CORE_H
#define MODBUS_CORE_H

#include <cstdint>
#include <cstring>
#include "mbed.h"

namespace nanoMODBUS {



/**
 * @brief CRC16计算
 */
class CRC16 {
private:
    static const uint16_t crc16_table[256];
    
public:
    static uint16_t calculate(const uint8_t* data, uint16_t length) {
        uint16_t crc = 0xFFFF;
        
        for (uint16_t i = 0; i < length; i++) {
            uint8_t index = (crc ^ data[i]) & 0xFF;
            crc = (crc >> 8) ^ crc16_table[index];
        }
        
        return crc;
    }
    
    static bool verify(const uint8_t* data, uint16_t length, uint16_t received_crc) {
        return calculate(data, length) == received_crc;
    }
};

/**
 * @brief LRC计算 (用于ASCII模式)
 */
class LRC {
public:
    static uint8_t calculate(const uint8_t* data, uint16_t length) {
        uint8_t lrc = 0;
        
        for (uint16_t i = 0; i < length; i++) {
            lrc += data[i];
        }
        
        return (uint8_t)(-(int8_t)lrc);
    }
    
    static bool verify(const uint8_t* data, uint16_t length, uint8_t received_lrc) {
        return calculate(data, length) == received_lrc;
    }
};

} // namespace nanoMODBUS

#endif // MODBUS_CORE_H