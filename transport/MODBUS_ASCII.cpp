#include "MODBUS_ASCII.h"
#include "CrcLrc.h"
namespace nanoMODBUS {

ASCIITransport::ASCIITransport(PlatformSerial* serial, uint32_t baudrate,
                               int data_bits, int stop_bits, int parity,
                               uint8_t slave_address)
    : Transport(Mode::ASCII, slave_address),
      serial_(serial), baudrate_(baudrate),
      data_bits_(data_bits), stop_bits_(stop_bits), parity_(parity) {
}

bool ASCIITransport::init() {
    if (!serial_) {
        return false;
    }
    
    // 配置串口 (ASCII模式通常使用7数据位、偶校验)
    serial_->set_baud(baudrate_);
    serial_->set_format(data_bits_, (SerialBase::Parity)parity_, stop_bits_);
    
    return true;
}

int ASCIITransport::send(const uint8_t* data, uint16_t length) {
    if (!serial_ || length == 0) {
        return 0;
    }
    
    int bytes_sent = serial_->write(data, length);
    serial_->sync();
    
    return bytes_sent;
}

int ASCIITransport::receive(uint8_t* buffer, uint16_t max_length, uint32_t timeout_ms) {
    if (!serial_ || max_length == 0) {
        return 0;
    }
    
    Timer timeout_timer;
    timeout_timer.start();
    
    uint16_t bytes_received = 0;
    bool frame_started = false;
    
    while (timeout_timer.elapsed_time().count() < timeout_ms) {
        if (serial_->readable()) {
            uint8_t byte;
            int result = serial_->read(&byte, 1);
            
            if (result > 0) {
                if (!frame_started) {
                    // 等待帧开始字符
                    if (byte == START_FRAME) {
                        frame_started = true;
                        buffer[bytes_received++] = byte;
                    }
                } else {
                    // 接收帧数据
                    buffer[bytes_received++] = byte;
                    
                    // 检查帧结束
                    if (bytes_received >= 3 && 
                        buffer[bytes_received - 2] == END_FRAME_MSB &&
                        buffer[bytes_received - 1] == END_FRAME_LSB) {
                        break; // 完整帧接收完成
                    }
                    
                    // 检查缓冲区溢出
                    if (bytes_received >= max_length) {
                        break;
                    }
                }
            }
        } else {
            ThisThread::sleep_for(1ms);
        }
    }
    
    return bytes_received;
}

uint16_t ASCIITransport::encodePDU(const PDU& pdu, uint8_t* adu, uint16_t max_adu_length) {
    // ASCII帧格式: :[地址][PDU][LRC]CRLF
    // 每个字节编码为2个十六进制字符
    uint16_t raw_data_length = 1 + 1 + pdu.data_length; // 地址 + 功能码 + 数据
    uint16_t ascii_length = 1 + (raw_data_length * 2) + 2 + 2; // : + 数据*2 + LRC*2 + CRLF
    
    if (max_adu_length < ascii_length) {
        return 0;
    }
    
    uint16_t adu_index = 0;
    
    // 帧开始
    adu[adu_index++] = START_FRAME;
    
    // 准备原始数据
    uint8_t raw_data[256];
    uint16_t raw_index = 0;
    
    raw_data[raw_index++] = slave_address_;
    raw_data[raw_index++] = static_cast<uint8_t>(pdu.function_code);
    memcpy(raw_data + raw_index, pdu.data, pdu.data_length);
    raw_index += pdu.data_length;
    
    // 计算LRC
    uint8_t lrc = LRC::calculate(raw_data, raw_index);
    
    // 编码为ASCII
    for (uint16_t i = 0; i < raw_index; i++) {
        uint8_t high_nibble, low_nibble;
        byteToHex(raw_data[i], high_nibble, low_nibble);
        adu[adu_index++] = high_nibble;
        adu[adu_index++] = low_nibble;
    }
    
    // 编码LRC
    byteToHex(lrc, adu[adu_index], adu[adu_index + 1]);
    adu_index += 2;
    
    // 帧结束
    adu[adu_index++] = END_FRAME_MSB;
    adu[adu_index++] = END_FRAME_LSB;
    
    return adu_index;
}

bool ASCIITransport::decodePDU(const uint8_t* adu, uint16_t adu_length, PDU& pdu) {
    // 检查最小长度和帧格式
    if (adu_length < 9 || // : + 地址(2) + 功能码(2) + 最小数据(0) + LRC(2) + CRLF
        adu[0] != START_FRAME ||
        adu[adu_length - 2] != END_FRAME_MSB ||
        adu[adu_length - 1] != END_FRAME_LSB) {
        return false;
    }
    
    // 计算原始数据长度 (去掉:和CRLF，每2个ASCII字符对应1个字节)
    uint16_t ascii_data_length = adu_length - 1 - 2; // 去掉:和CRLF
    if (ascii_data_length % 2 != 0) {
        return false; // ASCII数据长度必须是偶数
    }
    
    uint16_t raw_data_length = ascii_data_length / 2;
    
    // 解码ASCII数据
    uint8_t raw_data[256];
    uint16_t raw_index = 0;
    
    for (uint16_t i = 1; i < adu_length - 2; i += 2) {
        if (!isHexCharacter(adu[i]) || !isHexCharacter(adu[i + 1])) {
            return false;
        }
        raw_data[raw_index++] = hexToByte(adu[i], adu[i + 1]);
    }
    
    // 验证LRC (最后2个ASCII字符是LRC)
    uint8_t received_lrc = raw_data[raw_index - 1];
    if (!LRC::verify(raw_data, raw_index - 1, received_lrc)) {
        return false;
    }
    
    // 检查从站地址
    if (raw_data[0] != slave_address_ && raw_data[0] != 0) {
        return false;
    }
    
    // 提取PDU
    pdu.function_code = static_cast<FunctionCode>(raw_data[1]);
    pdu.data_length = raw_index - 3; // 减去地址、功能码和LRC
    
    if (pdu.data_length > 0) {
        memcpy(pdu.data, raw_data + 2, pdu.data_length);
    }
    
    return true;
}

uint8_t ASCIITransport::hexToByte(uint8_t high_nibble, uint8_t low_nibble) {
    uint8_t value = 0;
    
    if (high_nibble >= '0' && high_nibble <= '9') {
        value = (high_nibble - '0') << 4;
    } else if (high_nibble >= 'A' && high_nibble <= 'F') {
        value = (high_nibble - 'A' + 10) << 4;
    } else if (high_nibble >= 'a' && high_nibble <= 'f') {
        value = (high_nibble - 'a' + 10) << 4;
    }
    
    if (low_nibble >= '0' && low_nibble <= '9') {
        value |= (low_nibble - '0');
    } else if (low_nibble >= 'A' && low_nibble <= 'F') {
        value |= (low_nibble - 'A' + 10);
    } else if (low_nibble >= 'a' && low_nibble <= 'f') {
        value |= (low_nibble - 'a' + 10);
    }
    
    return value;
}

void ASCIITransport::byteToHex(uint8_t byte, uint8_t& high_nibble, uint8_t& low_nibble) {
    static const char hex_chars[] = "0123456789ABCDEF";
    
    high_nibble = hex_chars[(byte >> 4) & 0x0F];
    low_nibble = hex_chars[byte & 0x0F];
}

bool ASCIITransport::isHexCharacter(uint8_t c) {
    return (c >= '0' && c <= '9') || 
           (c >= 'A' && c <= 'F') || 
           (c >= 'a' && c <= 'f');
}

} // namespace nanoMODBUS