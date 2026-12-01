#include "WebConfigSource.h"

#include <cstring>

#include "../MyWebServer.h"
#include "core/SerialFormatCodec.h"

WebConfigSource::WebConfigSource(MyWebServer& server, const ModbusConfig& defaults)
    : _server(server), _defaults(defaults) {}

void WebConfigSource::copyMessage(char* dst, size_t dstLen, const char* message) {
    if (dst == nullptr || dstLen == 0) {
        return;
    }

    if (message == nullptr) {
        message = "";
    }

    std::strncpy(dst, message, dstLen - 1);
    dst[dstLen - 1] = '\0';
}

ConfigSourceResult WebConfigSource::load() {
    ConfigSourceResult result;

    if (!_server.configReceived()) {
        copyMessage(result.message, sizeof(result.message), "WEB: sin configuracion");
        return result;
    }

    const RtuConfigValues& webConfig = _server.currentConfig();

    ModbusConfig cfg = _defaults;
    cfg.unitId = webConfig.unitId;
    cfg.rtu.baudrate = webConfig.baudrate;
    cfg.rtu.txPin = RS485_TX;
    cfg.rtu.dePin = RS485_DE;
    cfg.rtu.rePin = RS485_RE;

    if (!parseSerialFormatName(webConfig.rtuConfig.c_str(), cfg.rtu.serial)) {
        copyMessage(result.message, sizeof(result.message), "WEB: RTU Config invalido");
        return result;
    }

    result.ok = true;
    result.config = cfg;
    return result;
}
