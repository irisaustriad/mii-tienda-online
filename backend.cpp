#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <winsock2.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")

#define PORT 8080 // Puerto del servidor

// Función para servir archivos
void serve_file(int client_socket, const std::string& path) {
    // Usamos std::ios::binary para archivos estáticos
    std::ifstream file(path, std::ios::binary); 
    std::stringstream buffer;

    if (file.is_open()) {
        // Copiar el contenido binario o de texto al buffer
        buffer << file.rdbuf(); 
        file.close();

        // Obtener el contenido como string (incluyendo los bytes binarios)
        std::string content = buffer.str();

        // Detectar tipo de archivo (Content-Type)
        std::string content_type = "text/html";
        if (path.find(".css") != std::string::npos) content_type = "text/css";
        else if (path.find(".js") != std::string::npos) content_type = "application/javascript";
        else if (path.find(".png") != std::string::npos) content_type = "image/png";
        else if (path.find(".jpg") != std::string::npos || path.find(".jpeg") != std::string::npos) content_type = "image/jpeg";
        else if (path.find(".mp3") != std::string::npos) content_type = "audio/mpeg"; // ¡Importante para la música!

        // Respuesta HTTP (Header)
        std::string response_header = "HTTP/1.1 200 OK\r\n";
        response_header += "Content-Type: " + content_type + "\r\n";
        // Es fundamental enviar el Content-Length para archivos binarios (imágenes/audio)
        response_header += "Content-Length: " + std::to_string(content.length()) + "\r\n";
        response_header += "Connection: close\r\n";
        response_header += "\r\n"; // Fin del encabezado
        
        // Enviar encabezado
        send(client_socket, response_header.c_str(), response_header.size(), 0);
        
        // Enviar contenido (cuerpo)
        send(client_socket, content.c_str(), content.size(), 0);
        
    } else {
        // Error 404 (Archivo no encontrado)
        std::string response = "HTTP/1.1 404 Not Found\r\n";
        response += "Content-Type: text/html\r\n\r\n";
        // Mostramos la ruta que falló para facilitar la depuración
        response += "<h1>404 - Archivo no encontrado.</h1><p>Ruta que falló: " + path + "</p>";
        send(client_socket, response.c_str(), response.size(), 0);
    }
}

int main() {
    WSADATA wsaData;
    int server_fd, client_socket;
    struct sockaddr_in address;
    int addr_len = sizeof(address);

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup falló." << std::endl;
        return -1;
    }

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        std::cerr << "Socket falló." << std::endl;
        WSACleanup();
        return -1;
    }

    // Permitir reutilización de direcciones
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "Bind falló. Asegúrate de que el puerto " << PORT << " no esté en uso." << std::endl;
        closesocket(server_fd);
        WSACleanup();
        return -1;
    }

    if (listen(server_fd, 3) == SOCKET_ERROR) {
        std::cerr << "Listen falló." << std::endl;
        closesocket(server_fd);
        WSACleanup();
        return -1;
    }

    std::cout << "Servidor corriendo en http://localhost:" << PORT << " ..." << std::endl;

    while ((client_socket = accept(server_fd, (struct sockaddr*)&address, &addr_len)) != INVALID_SOCKET) {
        char buffer[3000] = {0};
        recv(client_socket, buffer, sizeof(buffer), 0);

        std::string request(buffer);
        std::string path = "/index.html"; // Por defecto

        size_t pos1 = request.find("GET ");
        size_t pos2 = request.find(" HTTP");
        if (pos1 != std::string::npos && pos2 != std::string::npos) {
            path = request.substr(pos1 + 4, pos2 - (pos1 + 4));
            if (path == "/") path = "/index.html";
        }

        // --- CORRECCIÓN CLAVE: CONSTRUIR LA RUTA REAL DEL ARCHIVO ---
        std::string full_path = "TiendaOnline" + path;

        // FORZAR el uso de '\' en Windows para la búsqueda de archivos
        #ifdef _WIN32
        for (char &c : full_path) {
            if (c == '/') c = '\\';
        }
        #endif

        std::cout << "Cliente pidió: " << full_path << std::endl;
        serve_file(client_socket, full_path);

        closesocket(client_socket);
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}
