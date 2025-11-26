#include "nanoMODBUS.h"
#include "mbed.h"
#include "unity.h"
#include "CrcLrc.h"
#include "MODBUS_RTU.h"
#include "MODBUS_ASCII.h"
#include "MODBUS_TCP.h"
using namespace nanoMODBUS;

// 模拟串口类用于测试
class MockSerial : public BufferedSerial {
private:
    uint8_t tx_buffer[256];
    uint8_t rx_buffer[256];
    uint16_t tx_index;
    uint16_t rx_index;
    uint16_t rx_length;
    
public:
    //MockSerial() : tx_index(0), rx_index(0), rx_length(0) {}
    MockSerial() : BufferedSerial(NC, NC, 9600){
        tx_index=0; rx_index=0; rx_length=0;        
    }
    void set_rx_data(const uint8_t* data, uint16_t length) {
        memcpy(rx_buffer, data, length);
        rx_length = length;
        rx_index = 0;
    }
    
    ssize_t write(const void* buffer, size_t length) override {
        const uint8_t* data = static_cast<const uint8_t*>(buffer);
        memcpy(tx_buffer + tx_index, data, length);
        tx_index += length;
        return length;
    }
    
    ssize_t read(void* buffer, size_t length) override {
        if (rx_index >= rx_length) return 0;
        
        uint16_t bytes_to_read = (rx_length - rx_index) < length ? (rx_length - rx_index) : length;
        memcpy(buffer, rx_buffer + rx_index, bytes_to_read);
        rx_index += bytes_to_read;
        return bytes_to_read;
    }
    
    bool readable()  {
        return rx_index < rx_length;
    }
    
    const uint8_t* get_tx_data() const { return tx_buffer; }
    uint16_t get_tx_length() const { return tx_index; }
};

// CRC测试
void test_crc16() {
    uint8_t test_data[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x01};
    uint16_t crc = CRC16::calculate(test_data, sizeof(test_data));
    TEST_ASSERT_EQUAL_HEX16(0x840A, crc);
}

// LRC测试
void test_lrc() {
    uint8_t test_data[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x01};
    uint8_t lrc = LRC::calculate(test_data, sizeof(test_data));
    TEST_ASSERT_EQUAL_HEX8(0xF9, lrc);
}

// RTU编码解码测试
void test_rtu_encode_decode() {
    MockSerial serial;
    RTUTransport transport(&serial, 9600, 8, SerialBase::None, 1, 1);
    
    PDU request;
    request.function_code = FunctionCode::READ_HOLDING_REGISTERS;
    request.data[0] = 0x00; // 起始地址高字节
    request.data[1] = 0x00; // 起始地址低字节
    request.data[2] = 0x00; // 数量高字节
    request.data[3] = 0x01; // 数量低字节
    request.data_length = 4;
    
    uint8_t adu[256];
    uint16_t adu_length = transport.encodePDU(request, adu, sizeof(adu));
    TEST_ASSERT_TRUE(adu_length > 0);
    
    // 验证编码结果
    TEST_ASSERT_EQUAL(1, adu[0]); // 从站地址
    TEST_ASSERT_EQUAL(0x03, adu[1]); // 功能码
    
    PDU decoded_pdu;
    bool success = transport.decodePDU(adu, adu_length, decoded_pdu);
    TEST_ASSERT_TRUE(success);
    TEST_ASSERT_EQUAL(request.function_code, decoded_pdu.function_code);
    TEST_ASSERT_EQUAL(request.data_length, decoded_pdu.data_length);
}

// ASCII编码解码测试
void test_ascii_encode_decode() {
    MockSerial serial;
    ASCIITransport transport(&serial, 9600, 7, SerialBase::Even, 1, 1);
    
    PDU request;
    request.function_code = FunctionCode::READ_HOLDING_REGISTERS;
    request.data[0] = 0x00;
    request.data[1] = 0x00;
    request.data[2] = 0x00;
    request.data[3] = 0x01;
    request.data_length = 4;
    
    uint8_t adu[256];
    uint16_t adu_length = transport.encodePDU(request, adu, sizeof(adu));
    TEST_ASSERT_TRUE(adu_length > 0);
    
    // 验证ASCII帧格式
    TEST_ASSERT_EQUAL(':', adu[0]); // 起始字符
    TEST_ASSERT_EQUAL('\r', adu[adu_length - 2]); // CR
    TEST_ASSERT_EQUAL('\n', adu[adu_length - 1]); // LF
    
    PDU decoded_pdu;
    bool success = transport.decodePDU(adu, adu_length, decoded_pdu);
    TEST_ASSERT_TRUE(success);
    TEST_ASSERT_EQUAL(request.function_code, decoded_pdu.function_code);
}

int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_crc16);
    RUN_TEST(test_lrc);
    RUN_TEST(test_rtu_encode_decode);
    RUN_TEST(test_ascii_encode_decode);
    
    UNITY_END();
    
    return 0;
}