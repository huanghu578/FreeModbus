#include "MODBUS_TCP.h"

namespace nanoMODBUS {

TCPTransport::TCPTransport(PlatformTCPSocket* socket, uint8_t slave_address)
    : Transport(Mode::TCP, slave_address),
      socket_(socket), is_connected_(false), transaction_id_(0) {
    if (socket_) {
        is_connected_ = true;
    }
}

bool TCPTransport::init() {
    // TCP传输不需要特殊初始化
    return (socket_ != nullptr);
}

int TCPTransport::send(const uint8_t* data, uint16_t length) {
    if (!socket_ || !is_connected_ || length == 0) {
        return 0;
    }
    
    nsapi_size_t bytes_sent = socket_->send(data, length);
    return (bytes_sent > 0) ? bytes_sent : 0;
}

int TCPTransport::receive(uint8_t* buffer, uint16_t max_length, uint32_t timeout_ms) {
    if (!socket_ || !is_connected_ || max_length == 0) {
        return 0;
    }
    
    // 设置socket超时
    socket_->set_timeout(timeout_ms);
    
    nsapi_size_t bytes_received = socket_->recv(buffer, max_length);
    return (bytes_received > 0) ? bytes_received : 0;
}

uint16_t TCPTransport::encodePDU(const PDU& pdu, uint8_t* adu, uint16_t max_adu_length) {
    // MODBUS TCP ADU格式: [MBAP头(7字节)] + [PDU]
    // MBAP头: 事务标识(2) + 协议标识(2) + 长度(2) + 单元标识(1)
    uint16_t pdu_length = 1 + pdu.data_length; // 功能码 + 数据
    
    if (max_adu_length < 7 + pdu_length) {
        return 0;
    }
    
    uint16_t adu_length = 0;
    
    // MBAP头 - 事务标识
    uint16_t transaction_id = generateTransactionID();
    adu[adu_length++] = (transaction_id >> 8) & 0xFF;
    adu[adu_length++] = transaction_id & 0xFF;
    
    // MBAP头 - 协议标识 (MODBUS协议固定为0)
    adu[adu_length++] = 0x00;
    adu[adu_length++] = 0x00;
    
    // MBAP头 - 长度 (包括单元标识和PDU)
    uint16_t length_field = 1 + pdu_length; // 单元标识 + PDU
    adu[adu_length++] = (length_field >> 8) & 0xFF;
    adu[adu_length++] = length_field & 0xFF;
    
    // MBAP头 - 单元标识 (从站地址)
    adu[adu_length++] = slave_address_;
    
    // PDU - 功能码
    adu[adu_length++] = static_cast<uint8_t>(pdu.function_code);
    
    // PDU - 数据
    if (pdu.data_length > 0) {
        memcpy(adu + adu_length, pdu.data, pdu.data_length);
        adu_length += pdu.data_length;
    }
    
    return adu_length;
}

bool TCPTransport::decodePDU(const uint8_t* adu, uint16_t adu_length, PDU& pdu) {
    // 检查最小长度
    if (adu_length < 8) { // MBAP头(7字节) + 至少1字节PDU
        return false;
    }
    
    // 检查协议标识
    if (adu[2] != 0x00 || adu[3] != 0x00) {
        return false; // 不是MODBUS协议
    }
    
    // 检查长度字段
    uint16_t length_field = (adu[4] << 8) | adu[5];
    if (length_field + 6 != adu_length) { // 长度字段不包括事务标识和协议标识
        return false;
    }
    
    // 检查单元标识 (从站地址)
    if (adu[6] != slave_address_ && adu[6] != 0) {
        return false;
    }
    
    // 提取PDU
    pdu.function_code = static_cast<FunctionCode>(adu[7]);
    pdu.data_length = adu_length - 8; // 减去MBAP头和功能码
    
    if (pdu.data_length > 0) {
        memcpy(pdu.data, adu + 8, pdu.data_length);
    }
    
    return true;
}

uint16_t TCPTransport::generateTransactionID() {
    transaction_id_ = (transaction_id_ + 1) & 0xFFFF;
    return transaction_id_;
}

} // namespace nanoMODBUS