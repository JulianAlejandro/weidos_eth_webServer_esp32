#pragma once

#include "core/IConfigSource.h"
#include "core/ModbusConfig.h"

class MyWebServer;

class WebConfigSource : public IConfigSource {
public:
    WebConfigSource(MyWebServer& server, const ModbusConfig& defaults);

    const char* name() const override { return "WEB"; }
    ConfigOrigin origin() const override { return ConfigOrigin::Web; }
    ConfigSourceResult load() override;

private:
    MyWebServer& _server;
    ModbusConfig _defaults;

    static void copyMessage(char* dst, size_t dstLen, const char* message);
};
