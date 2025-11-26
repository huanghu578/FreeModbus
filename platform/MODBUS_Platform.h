#ifndef MODBUS_PLATFORM_H
#define MODBUS_PLATFORM_H

#include "mbed.h"

namespace nanoMODBUS {

// 平台抽象类型定义
using PlatformSerial = BufferedSerial;
using PlatformTCPSocket = TCPSocket;

} // namespace nanoMODBUS

#endif // MODBUS_PLATFORM_H