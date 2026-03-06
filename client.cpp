#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

SOCKET clientSocket;

// --- ФУНКЦИИ КОНВЕРТАЦИИ КОДИРОВКИ (UTF-8 <-> CP866) ---
// (Дублируются из сервера для автономности файла)

string utf8_to_cp866(const string& utf8_str) {
    if (utf8_str.empty()) return "";
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, NULL, 0);
    if (wlen == 0) return "";
    vector<wchar_t> wstr(wlen);
    MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, wstr.data(), wlen);
    int len = WideCharToMultiByte(866, 0, wstr.data(), -1, NULL, 0, NULL, NULL);
    if (len == 0) return "";
    vector<char> str(len);
    WideCharToMultiByte(866, 0, wstr.data(), -1, str.data(), len, NULL, NULL);
    return string(str.data());
}

string cp866_to_utf8(const string& cp866_str) {
    if (cp866_str.empty()) return "";
    int wlen = MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, NULL, 0);
    if (wlen == 0) return "";
    vector<wchar_t> wstr(wlen);
    MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, wstr.data(), wlen);
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), -1, NULL, 0, NULL, NULL);
    if (len == 0) return "";
    vector<char> str(len);
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), -1, str.data(), len, NULL, NULL);
    return string(str.data());
}

// Поток получения сообщений
void receiveThread() {
    char buffer[1024];
    while (true) {
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesReceived <= 0) {
            cout << utf8_to_cp866("\n[Система]: Соединение разорвано.\n");
            break;
        }
        buffer[bytesReceived] = '\0';
        // Сообщение приходит в UTF-8, конвертируем в CP866 для вывода
        cout << utf8_to_cp866(string(buffer));
        cout << "> "; // Возвращаем курсор ввода
        cout.flush();
    }
}

int main() {
    // Настройка консоли (опционально, но полезно для кириллицы в заголовке)
    SetConsoleOutputCP(866); 

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "Ошибка WSAStartup" << endl;
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "Ошибка создания сокета" << endl;
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5555);
    // Преобразование IP адреса (localhost)
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    cout << utf8_to_cp866("Подключение к серверу...\n");

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << utf8_to_cp866("Ошибка подключения к серверу. Запущен ли сервер?\n");
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << utf8_to_cp866("Подключено! Введите ваше имя:\n> ");

    string name;
    getline(cin, name);
    
    // Отправляем имя в UTF-8
    string utf8Name = cp866_to_utf8(name);
    send(clientSocket, utf8Name.c_str(), utf8Name.length(), 0);

    // Запускаем поток приема
    thread recvThread(receiveThread);
    recvThread.detach();

    // Основной цикл отправки сообщений
    string message;
    while (true) {
        getline(cin, message);
        if (message.empty()) continue;
        
        // Конвертируем ввод из CP866 в UTF-8 перед отправкой
        string utf8Message = cp866_to_utf8(message);
        
        if (send(clientSocket, utf8Message.c_str(), utf8Message.length(), 0) == SOCKET_ERROR) {
            cout << utf8_to_cp866("\nОшибка отправки.\n");
            break;
        }
    }

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}