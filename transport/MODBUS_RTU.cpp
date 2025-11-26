#include "MODBUS_RTU.h"
#include "CrcLrc.h"
namespace nanoMODBUS {

RTUTransport::RTUTransport(PlatformSerial* serial, uint32_t baudrate, 
                           int data_bits, int stop_bits, int parity,
                           uint8_t slave_address)
    : Transport(Mode::RTU, slave_address), 
      serial_(serial), baudrate_(baudrate),
      data_bits_(data_bits), stop_bits_(stop_bits), parity_(parity),
      char_time_us_(0), frame_delay_us_(0) {
}

bool RTUTransport::init() {
    if (!serial_) {
        return false;
    }    
    // 配置串口
    serial_->set_baud(baudrate_);
    serial_->set_format(data_bits_, (SerialBase::Parity)parity_, stop_bits_);    
    // 计算定时参数
    calculateTimings();    
    return true;
}
void RTUTransport::calculateTimings() {
    // 计算字符时间 (微秒)//TODO:是否需要根据波特率进行计算？ok
    if (baudrate_<19200){
        //uint32_t bits_per_char = 11;//data_bits_ + stop_bits_ + ((parity_ != SerialBase::None) ? 1 : 0);
        char_time_us_ = (1000000 * BITS_PER_CHAR_FOR_RTU) / baudrate_;
        frame_delay_us_ = char_time_us_ * 35 / 10; // 3.5字符时间
    }else{
        char_time_us_ = 750;
        frame_delay_us_ = 1750;
    }    
}
int RTUTransport::send(const uint8_t* data, uint16_t length) {
    if (!serial_ || length == 0) {
        return 0;
    }    
    int bytes_sent = serial_->write(data, length);
    serial_->sync(); // 确保数据发送完成    
    return bytes_sent;
}

int RTUTransport::receive(uint8_t* buffer, uint16_t max_length, uint32_t timeout_ms) {
    if (!serial_ || max_length == 0) {
        return 0;
    }
    
    Timer timeout_timer;
    timeout_timer.start();
    
    uint16_t bytes_received = 0;
    uint32_t last_char_time = 0;
    
    while (timeout_timer.elapsed_time().count() < timeout_ms) {
        if (serial_->readable()) {
            int byte_read = serial_->read(buffer + bytes_received, 1);
            if (byte_read > 0) {
                bytes_received++;
                last_char_time = timeout_timer.elapsed_time().count();
                
                // 检查是否达到最大长度
                if (bytes_received >= max_length) {
                    break;
                }
            }
        } else {
            // 如果没有数据可读，检查是否已经收到数据并且超过了帧间隔
            if (bytes_received > 0 && 
                (timeout_timer.elapsed_time().count() - last_char_time) >= (frame_delay_us_ / 1000)) {
                break; // 帧接收完成
            }
            
            // 短暂延迟以避免忙等待
            ThisThread::sleep_for(1ms);
        }
    }
    
    return bytes_received;
}

uint16_t RTUTransport::encodePDU(const PDU& pdu, uint8_t* adu, uint16_t max_adu_length) {
    if (max_adu_length < pdu.data_length + 4) { // 地址 + PDU + CRC
        return 0;
    }
    
    uint16_t adu_length = 0;
    
    // 从站地址
    adu[adu_length++] = slave_address_;
    
    // 功能码
    adu[adu_length++] = static_cast<uint8_t>(pdu.function_code);
    
    // 数据
    memcpy(adu + adu_length, pdu.data, pdu.data_length);
    adu_length += pdu.data_length;
    
    // CRC
    uint16_t crc = CRC16::calculate(adu, adu_length);
    adu[adu_length++] = crc & 0xFF;
    adu[adu_length++] = (crc >> 8) & 0xFF;
    
    return adu_length;
}

bool RTUTransport::decodePDU(const uint8_t* adu, uint16_t adu_length, PDU& pdu) {
    // 检查最小长度
    if (adu_length < 4) { // 地址 + 功能码 + 至少2字节CRC
        return false;
    }
    
    // 验证CRC
    uint16_t received_crc = (adu[adu_length - 1] << 8) | adu[adu_length - 2];
    if (!CRC16::verify(adu, adu_length - 2, received_crc)) {
        return false;
    }
    
    // 检查从站地址
    if (adu[0] != slave_address_ && adu[0] != 0) { // 地址0为广播
        return false;
    }
    
    // 提取PDU
    pdu.function_code = static_cast<FunctionCode>(adu[1]);
    pdu.data_length = adu_length - 4; // 减去地址、功能码和CRC
    
    if (pdu.data_length > 0) {
        memcpy(pdu.data, adu + 2, pdu.data_length);
    }
    
    return true;
}

bool RTUTransport::waitForData(uint16_t expected_bytes, uint32_t timeout_ms) {
    Timer timeout_timer;
    timeout_timer.start();
    
    while (timeout_timer.elapsed_time().count() < timeout_ms) {
        if (serial_->readable() >= expected_bytes) {
            return true;
        }
        ThisThread::sleep_for(1ms);
    }
    
    return false;
}

uint32_t RTUTransport::calculateResponseTime(uint16_t pdu_length) {
    // 响应时间 = 字符时间 * 字符数 + 处理延迟
    uint16_t total_chars = pdu_length + 4; // 包括地址、功能码、数据和CRC
    return (char_time_us_ * total_chars) / 1000 + 10; // 转换为毫秒并添加处理延迟
}

} // namespace nanoMODBUS