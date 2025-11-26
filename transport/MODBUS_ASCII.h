#ifndef MODBUS_ASCII_H
#define MODBUS_ASCII_H

#include "MODBUS_Transport.h"
#include "platform/MODBUS_Platform.h"

namespace nanoMODBUS {

/**
 * @brief MODBUS ASCII传输实现
 */
class ASCIITransport : public Transport {
private:
    PlatformSerial* serial_;
    uint32_t baudrate_;
    int data_bits_;
    int stop_bits_;
    int parity_;
    
    // ASCII特殊字符
    static const uint8_t START_FRAME = 0x3A; // ':'
    static const uint8_t END_FRAME_MSB = 0x0D; // CR
    static const uint8_t END_FRAME_LSB = 0x0A; // LF
    
public:
    ASCIITransport(PlatformSerial* serial, uint32_t baudrate = 9600,
                   int data_bits = 7, int stop_bits = 1, int parity = SerialBase::Even,
                   uint8_t slave_address = 1);
    
    virtual ~ASCIITransport() = default;
    
    bool init() override;
    int send(const uint8_t* data, uint16_t length) override;
    int receive(uint8_t* buffer, uint16_t max_length, uint32_t timeout_ms) override;
    uint16_t encodePDU(const PDU& pdu, uint8_t* adu, uint16_t max_adu_length) override;
    bool decodePDU(const uint8_t* adu, uint16_t adu_length, PDU& pdu) override;
    
private:
    uint8_t hexToByte(uint8_t high_nibble, uint8_t low_nibble);
    void byteToHex(uint8_t byte, uint8_t& high_nibble, uint8_t& low_nibble);
    bool isHexCharacter(uint8_t c);
};

} // namespace nanoMODBUS

#endif // MODBUS_ASCII_H