#include "MyWebServer.h"

#include <stdlib.h>

MyWebServer::MyWebServer(uint16_t port, fs::FS& fileSystem)
    : _server(port),
      _fs(&fileSystem),
      _resourcesOk(false),
      _windowOpen(false),
      _webActive(false),
      _configFromWeb(false),
      _windowStartMs(0) {}

bool MyWebServer::validateResources() {
    static const char* required[] = {"/index.html", "/styles.css"};
    bool ok = true;

    for (const char* path : required) {
        File file = _fs->open(path, "r");
        if (!file) {
            Serial.printf("FALTA: %s\n", path);
            ok = false;
            continue;
        }

        size_t size = file.size();
        file.close();

        if (size == 0) {
            Serial.printf("VACIO: %s\n", path);
            ok = false;
        } else {
            Serial.printf("OK: %s (%u bytes)\n", path, (unsigned)size);
        }
    }

    return ok;
}

void MyWebServer::cargarConfiguracionPorDefecto() {
    _config.unitId = 1;
    _config.baudrate = 9600;
    _config.rtuConfig = "SERIAL_8N2";
    _configFromWeb = false;
}

void MyWebServer::imprimirConfiguracion(const char* origen) {
    const String shortConfig = _config.rtuConfig.substring(7);

    Serial.println("===== CONFIG MODBUS RTU =====");
    Serial.printf("Origen     : %s\n", origen);
    Serial.printf("Slave ID   : %u\n", (unsigned)_config.unitId);
    Serial.printf("Baudrate   : %lu\n", (unsigned long)_config.baudrate);
    Serial.printf("RTU Config : %s (%s)\n",
                  _config.rtuConfig.c_str(), shortConfig.c_str());
    Serial.printf("Pines      : TX=%d  DE=%d  RE=%d\n",
                  RS485_TX, RS485_DE, RS485_RE);
    Serial.println("=============================");
}

bool MyWebServer::begin() {
    _resourcesOk = validateResources();
    if (!_resourcesOk) {
        Serial.println("Recursos web incompletos: servidor no iniciado.");
        return false;
    }

    cargarConfiguracionPorDefecto();
    _windowStartMs = millis();
    _windowOpen = true;
    _webActive = true;

    _server.begin();
    Serial.println("Servidor de configuracion Modbus RTU iniciado en el puerto 80.");
    Serial.printf("Ventana de configuracion abierta durante %lu s.\n",
                  (unsigned long)(CONFIG_WINDOW_MS / 1000));
    return true;
}

void MyWebServer::tick() {
    if (!_windowOpen) {
        return;
    }

    if (millis() - _windowStartMs < CONFIG_WINDOW_MS) {
        return;
    }

    _windowOpen = false;
    _webActive = false;
    cargarConfiguracionPorDefecto();

    Serial.println();
    Serial.println("Ventana cerrada sin configuracion.");
    Serial.println("Aplicando configuracion por defecto:");
    imprimirConfiguracion("DEFAULT");
}

