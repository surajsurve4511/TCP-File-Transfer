#include <cstring>
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

uint64_t ntohll(uint64_t val) {
    if (htonl(1) == 1) return val;
    return ((uint64_t)ntohl(val & 0xFFFFFFFF) << 32) | ntohl(val >> 32);
}

int recvAll(SOCKET s, char* buf, int len) {
    int total = 0;
    while (total < len) {
        int received = recv(s, buf + total, len - total, 0);
        if (received <= 0) return -1;
        total += received;
    }
    return total;
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Error: WSAStartup failed" << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cerr << "Error: Failed to create socket" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR) {
        cerr << "Error: Bind failed" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR) {
        cerr << "Error: Listen failed" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server listening on port 8080..." << endl;

    while (true) {
        SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket == INVALID_SOCKET) {
            cerr << "Error: Accept failed" << endl;
            continue;
        }

        uint32_t nameLength;
        if (recvAll(clientSocket, (char*)&nameLength, sizeof(nameLength)) < 0) {
            cerr << "Error: Failed to receive file name length" << endl;
            closesocket(clientSocket);
            continue;
        }
        nameLength = ntohl(nameLength);

        char* fileName = new char[nameLength + 1];
        if (recvAll(clientSocket, fileName, nameLength) < 0) {
            cerr << "Error: Failed to receive file name" << endl;
            delete[] fileName;
            closesocket(clientSocket);
            continue;
        }
        fileName[nameLength] = '\0';
        string savedName(fileName);

        uint64_t fileSize;
        if (recvAll(clientSocket, (char*)&fileSize, sizeof(fileSize)) < 0) {
            cerr << "Error: Failed to receive file size" << endl;
            delete[] fileName;
            closesocket(clientSocket);
            continue;
        }
        fileSize = ntohll(fileSize);

        cout << "Receiving: " << savedName << " (" << fileSize / (1024*1024) << " MB)" << endl;

        ofstream file("received_" + savedName, ios::binary);
        if (!file.is_open()) {
            cerr << "Error: Could not open file for writing" << endl;
            delete[] fileName;
            closesocket(clientSocket);
            continue;
        }

        char buffer[65536];
        uint64_t bytesReceived = 0;
        while (bytesReceived < fileSize) {
            int bytesToReceive = (int)min((uint64_t)sizeof(buffer), fileSize - bytesReceived);
            int received = recv(clientSocket, buffer, bytesToReceive, 0);
            if (received <= 0) {
                cerr << "Error: Failed to receive file content" << endl;
                break;
            }
            file.write(buffer, received);
            bytesReceived += received;
            if (bytesReceived % (100 * 1024 * 1024) < (uint64_t)received) {
                cout << "  Progress: " << bytesReceived / (1024*1024) << " MB received" << endl;
            }
        }

        file.close();
        delete[] fileName;
        closesocket(clientSocket);

        if (bytesReceived == fileSize)
            cout << "File received successfully: " << savedName << endl;
        else
            cerr << "Warning: Transfer incomplete for " << savedName << endl;
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
