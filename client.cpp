#include <cstring>
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <cstdio>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

uint64_t htonll(uint64_t val) {
    if (htonl(1) == 1) return val;
    return ((uint64_t)htonl(val & 0xFFFFFFFF) << 32) | htonl(val >> 32);
}

int main() {
   cout << "[*] Initializing Winsock..." << endl;
   WSADATA wsaData;
   if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
       cerr << "Error: WSAStartup failed" << endl;
       return 1;
   }
   cout << "[+] Winsock initialized successfully" << endl;

   cout << "[*] Creating socket..." << endl;
   SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
   if (clientSocket == INVALID_SOCKET) {
       cerr << "Error: Failed to create socket" << endl;
       WSACleanup();
       return 1;
   }
   cout << "[+] Socket created" << endl;

   sockaddr_in serverAddress;
   serverAddress.sin_family = AF_INET;
   serverAddress.sin_port = htons(8080);
   serverAddress.sin_addr.s_addr = inet_addr("192.168.45.186");
   cout << "[*] Connecting to server 192.168.45.186:8080..." << endl;
   if (connect(clientSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR) {
       cerr << "Error....Connection failed" << endl;
       closesocket(clientSocket);
       WSACleanup();
       return 1;
   }
   cout << "[+] Connected to server!" << endl;

   string filePath;
   cout << "\nEnter file path to send: ";
   getline(cin, filePath);

   cout << "[*] Opening file..." << endl;
   ifstream file(filePath, ios::binary);
   if (!file.is_open()) {
       cerr << "Error: Could not open file " << filePath << endl;
       closesocket(clientSocket);
       WSACleanup();
       return 1;
   }
   FILE* fp = fopen(filePath.c_str(), "rb");
   fseeko64(fp, 0, SEEK_END);
   long long fileSize = ftello64(fp);
   fclose(fp);
   long long originalSize = fileSize;
   string fileName = filePath.substr(filePath.find_last_of("/\\") + 1);

   cout << "[+] File opened: " << fileName << endl;
   cout << "[+] File size: " << fileSize << " bytes (" << fileSize / (1024*1024) << " MB)" << endl;

   cout << "[*] Sending file name to server..." << endl;
   uint32_t nameLength = htonl((uint32_t)fileName.length());
   if (send(clientSocket, (char*)&nameLength, sizeof(nameLength), 0) == SOCKET_ERROR) {
       cerr << "Error.....Failed to send file.." << endl;
       file.close();
       closesocket(clientSocket);
       WSACleanup();
       return 1;
   }
   if (send(clientSocket, fileName.c_str(), (int)fileName.length(), 0) == SOCKET_ERROR) {
       cerr << "Error....Failed to send file name.." << endl;
       file.close();
       closesocket(clientSocket);
       WSACleanup();
       return 1;
   }
   cout << "[+] File name sent" << endl;

   cout << "[*] Sending file size to server..." << endl;
   uint64_t networkFileSize = htonll((uint64_t)fileSize);
   if (send(clientSocket, (char*)&networkFileSize, sizeof(networkFileSize), 0) == SOCKET_ERROR) {
       cerr << "Error...Failed to send file size.." << endl;
       file.close();
       closesocket(clientSocket);
       WSACleanup();
       return 1;
   }
   cout << "[+] File size sent" << endl;

   cout << "[*] Sending file data..." << endl;
   char buffer[65536];
   long long totalSent = 0;
   while (fileSize > 0) {
       int bytesToRead = (int)min((long long)sizeof(buffer), fileSize);
       file.read(buffer, bytesToRead);
       int bytesRead = (int)file.gcount();
       if (send(clientSocket, buffer, bytesRead, 0) == SOCKET_ERROR) {
           cerr << "Error...Failed to send file content.." << endl;
           break;
       }
       fileSize -= bytesRead;
       totalSent += bytesRead;
       int percent = (int)(totalSent * 100 / originalSize);
       if (totalSent % (50 * 1024 * 1024) < (long long)bytesRead) {
           cout << "  [>>] Progress: " << totalSent / (1024*1024) << " / " << originalSize / (1024*1024) << " MB  (" << percent << "%)" << endl;
       }
   }
   file.close();
   closesocket(clientSocket);
   WSACleanup();
   cout << "\n[+] File sent successfully! (" << totalSent / (1024*1024) << " MB transferred)" << endl;
   return 0;
}
