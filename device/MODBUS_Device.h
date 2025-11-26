#ifndef MODBUS_DEVICE_H
#define MODBUS_DEVICE_H
#include "nanoMODBUS.h"
#include "../transport/MODBUS_Transport.h"

namespace nanoMODBUS {

/**
 * @brief MODBUS设备基类
 */
class Device {
protected:
    Transport* transport_;
    DeviceType device_type_;
    
public:
    Device(DeviceType type, Transport* transport) 
        : device_type_(type), transport_(transport) {}
    
    virtual ~Device() = default;
    
    /**
     * @brief 初始化设备
     * @return 成功返回true，失败返回false
     */
    virtual bool init() {
        return transport_ && transport_->init();
    }
    
    /**
     * @brief 处理请求 (服务器用)
     * @param timeout_ms 超时时间
     * @return 是否成功处理
     */
    virtual bool processRequest(uint32_t timeout_ms = 100) {
        return false;
    }
    
    /**
     * @brief 设置传输层
     * @param transport 传输层实例
     */
    virtual void setTransport(Transport* transport) {
        transport_ = transport;
    }
    
    /**
     * @brief 获取设备类型
     * @return 设备类型
     */
    virtual DeviceType getDeviceType() const {
        return device_type_;
    }
};

} // namespace nanoMODBUS

#endif // MODBUS_DEVICE_H