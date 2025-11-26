#include "MODBUS_Server.h"

namespace nanoMODBUS {

Server::Server(Transport* transport, ServerCallbacks* callbacks)
    : Device(DeviceType::SERVER, transport), callbacks_(callbacks) {
}

bool Server::processRequest(uint32_t timeout_ms) {
    if (!transport_ || !callbacks_) {
        return false;
    }
    
    // 接收请求
    int bytes_received = transport_->receive(rx_buffer_, sizeof(rx_buffer_), timeout_ms);
    if (bytes_received <= 0) {
        return false;
    }
    
    // 解码ADU
    PDU request_pdu;
    if (!transport_->decodePDU(rx_buffer_, bytes_received, request_pdu)) {
        return false;
    }
    
    // 处理请求并生成响应
    PDU response_pdu;
    if (!handleRequest(request_pdu, response_pdu)) {
        return false;
    }
    
    // 编码并发送响应
    uint16_t adu_length = transport_->encodePDU(response_pdu, tx_buffer_, sizeof(tx_buffer_));
    if (adu_length == 0) {
        return false;
    }
    
    int bytes_sent = transport_->send(tx_buffer_, adu_length);
    return (bytes_sent == adu_length);
}

bool Server::handleRequest(const PDU& request_pdu, PDU& response_pdu) {
    bool success = false;
    
    switch (request_pdu.function_code) {
        case FunctionCode::READ_COILS:
            success = handleReadCoils(request_pdu, response_pdu);
            break;
            
        case FunctionCode::READ_DISCRETE_INPUTS:
            success = handleReadDiscreteInputs(request_pdu, response_pdu);
            break;
            
        case FunctionCode::READ_HOLDING_REGISTERS:
            success = handleReadHoldingRegisters(request_pdu, response_pdu);
            break;
            
        case FunctionCode::READ_INPUT_REGISTERS:
            success = handleReadInputRegisters(request_pdu, response_pdu);
            break;
            
        case FunctionCode::WRITE_SINGLE_COIL:
            success = handleWriteSingleCoil(request_pdu, response_pdu);
            break;
            
        case FunctionCode::WRITE_SINGLE_REGISTER:
            success = handleWriteSingleRegister(request_pdu, response_pdu);
            break;
            
        case FunctionCode::WRITE_MULTIPLE_COILS:
            success = handleWriteMultipleCoils(request_pdu, response_pdu);
            break;
            
        case FunctionCode::WRITE_MULTIPLE_REGISTERS:
            success = handleWriteMultipleRegisters(request_pdu, response_pdu);
            break;
            
        case FunctionCode::READ_WRITE_MULTIPLE_REGISTERS:
            success = handleReadWriteMultipleRegisters(request_pdu, response_pdu);
            break;
            
        default:
            // 不支持的功能码
            buildExceptionResponse(request_pdu, response_pdu, ExceptionCode::ILLEGAL_FUNCTION);
            callbacks_->onException(request_pdu.function_code, ExceptionCode::ILLEGAL_FUNCTION);
            return false;
    }
    
    return success;
}

bool Server::validateAddressRange(uint16_t start_address, uint16_t quantity, uint16_t max_address) {
    if (quantity == 0 || quantity > max_address) {
        return false;
    }
    
    if (start_address + quantity > max_address) {
        return false;
    }
    
    return true;
}

bool Server::handleReadCoils(const PDU& request, PDU& response) {
    if (request.data_length != 4) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t start_address = (request.data[0] << 8) | request.data[1];
    uint16_t quantity = (request.data[2] << 8) | request.data[3];
    
    if (!validateAddressRange(start_address, quantity, MAX_COILS)) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    uint8_t coil_states[256];
    if (!callbacks_->onReadCoils(start_address, quantity, coil_states)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应
    response.function_code = request.function_code;
    uint16_t byte_count = (quantity + 7) / 8;
    response.data[0] = byte_count;
    memcpy(response.data + 1, coil_states, byte_count);
    response.data_length = 1 + byte_count;
    
    return true;
}

bool Server::handleReadDiscreteInputs(const PDU& request, PDU& response) {
    if (request.data_length != 4) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t start_address = (request.data[0] << 8) | request.data[1];
    uint16_t quantity = (request.data[2] << 8) | request.data[3];
    
    if (!validateAddressRange(start_address, quantity, MAX_DISCRETE_INPUTS)) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    uint8_t input_states[256];
    if (!callbacks_->onReadDiscreteInputs(start_address, quantity, input_states)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应
    response.function_code = request.function_code;
    uint16_t byte_count = (quantity + 7) / 8;
    response.data[0] = byte_count;
    memcpy(response.data + 1, input_states, byte_count);
    response.data_length = 1 + byte_count;
    
    return true;
}

bool Server::handleReadHoldingRegisters(const PDU& request, PDU& response) {
    if (request.data_length != 4) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t start_address = (request.data[0] << 8) | request.data[1];
    uint16_t quantity = (request.data[2] << 8) | request.data[3];
    
    if (!validateAddressRange(start_address, quantity, MAX_HOLDING_REGISTERS)) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    uint16_t register_values[125];
    if (!callbacks_->onReadHoldingRegisters(start_address, quantity, register_values)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应
    response.function_code = request.function_code;
    response.data[0] = quantity * 2; // 字节数
    for (uint16_t i = 0; i < quantity; i++) {
        response.data[1 + i * 2] = (register_values[i] >> 8) & 0xFF;
        response.data[2 + i * 2] = register_values[i] & 0xFF;
    }
    response.data_length = 1 + quantity * 2;
    
    return true;
}

bool Server::handleReadInputRegisters(const PDU& request, PDU& response) {
    // 实现与保持寄存器类似
    if (request.data_length != 4) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t start_address = (request.data[0] << 8) | request.data[1];
    uint16_t quantity = (request.data[2] << 8) | request.data[3];
    
    if (!validateAddressRange(start_address, quantity, MAX_INPUT_REGISTERS)) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    uint16_t register_values[125];
    if (!callbacks_->onReadInputRegisters(start_address, quantity, register_values)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应
    response.function_code = request.function_code;
    response.data[0] = quantity * 2; // 字节数
    for (uint16_t i = 0; i < quantity; i++) {
        response.data[1 + i * 2] = (register_values[i] >> 8) & 0xFF;
        response.data[2 + i * 2] = register_values[i] & 0xFF;
    }
    response.data_length = 1 + quantity * 2;
    
    return true;
}

bool Server::handleWriteSingleCoil(const PDU& request, PDU& response) {
    if (request.data_length != 4) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t address = (request.data[0] << 8) | request.data[1];
    uint16_t value = (request.data[2] << 8) | request.data[3];
    bool coil_value = (value == 0xFF00);
    
    if (value != 0x0000 && value != 0xFF00) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    if (address >= MAX_COILS) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    if (!callbacks_->onWriteSingleCoil(address, coil_value)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应 (回显请求数据)
    response.function_code = request.function_code;
    memcpy(response.data, request.data, 4);
    response.data_length = 4;
    
    return true;
}

bool Server::handleWriteSingleRegister(const PDU& request, PDU& response) {
    if (request.data_length != 4) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t address = (request.data[0] << 8) | request.data[1];
    uint16_t value = (request.data[2] << 8) | request.data[3];
    
    if (address >= MAX_HOLDING_REGISTERS) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    if (!callbacks_->onWriteSingleRegister(address, value)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应 (回显请求数据)
    response.function_code = request.function_code;
    memcpy(response.data, request.data, 4);
    response.data_length = 4;
    
    return true;
}

bool Server::handleWriteMultipleCoils(const PDU& request, PDU& response) {
    if (request.data_length < 5) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t start_address = (request.data[0] << 8) | request.data[1];
    uint16_t quantity = (request.data[2] << 8) | request.data[3];
    uint8_t byte_count = request.data[4];
    const uint8_t* coil_states = request.data + 5;
    
    if (byte_count != ((quantity + 7) / 8) || request.data_length != 5 + byte_count) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    if (!validateAddressRange(start_address, quantity, MAX_COILS)) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    if (!callbacks_->onWriteMultipleCoils(start_address, quantity, coil_states)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应
    response.function_code = request.function_code;
    memcpy(response.data, request.data, 4); // 回显地址和数量
    response.data_length = 4;
    
    return true;
}

bool Server::handleWriteMultipleRegisters(const PDU& request, PDU& response) {
    if (request.data_length < 5) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t start_address = (request.data[0] << 8) | request.data[1];
    uint16_t quantity = (request.data[2] << 8) | request.data[3];
    uint8_t byte_count = request.data[4];
    const uint8_t* register_data = request.data + 5;
    
    if (byte_count != quantity * 2 || request.data_length != 5 + byte_count) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    if (!validateAddressRange(start_address, quantity, MAX_HOLDING_REGISTERS)) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    // 转换字节数据为寄存器值
    uint16_t register_values[125];
    for (uint16_t i = 0; i < quantity; i++) {
        register_values[i] = (register_data[i * 2] << 8) | register_data[i * 2 + 1];
    }
    
    if (!callbacks_->onWriteMultipleRegisters(start_address, quantity, register_values)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应
    response.function_code = request.function_code;
    memcpy(response.data, request.data, 4); // 回显地址和数量
    response.data_length = 4;
    
    return true;
}

bool Server::handleReadWriteMultipleRegisters(const PDU& request, PDU& response) {
    if (request.data_length < 9) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    uint16_t read_start_address = (request.data[0] << 8) | request.data[1];
    uint16_t read_quantity = (request.data[2] << 8) | request.data[3];
    uint16_t write_start_address = (request.data[4] << 8) | request.data[5];
    uint16_t write_quantity = (request.data[6] << 8) | request.data[7];
    uint8_t write_byte_count = request.data[8];
    const uint8_t* write_data = request.data + 9;
    
    if (write_byte_count != write_quantity * 2 || request.data_length != 9 + write_byte_count) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_VALUE);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_VALUE);
        return false;
    }
    
    if (!validateAddressRange(read_start_address, read_quantity, MAX_HOLDING_REGISTERS) ||
        !validateAddressRange(write_start_address, write_quantity, MAX_HOLDING_REGISTERS)) {
        buildExceptionResponse(request, response, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        callbacks_->onException(request.function_code, ExceptionCode::ILLEGAL_DATA_ADDRESS);
        return false;
    }
    
    // 转换写入数据为寄存器值
    uint16_t write_values[125];
    for (uint16_t i = 0; i < write_quantity; i++) {
        write_values[i] = (write_data[i * 2] << 8) | write_data[i * 2 + 1];
    }
    
    uint16_t read_values[125];
    if (!callbacks_->onReadWriteMultipleRegisters(read_start_address, read_quantity,
                                                 write_start_address, write_quantity,
                                                 write_values, read_values)) {
        buildExceptionResponse(request, response, ExceptionCode::SERVER_DEVICE_FAILURE);
        callbacks_->onException(request.function_code, ExceptionCode::SERVER_DEVICE_FAILURE);
        return false;
    }
    
    // 构建响应
    response.function_code = request.function_code;
    response.data[0] = read_quantity * 2; // 字节数
    for (uint16_t i = 0; i < read_quantity; i++) {
        response.data[1 + i * 2] = (read_values[i] >> 8) & 0xFF;
        response.data[2 + i * 2] = read_values[i] & 0xFF;
    }
    response.data_length = 1 + read_quantity * 2;
    
    return true;
}

void Server::buildExceptionResponse(const PDU& request, PDU& response, ExceptionCode exception_code) {
    response.function_code = static_cast<FunctionCode>(static_cast<uint8_t>(request.function_code) | 0x80);
    response.data[0] = static_cast<uint8_t>(exception_code);
    response.data_length = 1;
}

} // namespace nanoMODBUS