void MyWebServer::handleClient() {
    if (!_webActive) {
        return;
    }

    EthernetClient client = _server.available();
    if (!client) {
        return;
    }

    String requestLine;
    String currentLine;
    bool firstLine = true;
    bool headersDone = false;
    long contentLength = 0;
    unsigned long timeout = millis();

    while (client.connected() && (millis() - timeout < 2000) && !headersDone) {
        while (client.available()) {
            char c = client.read();
            timeout = millis();

            if (c == '\n') {
                if (currentLine.endsWith("\r")) {
                    currentLine.remove(currentLine.length() - 1);
                }

                if (firstLine) {
                    requestLine = currentLine;
                    firstLine = false;
                } else if (currentLine.length() == 0) {
                    headersDone = true;
                    break;
                } else {
                    String header = currentLine;
                    header.toLowerCase();
                    if (header.startsWith("content-length:")) {
                        contentLength = header.substring(15).toInt();
                    }
                }

                currentLine = "";
            } else {
                if (currentLine.length() < 256) {
                    currentLine += c;
                }
            }
        }
    }

    String method;
    String path;

    if (requestLine.length() > 0) {
        int firstSpace = requestLine.indexOf(' ');
        int secondSpace = requestLine.indexOf(' ', firstSpace + 1);
        if (firstSpace > 0 && secondSpace > firstSpace) {
            method = requestLine.substring(0, firstSpace);
            path = requestLine.substring(firstSpace + 1, secondSpace);
            int query = path.indexOf('?');
            if (query >= 0) {
                path = path.substring(0, query);
            }
        }
    }

    String body;
    if (contentLength > 0) {
        if (contentLength > static_cast<long>(MAX_BODY_SIZE)) {
            enviarTexto(client, 413, "Payload Too Large",
                        "El cuerpo de la peticion es demasiado grande.");
            client.stop();
            return;
        }

        while (client.connected() && body.length() < static_cast<size_t>(contentLength) &&
               (millis() - timeout < 2000)) {
            if (client.available()) {
                body += static_cast<char>(client.read());
                timeout = millis();
            }
        }

        if (body.length() != static_cast<size_t>(contentLength)) {
            enviarTexto(client, 400, "Bad Request",
                        "Cuerpo de la peticion incompleto.");
            client.stop();
            return;
        }
    }

    if (headersDone && method.length() > 0) {
        procesarPeticion(client, method, path, body);
    } else {
        enviarTexto(client, 400, "Bad Request", "Peticion HTTP invalida.");
    }

    client.stop();
}

void MyWebServer::procesarPeticion(EthernetClient& client, const String& method,
                                   const String& path, const String& body) {
    if (method == "GET" && (path == "/" || path == "/index.html")) {
        enviarArchivo(client, "/index.html", "text/html; charset=utf-8");
    } else if (method == "GET" && path == "/styles.css") {
        enviarArchivo(client, "/styles.css", "text/css; charset=utf-8");
    } else if (method == "POST" && path == "/config") {
        if (!_windowOpen ||
            millis() - _windowStartMs >= CONFIG_WINDOW_MS) {
            tick();
            enviarTexto(client, 409, "Conflict",
                        "La ventana de configuracion esta cerrada.");
            return;
        }

        String error;
        if (!procesarConfiguracion(body, error)) {
            Serial.print("ERROR CONFIG: ");
            Serial.println(error);
            enviarTexto(client, 400, "Bad Request", error);
        } else {
            enviarTexto(client, 200, "OK",
                        "Configuracion valida. Revisa el monitor serie.");
        }
    } else {
        enviarTexto(client, 404, "Not Found", "Ruta no encontrada.");
    }
}

bool MyWebServer::procesarConfiguracion(const String& body, String& error) {
    String sUnitId;
    String sBaudrate;
    String sRtuConfig;

    if (!extraerCampo(body, "unitId", sUnitId) ||
        !extraerCampo(body, "baudrate", sBaudrate) ||
        !extraerCampo(body, "rtuConfig", sRtuConfig)) {
        error = "Faltan campos obligatorios.";
        return false;
    }

    long unitId = 0;
    long baudrate = 0;

    if (!parseEntero(sUnitId, unitId)) {
        error = "Slave ID no es un numero valido.";
        return false;
    }
    if (!parseEntero(sBaudrate, baudrate)) {
        error = "Baudrate no es un numero valido.";
        return false;
    }

    if (!esRtuConfigValido(sRtuConfig)) {
        error = "RTU Config invalido. Debe ser un codigo entre SERIAL_5N1 y SERIAL_8O2.";
        return false;
    }

    if (unitId < 1 || unitId > 247) {
        error = "Slave ID debe estar entre 1 y 247.";
        return false;
    }
    if (!esBaudrateValido(baudrate)) {
        error = "Baudrate no permitido.";
        return false;
    }

    _config.unitId = static_cast<uint8_t>(unitId);
    _config.baudrate = static_cast<uint32_t>(baudrate);
    _config.rtuConfig = sRtuConfig;
    _configFromWeb = true;
    _windowOpen = false;
    _webActive = false;

    Serial.println();
    Serial.println("Configuracion recibida por WEB");
    imprimirConfiguracion("WEB");
    return true;
}

