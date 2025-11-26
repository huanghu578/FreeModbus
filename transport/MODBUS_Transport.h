#ifndef MODBUS_TRANSPORT_H
#define MODBUS_TRANSPORT_H
#include "nanoMODBUS.h"
namespace nanoMODBUS {
/**
 * @brief MODBUS传输层抽象基类
 */
class Transport {
protected:
    Mode mode_;
    uint8_t slave_address_;
    
public:
    Transport(Mode mode, uint8_t slave_address = 1) 
        : mode_(mode), slave_address_(slave_address) {}
    
    virtual ~Transport() = default;
    
    /**
     * @brief 初始化传输层
     * @return 成功返回true，失败返回false
     */
    virtual bool init() = 0;
    
    /**
     * @brief 发送数据
     * @param data 要发送的数据
     * @param length 数据长度
     * @return 成功发送的字节数
     */
    virtual int send(const uint8_t* data, uint16_t length) = 0;
    
    /**
     * @brief 接收数据
     * @param buffer 接收缓冲区
     * @param max_length 缓冲区最大长度
     * @param timeout_ms 超时时间(毫秒)
     * @return 实际接收的字节数
     */
    virtual int receive(uint8_t* buffer, uint16_t max_length, uint32_t timeout_ms) = 0;
    
    /**
     * @brief 编码PDU为ADU
     * @param pdu PDU数据
     * @param adu 输出的ADU缓冲区
     * @param max_adu_length ADU缓冲区最大长度
     * @return 编码后的ADU长度
     */
    virtual uint16_t encodePDU(const PDU& pdu, uint8_t* adu, uint16_t max_adu_length) = 0;
    
    /**
     * @brief 解码ADU为PDU
     * @param adu ADU数据
     * @param adu_length ADU长度
     * @param pdu 输出的PDU
     * @return 成功返回true，失败返回false
     */
    virtual bool decodePDU(const uint8_t* adu, uint16_t adu_length, PDU& pdu) = 0;
    
    /**
     * @brief 设置从站地址
     * @param address 从站地址
     */
    virtual void setSlaveAddress(uint8_t address) {
        slave_address_ = address;
    }
    
    /**
     * @brief 获取从站地址
     * @return 从站地址
     */
    virtual uint8_t getSlaveAddress() const {
        return slave_address_;
    }
    
    /**
     * @brief 获取传输模式
     * @return 传输模式
     */
    virtual Mode getMode() const {
        return mode_;
    }
};

} // namespace nanoMODBUS

#endif // MODBUS_TRANSPORT_H