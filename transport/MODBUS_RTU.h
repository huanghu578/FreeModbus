#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include "MODBUS_Transport.h"
#include "platform/MODBUS_Platform.h"

namespace nanoMODBUS {
#define BITS_PER_CHAR_FOR_RTU 11
/**
 * @brief MODBUS RTU传输实现
 */
class RTUTransport : public Transport {
private:
    PlatformSerial* serial_;
    uint32_t baudrate_;
    int data_bits_;
    int stop_bits_;
    int parity_;    
    // RTU定时参数
    //uint32_t char_time_us_;
    uint32_t frame_delay_us_;    
    // 缓冲区
    uint8_t tx_buffer_[256];
    uint8_t rx_buffer_[256];
    
public:
    RTUTransport(PlatformSerial* serial, uint32_t baudrate = 9600, 
                 int data_bits = 8, int stop_bits = 1, int parity = SerialBase::None,
                 uint8_t slave_address = 1);
    
    virtual ~RTUTransport() = default;
    
    bool init() override;
    int send(const uint8_t* data, uint16_t length) override;
    int receive(uint8_t* buffer, uint16_t max_length, uint32_t timeout_ms) override;
    uint16_t encodePDU(const PDU& pdu, uint8_t* adu, uint16_t max_adu_length) override;
    bool decodePDU(const uint8_t* adu, uint16_t adu_length, PDU& pdu) override;
    
private:
    void calculateTimings();
    bool waitForData(uint16_t expected_bytes, uint32_t timeout_ms);
    uint32_t calculateResponseTime(uint16_t pdu_length);
};

} // namespace nanoMODBUS

#endif // MODBUS_RTU_H