bool MyWebServer::extraerCampo(const String& body, const char* key, String& out) {
    String search = String(key) + "=";
    int pos = body.indexOf(search);
    if (pos < 0) {
        return false;
    }
    if (pos > 0 && body[pos - 1] != '&') {
        return false;
    }

    int start = pos + search.length();
    int end = body.indexOf('&', start);
    if (end < 0) {
        end = body.length();
    }

    out = body.substring(start, end);
    decodificarUrl(out);
    return true;
}

bool MyWebServer::parseEntero(const String& text, long& out) {
    if (text.length() == 0) {
        return false;
    }

    const char* begin = text.c_str();
    char* end = nullptr;
    long value = strtol(begin, &end, 10);
    if (end == begin || *end != '\0') {
        return false;
    }

    out = value;
    return true;
}

void MyWebServer::decodificarUrl(String& value) {
    value.replace("+", " ");

    String decoded;
    decoded.reserve(value.length());

    for (size_t i = 0; i < value.length(); ++i) {
        char c = value[i];
        if (c == '%' && i + 2 < value.length()) {
            char hex[3] = {value[i + 1], value[i + 2], '\0'};
            char* end = nullptr;
            long code = strtol(hex, &end, 16);
            if (end == hex || *end != '\0' || code < 0 || code > 255) {
                decoded += c;
                continue;
            }
            decoded += static_cast<char>(code);
            i += 2;
        } else {
            decoded += c;
        }
    }

    value = decoded;
}

bool MyWebServer::esRtuConfigValido(const String& value) {
    static const char* tokens[] = {
        "SERIAL_5N1", "SERIAL_6N1", "SERIAL_7N1", "SERIAL_8N1",
        "SERIAL_5N2", "SERIAL_6N2", "SERIAL_7N2", "SERIAL_8N2",
        "SERIAL_5E1", "SERIAL_6E1", "SERIAL_7E1", "SERIAL_8E1",
        "SERIAL_5E2", "SERIAL_6E2", "SERIAL_7E2", "SERIAL_8E2",
        "SERIAL_5O1", "SERIAL_6O1", "SERIAL_7O1", "SERIAL_8O1",
        "SERIAL_5O2", "SERIAL_6O2", "SERIAL_7O2", "SERIAL_8O2"
    };

    for (const char* token : tokens) {
        if (value == token) {
            return true;
        }
    }
    return false;
}

bool MyWebServer::esBaudrateValido(long baudrate) {
    switch (baudrate) {
        case 1200:
        case 2400:
        case 4800:
        case 9600:
        case 19200:
        case 38400:
        case 57600:
        case 115200:
            return true;
        default:
            return false;
    }
}

void MyWebServer::enviarTexto(EthernetClient& client, int statusCode,
                              const char* statusText, const String& body) {
    client.printf("HTTP/1.1 %d %s\r\n", statusCode, statusText);
    client.println("Content-Type: text/plain; charset=utf-8");
    client.printf("Content-Length: %u\r\n", (unsigned)body.length());
    client.println("Connection: close");
    client.println();
    client.print(body);
}

void MyWebServer::enviarArchivo(EthernetClient& client, const char* path,
                                const char* contentType) {
    if (!_fs->exists(path)) {
        enviarTexto(client, 404, "Not Found", "Archivo no encontrado.");
        return;
    }

    File file = _fs->open(path, "r");
    if (!file) {
        enviarTexto(client, 500, "Internal Server Error",
                    "No se pudo abrir el archivo.");
        return;
    }

    client.println("HTTP/1.1 200 OK");
    client.print("Content-Type: ");
    client.println(contentType);
    client.printf("Content-Length: %u\r\n", (unsigned)file.size());
    client.println("Connection: close");
    client.println();

    uint8_t buffer[256];
    while (file.available()) {
        int bytesLeidos = file.read(buffer, sizeof(buffer));
        if (bytesLeidos <= 0) {
            break;
        }
        client.write(buffer, bytesLeidos);
    }
    file.close();
}
