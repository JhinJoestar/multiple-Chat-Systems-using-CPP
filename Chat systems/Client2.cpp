#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>

#pragma comment(lib, "ws2_32.lib")
using namespace std;

SOCKET connectionSocket;

void receiveMessages() {
    char buffer[1024];
    while (true) {
        int bytes = recv(connectionSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            cout << "\n[Info]: Server disconnected.\n";
            break;
        }
        buffer[bytes] = '\0';
        cout << "\n[Peer]: " << buffer << "\nYou: ";
        fflush(stdout);
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    connectionSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (connectionSocket == INVALID_SOCKET) {
        cerr << "Socket creation failed.\n";
        return 1;
    }

    string serverIP;
    cout << "Enter server IP: ";
    cin >> serverIP;
    cin.ignore();

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(9000);
    inet_pton(AF_INET, serverIP.c_str(), &serverAddr.sin_addr);

    if (connect(connectionSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cerr << "Connection failed.\n";
        return 1;
    }

    cout << "Connected to server!\n";

    thread(receiveMessages).detach();

    while (true) {
        string msg;
        cout << "You: ";
        getline(cin, msg);
        if (!msg.empty())
            send(connectionSocket, msg.c_str(), msg.size(), 0);
    }

    closesocket(connectionSocket);
    WSACleanup();
    return 0;
}
