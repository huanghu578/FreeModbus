#include "MODBUS_Client.h"

namespace nanoMODBUS {

Client::Client(Transport* transport, ClientCallbacks* callbacks, uint32_t response_timeout_ms)
    : Device(DeviceType::CLIENT, transport), callbacks_(callbacks), response_timeout_ms_(response_timeout_ms) {
}

bool Client::readCoils(uint16_t start_address, uint16_t quantity) {
    if (!transport_ || quantity == 0 || quantity > 2000) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::READ_COILS;
    request.data[0] = (start_address >> 8) & 0xFF;
    request.data[1] = start_address & 0xFF;
    request.data[2] = (quantity >> 8) & 0xFF;
    request.data[3] = quantity & 0xFF;
    request.data_length = 4;
    
    return sendRequest(request);
}

bool Client::readDiscreteInputs(uint16_t start_address, uint16_t quantity) {
    if (!transport_ || quantity == 0 || quantity > 2000) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::READ_DISCRETE_INPUTS;
    request.data[0] = (start_address >> 8) & 0xFF;
    request.data[1] = start_address & 0xFF;
    request.data[2] = (quantity >> 8) & 0xFF;
    request.data[3] = quantity & 0xFF;
    request.data_length = 4;
    
    return sendRequest(request);
}

bool Client::readHoldingRegisters(uint16_t start_address, uint16_t quantity) {
    if (!transport_ || quantity == 0 || quantity > 125) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::READ_HOLDING_REGISTERS;
    request.data[0] = (start_address >> 8) & 0xFF;
    request.data[1] = start_address & 0xFF;
    request.data[2] = (quantity >> 8) & 0xFF;
    request.data[3] = quantity & 0xFF;
    request.data_length = 4;
    
    return sendRequest(request);
}

bool Client::readInputRegisters(uint16_t start_address, uint16_t quantity) {
    if (!transport_ || quantity == 0 || quantity > 125) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::READ_INPUT_REGISTERS;
    request.data[0] = (start_address >> 8) & 0xFF;
    request.data[1] = start_address & 0xFF;
    request.data[2] = (quantity >> 8) & 0xFF;
    request.data[3] = quantity & 0xFF;
    request.data_length = 4;
    
    return sendRequest(request);
}

bool Client::writeSingleCoil(uint16_t address, bool value) {
    if (!transport_) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::WRITE_SINGLE_COIL;
    request.data[0] = (address >> 8) & 0xFF;
    request.data[1] = address & 0xFF;
    request.data[2] = value ? 0xFF : 0x00;
    request.data[3] = 0x00;
    request.data_length = 4;
    
    return sendRequest(request);
}

bool Client::writeSingleRegister(uint16_t address, uint16_t value) {
    if (!transport_) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::WRITE_SINGLE_REGISTER;
    request.data[0] = (address >> 8) & 0xFF;
    request.data[1] = address & 0xFF;
    request.data[2] = (value >> 8) & 0xFF;
    request.data[3] = value & 0xFF;
    request.data_length = 4;
    
    return sendRequest(request);
}

bool Client::writeMultipleCoils(uint16_t start_address, uint16_t quantity, const uint8_t* coil_states) {
    if (!transport_ || quantity == 0 || quantity > 1968 || !coil_states) {
        return false;
    }
    
    uint8_t byte_count = (quantity + 7) / 8;
    
    PDU request;
    request.function_code = FunctionCode::WRITE_MULTIPLE_COILS;
    request.data[0] = (start_address >> 8) & 0xFF;
    request.data[1] = start_address & 0xFF;
    request.data[2] = (quantity >> 8) & 0xFF;
    request.data[3] = quantity & 0xFF;
    request.data[4] = byte_count;
    memcpy(request.data + 5, coil_states, byte_count);
    request.data_length = 5 + byte_count;
    
    return sendRequest(request);
}

bool Client::writeMultipleRegisters(uint16_t start_address, uint16_t quantity, const uint16_t* register_values) {
    if (!transport_ || quantity == 0 || quantity > 123 || !register_values) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::WRITE_MULTIPLE_REGISTERS;
    request.data[0] = (start_address >> 8) & 0xFF;
    request.data[1] = start_address & 0xFF;
    request.data[2] = (quantity >> 8) & 0xFF;
    request.data[3] = quantity & 0xFF;
    request.data[4] = quantity * 2;
    
    for (uint16_t i = 0; i < quantity; i++) {
        request.data[5 + i * 2] = (register_values[i] >> 8) & 0xFF;
        request.data[6 + i * 2] = register_values[i] & 0xFF;
    }
    request.data_length = 5 + quantity * 2;
    
    return sendRequest(request);
}

bool Client::readWriteMultipleRegisters(uint16_t read_start_address, uint16_t read_quantity,
                                       uint16_t write_start_address, uint16_t write_quantity,
                                       const uint16_t* write_values) {
    if (!transport_ || read_quantity == 0 || read_quantity > 125 || 
        write_quantity == 0 || write_quantity > 121 || !write_values) {
        return false;
    }
    
    PDU request;
    request.function_code = FunctionCode::READ_WRITE_MULTIPLE_REGISTERS;
    request.data[0] = (read_start_address >> 8) & 0xFF;
    request.data[1] = read_start_address & 0xFF;
    request.data[2] = (read_quantity >> 8) & 0xFF;
    request.data[3] = read_quantity & 0xFF;
    request.data[4] = (write_start_address >> 8) & 0xFF;
    request.data[5] = write_start_address & 0xFF;
    request.data[6] = (write_quantity >> 8) & 0xFF;
    request.data[7] = write_quantity & 0xFF;
    request.data[8] = write_quantity * 2;
    
    for (uint16_t i = 0; i < write_quantity; i++) {
        request.data[9 + i * 2] = (write_values[i] >> 8) & 0xFF;
        request.data[10 + i * 2] = write_values[i] & 0xFF;
    }
    request.data_length = 9 + write_quantity * 2;
    
    return sendRequest(request);
}

bool Client::sendRequest(const PDU& request_pdu) {
    if (!transport_ || !callbacks_) {
        return false;
    }
    
    // 编码并发送请求
    uint16_t adu_length = transport_->encodePDU(request_pdu, tx_buffer_, sizeof(tx_buffer_));
    if (adu_length == 0) {
        return false;
    }
    
    int bytes_sent = transport_->send(tx_buffer_, adu_length);
    if (bytes_sent != adu_length) {
        return false;
    }
    
    // 等待并处理响应
    PDU response_pdu;
    if (!waitForResponse(response_pdu, request_pdu.function_code)) {
        callbacks_->onTimeout(request_pdu.function_code);
        return false;
    }
    
    // 检查异常响应
    if (static_cast<uint8_t>(response_pdu.function_code) & 0x80) {
        if (response_pdu.data_length >= 1) {
            ExceptionCode exception_code = static_cast<ExceptionCode>(response_pdu.data[0]);
            callbacks_->onExceptionReceived(request_pdu.function_code, exception_code);
        }
        return false;
    }
    
    // 正常响应
    callbacks_->onResponseReceived(request_pdu.function_code, response_pdu.data, response_pdu.data_length);
    return true;
}

bool Client::waitForResponse(PDU& response_pdu, FunctionCode expected_function_code) {
    if (!transport_) {
        return false;
    }
    
    // 接收响应
    int bytes_received = transport_->receive(rx_buffer_, sizeof(rx_buffer_), response_timeout_ms_);
    if (bytes_received <= 0) {
        return false;
    }
    
    // 解码ADU
    if (!transport_->decodePDU(rx_buffer_, bytes_received, response_pdu)) {
        return false;
    }
    
    // 检查功能码 (忽略异常位)
    FunctionCode received_function_code = static_cast<FunctionCode>(
        static_cast<uint8_t>(response_pdu.function_code) & 0x7F);
    
    if (received_function_code != expected_function_code) {
        return false;
    }
    
    return true;
}

} // namespace nanoMODBUS