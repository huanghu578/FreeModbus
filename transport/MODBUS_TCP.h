#ifndef MODBUS_TCP_H
#define MODBUS_TCP_H

#include "MODBUS_Transport.h"
#include "platform/MODBUS_Platform.h"

namespace nanoMODBUS {

/**
 * @brief MODBUS TCP传输实现
 */
class TCPTransport : public Transport {
private:
    PlatformTCPSocket* socket_;
    bool is_connected_;
    uint16_t transaction_id_;
    
public:
    TCPTransport(PlatformTCPSocket* socket = nullptr, uint8_t slave_address = 1);
    virtual ~TCPTransport() = default;
    
    bool init() override;
    int send(const uint8_t* data, uint16_t length) override;
    int receive(uint8_t* buffer, uint16_t max_length, uint32_t timeout_ms) override;
    uint16_t encodePDU(const PDU& pdu, uint8_t* adu, uint16_t max_adu_length) override;
    bool decodePDU(const uint8_t* adu, uint16_t adu_length, PDU& pdu) override;
    
    void setSocket(PlatformTCPSocket* socket) {
        socket_ = socket;
        is_connected_ = (socket_ != nullptr);
    }
    
    bool isConnected() const {
        return is_connected_;
    }
    
private:
    uint16_t generateTransactionID();
};

} // namespace nanoMODBUS

#endif // MODBUS_TCP_H