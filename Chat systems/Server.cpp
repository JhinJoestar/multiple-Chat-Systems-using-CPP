#include <iostream>
#include <winsock2.h>
#include <vector>
#include <thread>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")
using namespace std;

vector<SOCKET> clients;
HANDLE lockHandle;

void broadcastMessage(SOCKET sender, const string& msg) {
    WaitForSingleObject(lockHandle, INFINITE);
    for (SOCKET s : clients) {
        if (s != sender) {
            send(s, msg.c_str(), msg.size(), 0);
        }
    }
    ReleaseMutex(lockHandle);
}

void clientHandler(SOCKET clientSocket) {
    char buffer[1024];
    while (true) {
        int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) break; // disconnected
        buffer[bytes] = '\0';
        cout << "Client says: " << buffer << endl;
        broadcastMessage(clientSocket, buffer);
    }

    // remove client
    WaitForSingleObject(lockHandle, INFINITE);
    clients.erase(remove(clients.begin(), clients.end(), clientSocket), clients.end());
    ReleaseMutex(lockHandle);

    closesocket(clientSocket);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    lockHandle = CreateMutex(NULL, FALSE, NULL);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(9000);

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 5);

    cout << "Server running on port 9000...\n";

    while (true) {
        sockaddr_in clientAddr;
        int size = sizeof(clientAddr);
        SOCKET client = accept(serverSocket, (sockaddr*)&clientAddr, &size);
        if (client != INVALID_SOCKET) {
            cout << "Client connected!\n";
            WaitForSingleObject(lockHandle, INFINITE);
            clients.push_back(client);
            ReleaseMutex(lockHandle);

            thread(clientHandler, client).detach(); // each client in its own thread
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
