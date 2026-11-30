#include "MyWebServer.h"

#include <stdlib.h>

MyWebServer::MyWebServer(uint16_t port, fs::FS& fileSystem)
    : _server(port), _fs(&fileSystem), _resourcesOk(false) {}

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

bool MyWebServer::begin() {
    _resourcesOk = validateResources();
    if (!_resourcesOk) {
        Serial.println("Recursos web incompletos: servidor no iniciado.");
        return false;
    }

    _server.begin();
    Serial.println("Servidor de configuracion Modbus RTU iniciado en el puerto 80.");
    return true;
}

void MyWebServer::handleClient() {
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
    String sDataBits;
    String sParity;
    String sStopBits;
    String sTxPin;
    String sDePin;
    String sRePin;

    if (!extraerCampo(body, "unitId", sUnitId) ||
        !extraerCampo(body, "baudrate", sBaudrate) ||
        !extraerCampo(body, "dataBits", sDataBits) ||
        !extraerCampo(body, "parity", sParity) ||
        !extraerCampo(body, "stopBits", sStopBits) ||
        !extraerCampo(body, "txPin", sTxPin) ||
        !extraerCampo(body, "dePin", sDePin) ||
        !extraerCampo(body, "rePin", sRePin)) {
        error = "Faltan campos obligatorios.";
        return false;
    }

    long unitId = 0;
    long baudrate = 0;
    long dataBits = 0;
    long stopBits = 0;
    long txPin = 0;
    long dePin = 0;
    long rePin = 0;

    if (!parseEntero(sUnitId, unitId)) {
        error = "Slave ID no es un numero valido.";
        return false;
    }
    if (!parseEntero(sBaudrate, baudrate)) {
        error = "Baudrate no es un numero valido.";
        return false;
    }
    if (!parseEntero(sDataBits, dataBits)) {
        error = "Data bits no es un numero valido.";
        return false;
    }
    if (!parseEntero(sStopBits, stopBits)) {
        error = "Stop bits no es un numero valido.";
        return false;
    }
    if (!parseEntero(sTxPin, txPin)) {
        error = "Pin TX no es un numero valido.";
        return false;
    }
    if (!parseEntero(sDePin, dePin)) {
        error = "Pin DE no es un numero valido.";
        return false;
    }
    if (!parseEntero(sRePin, rePin)) {
        error = "Pin RE no es un numero valido.";
        return false;
    }

    sParity.toLowerCase();
    if (sParity != "none" && sParity != "even" && sParity != "odd") {
        error = "Paridad invalida. Valores permitidos: none, even, odd.";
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
    if (dataBits < 5 || dataBits > 8) {
        error = "Data bits debe estar entre 5 y 8.";
        return false;
    }
    if (stopBits < 1 || stopBits > 2) {
        error = "Stop bits debe ser 1 o 2.";
        return false;
    }
    if (!esPinValido(txPin)) {
        error = "Pin TX invalido.";
        return false;
    }
    if (!esPinValido(dePin)) {
        error = "Pin DE invalido.";
        return false;
    }
    if (!esPinReValido(rePin)) {
        error = "Pin RE invalido. Debe ser -1 o un GPIO valido.";
        return false;
    }
    if (txPin == dePin || txPin == rePin) {
        error = "Pin TX no puede coincidir con DE ni con RE.";
        return false;
    }

    const char parityChar = (sParity == "even") ? 'E' :
                            (sParity == "odd") ? 'O' : 'N';

    Serial.println();
    Serial.println("===== CONFIG MODBUS RTU =====");
    Serial.printf("Slave ID : %ld\n", unitId);
    Serial.printf("Baudrate : %ld\n", baudrate);
    Serial.printf("Formato  : %ld%c%ld\n", dataBits, parityChar, stopBits);
    Serial.printf("Pines    : TX=%ld  DE=%ld  RE=%ld\n", txPin, dePin, rePin);
    Serial.println("=============================");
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

bool MyWebServer::esPinValido(long pin) {
    if (pin < 0 || pin > 33) {
        return false;
    }
    if (pin >= 6 && pin <= 11) {
        return false;
    }
    if (pin == 20 || pin == 24) {
        return false;
    }
    if (pin >= 28 && pin <= 31) {
        return false;
    }
    return true;
}

bool MyWebServer::esPinReValido(long pin) {
    return pin == -1 || esPinValido(pin);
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
