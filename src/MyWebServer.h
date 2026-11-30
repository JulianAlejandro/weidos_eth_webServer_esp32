#ifndef MY_WEBSERVER_H
#define MY_WEBSERVER_H

#include <Arduino.h>
#include <Ethernet.h>
#include <FS.h>
#include <LittleFS.h>

struct RtuConfigValues {
    uint8_t unitId = 1;
    uint32_t baudrate = 9600;
    String rtuConfig = "SERIAL_8N2";
};

class WeidosEthernetServer : public EthernetServer {
public:
    WeidosEthernetServer(uint16_t port) : EthernetServer(port) {}

    void begin(uint16_t port = 0) override {
        (void)port;
        EthernetServer::begin();
    }
};

class MyWebServer {
private:
    static constexpr size_t MAX_BODY_SIZE = 512;
    static constexpr uint32_t CONFIG_WINDOW_MS = 60000;

    WeidosEthernetServer _server;
    fs::FS* _fs;
    bool _resourcesOk;
    bool _windowOpen;
    bool _webActive;
    bool _configFromWeb;
    uint32_t _windowStartMs;
    RtuConfigValues _config;

    void procesarPeticion(EthernetClient& client, const String& method,
                          const String& path, const String& body);
    void enviarArchivo(EthernetClient& client, const char* path,
                       const char* contentType);
    void enviarTexto(EthernetClient& client, int statusCode,
                     const char* statusText, const String& body);
    bool validateResources();
    void cargarConfiguracionPorDefecto();
    void imprimirConfiguracion(const char* origen);

    bool procesarConfiguracion(const String& body, String& error);
    static bool extraerCampo(const String& body, const char* key, String& out);
    static bool parseEntero(const String& text, long& out);
    static void decodificarUrl(String& value);
    static bool esRtuConfigValido(const String& value);
    static bool esBaudrateValido(long baudrate);

public:
    MyWebServer(uint16_t port, fs::FS& fileSystem);

    bool begin();
    void handleClient();
    void tick();

    bool resourcesOk() const { return _resourcesOk; }
    bool windowOpen() const { return _windowOpen; }
    bool usingDefault() const { return !_configFromWeb; }
    const RtuConfigValues& currentConfig() const { return _config; }
};

#endif
