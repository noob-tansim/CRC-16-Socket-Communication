#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <string>
#include <cstring>
#include "crc16.h"
#include "manchester.h"

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 8080
#define BUFFER_SIZE 4096

class Receiver {
private:
    SOCKET clientSocket;
    WSADATA wsaData;
    
public:
    Receiver() : clientSocket(INVALID_SOCKET) {}
    
    bool initialize() {
        // Initialize Winsock
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            cerr << "WSAStartup failed" << endl;
            return false;
        }
        
        // Create socket
        clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (clientSocket == INVALID_SOCKET) {
            cerr << "Socket creation failed: " << WSAGetLastError() << endl;
            WSACleanup();
            return false;
        }
        
        cout << "Receiver initialized." << endl;
        return true;
    }
    
    bool connectToSender(const string& serverIP = "127.0.0.1") {
        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(PORT);
        serverAddr.sin_addr.s_addr = inet_addr(serverIP.c_str());
        
        cout << "Connecting to sender at " << serverIP << ":" << PORT << "..." << endl;
        
        if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
            cerr << "Connection failed: " << WSAGetLastError() << endl;
            return false;
        }
        
        cout << "Connected to sender!" << endl;
        return true;
    }
    
    bool receiveData() {
        cout << "\n========== RECEIVING DATA ==========" << endl;
        
        // Receive length first
        uint32_t length;
        int bytesReceived = recv(clientSocket, (char*)&length, sizeof(length), 0);
        if (bytesReceived <= 0) {
            if (bytesReceived == 0) {
                cout << "Sender closed connection." << endl;
            } else {
                cerr << "Failed to receive length: " << WSAGetLastError() << endl;
            }
            return false;
        }
        
        cout << "Expecting " << length << " bits of encoded data..." << endl;
        
        // Receive encoded data
        string encoded;
        encoded.resize(length);
        
        size_t totalReceived = 0;
        while (totalReceived < length) {
            bytesReceived = recv(clientSocket, &encoded[totalReceived], length - totalReceived, 0);
            if (bytesReceived <= 0) {
                cerr << "Failed to receive data" << endl;
                return false;
            }
            totalReceived += bytesReceived;
        }
        
        Manchester::displayEncoded("Received Manchester encoded", encoded);
        
        // Manchester decoding
        string decoded = Manchester::decode(encoded);
        cout << "Decoded bit string length: " << decoded.length() << " bits" << endl;
        
        // Convert to bytes
        vector<uint8_t> data = CRC16::fromBitString(decoded);
        cout << "Received data size: " << data.size() << " bytes" << endl;
        
        if (data.size() < 2) {
            cerr << "Error: Data too short to contain CRC" << endl;
            return false;
        }
        
        // Extract CRC
        uint16_t receivedCRC = ((uint16_t)data[data.size() - 2] << 8) | data[data.size() - 1];
        cout << "Received CRC-16: 0x" << hex << receivedCRC << dec << endl;
        
        // Remove CRC from data
        vector<uint8_t> messageData(data.begin(), data.end() - 2);
        
        // Display received data
        CRC16::displayBits("Received Data + CRC", data);
        
        // Calculate CRC
        uint16_t calculatedCRC = CRC16::calculateCRC(messageData);
        cout << "Calculated CRC-16: 0x" << hex << calculatedCRC << dec << endl;
        
        // Verify CRC
        bool crcValid = CRC16::verifyCRC(messageData, receivedCRC);
        
        if (crcValid) {
            cout << "✓ CRC VERIFICATION PASSED - No errors detected!" << endl;
            
            // Convert to string and display
            string message(messageData.begin(), messageData.end());
            cout << "Received Message: " << message << endl;
        } else {
            cout << "✗ CRC VERIFICATION FAILED - Errors detected!" << endl;
            cout << "Data may be corrupted." << endl;
        }
        
        cout << "====================================" << endl;
        return true;
    }
    
    void cleanup() {
        if (clientSocket != INVALID_SOCKET) {
            closesocket(clientSocket);
        }
        WSACleanup();
    }
    
    ~Receiver() {
        cleanup();
    }
};

int main() {
    Receiver receiver;
    
    if (!receiver.initialize()) {
        return 1;
    }
    
    if (!receiver.connectToSender()) {
        return 1;
    }
    
    cout << "\nWaiting for data from sender..." << endl;
    
    while (true) {
        if (!receiver.receiveData()) {
            break;
        }
    }
    
    cout << "Receiver shutting down..." << endl;
    return 0;
}
