#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Глобальные переменные для хранения клиентов
vector<SOCKET> clients;
mutex clientsMutex;

// --- ФУНКЦИИ КОНВЕРТАЦИИ КОДИРОВКИ (UTF-8 <-> CP866) ---

// Конвертация из UTF-8 (сеть/код) в CP866 (консоль Windows)
string utf8_to_cp866(const string& utf8_str) {
    if (utf8_str.empty()) return "";

    // 1. UTF-8 -> Wide Char (UTF-16)
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, NULL, 0);
    if (wlen == 0) return "";
    vector<wchar_t> wstr(wlen);
    MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, wstr.data(), wlen);

    // 2. Wide Char -> CP866
    int len = WideCharToMultiByte(866, 0, wstr.data(), -1, NULL, 0, NULL, NULL);
    if (len == 0) return "";
    vector<char> str(len);
    WideCharToMultiByte(866, 0, wstr.data(), -1, str.data(), len, NULL, NULL);

    return string(str.data());
}

// Конвертация из CP866 (ввод консоли) в UTF-8 (для отправки в сеть)
string cp866_to_utf8(const string& cp866_str) {
    if (cp866_str.empty()) return "";

    // 1. CP866 -> Wide Char
    int wlen = MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, NULL, 0);
    if (wlen == 0) return "";
    vector<wchar_t> wstr(wlen);
    MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, wstr.data(), wlen);

    // 2. Wide Char -> UTF-8
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), -1, NULL, 0, NULL, NULL);
    if (len == 0) return "";
    vector<char> str(len);
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), -1, str.data(), len, NULL, NULL);

    return string(str.data());
}

// Функция обработки конкретного клиента
void handleClient(SOCKET clientSocket) {
    char buffer[1024];
    string clientName = "Unknown";

    // Первое сообщение считаем именем клиента
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        clientName = string(buffer);
        // Убираем возможные символы переноса строки
        if (!clientName.empty() && clientName.back() == '\n') clientName.pop_back();
        if (!clientName.empty() && clientName.back() == '\r') clientName.pop_back();
        
        string msg = utf8_to_cp866("[Система]: " + clientName + " подключился.\n");
        cout << msg;
    } else {
        closesocket(clientSocket);
        return;
    }

    while (true) {
        bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesReceived <= 0) break;

        buffer[bytesReceived] = '\0';
        string message = string(buffer);

        // Формируем сообщение для рассылки: "Имя: Текст"
        string fullMessage = clientName + ": " + message + "\n";

        // Выводим у себя на сервере (конвертируя в CP866)
        cout << utf8_to_cp866(fullMessage);

        // Рассылаем всем клиентам
        lock_guard<mutex> lock(clientsMutex);
        for (SOCKET client : clients) {
            if (client != clientSocket) {
                // Отправляем в UTF-8, так как клиент тоже ожидает UTF-8 внутри сокета
                send(client, fullMessage.c_str(), fullMessage.length(), 0);
            }
        }
    }

    // Отключение клиента
    {
        lock_guard<mutex> lock(clientsMutex);
        for (auto it = clients.begin(); it != clients.end(); ++it) {
            if (*it == clientSocket) {
                clients.erase(it);
                break;
            }
        }
    }
    closesocket(clientSocket);
    cout << utf8_to_cp866("[Система]: " + clientName + " отключился.\n");
}

int main() {
    // Инициализация Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "Ошибка WSAStartup" << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cout << "Ошибка создания сокета" << endl;
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5555); // Порт 5555
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Ошибка bind" << endl;
        return 1;
    }

    listen(serverSocket, SOMAXCONN);
    cout << utf8_to_cp866("Сервер запущен. Ожидание подключений на порту 5555...\n");

    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET) continue;

        lock_guard<mutex> lock(clientsMutex);
        clients.push_back(clientSocket);

        // Запускаем поток для обработки клиента
        thread(handleClient, clientSocket).detach();
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}