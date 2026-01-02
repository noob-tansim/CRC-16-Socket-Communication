#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <string>
#include <cstring>
#include <random>
#include <chrono>
#include <thread>
#include "crc16.h"
#include "manchester.h"

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 8080
#define BUFFER_SIZE 4096

class TestSender {
private:
    SOCKET serverSocket;
    SOCKET clientSocket;
    WSADATA wsaData;
    
public:
    TestSender() : serverSocket(INVALID_SOCKET), clientSocket(INVALID_SOCKET) {}
    
    bool initialize() {
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            cerr << "WSAStartup failed" << endl;
            return false;
        }
        
        serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (serverSocket == INVALID_SOCKET) {
            cerr << "Socket creation failed" << endl;
            WSACleanup();
            return false;
        }
        
        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(PORT);
        
        if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
            cerr << "Bind failed" << endl;
            closesocket(serverSocket);
            WSACleanup();
            return false;
        }
        
        if (listen(serverSocket, 1) == SOCKET_ERROR) {
            cerr << "Listen failed" << endl;
            closesocket(serverSocket);
            WSACleanup();
            return false;
        }
        
        cout << "Test Sender initialized. Waiting for receiver on port " << PORT << "..." << endl;
        return true;
    }
    
    bool waitForConnection() {
        clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET) {
            cerr << "Accept failed" << endl;
            return false;
        }
        cout << "Receiver connected!" << endl;
        return true;
    }
    
    // Introduce errors at bit level
    string injectErrors(const string& encoded, const string& errorType, int errorParam = 0) {
        string corrupted = encoded;
        
        if (errorType == "single") {
            // Single bit error
            int pos = corrupted.length() / 2;  // Error in middle
            cout << "Injecting SINGLE BIT ERROR at position " << pos << endl;
            corrupted[pos] = (corrupted[pos] == '0') ? '1' : '0';
            
        } else if (errorType == "two_isolated") {
            // Two isolated single bit errors
            int pos1 = corrupted.length() / 4;
            int pos2 = 3 * corrupted.length() / 4;
            cout << "Injecting TWO ISOLATED BIT ERRORS at positions " << pos1 << " and " << pos2 << endl;
            corrupted[pos1] = (corrupted[pos1] == '0') ? '1' : '0';
            corrupted[pos2] = (corrupted[pos2] == '0') ? '1' : '0';
            
        } else if (errorType == "odd") {
            // Odd number of errors (3 errors)
            int pos1 = corrupted.length() / 5;
            int pos2 = 2 * corrupted.length() / 5;
            int pos3 = 4 * corrupted.length() / 5;
            cout << "Injecting ODD NUMBER OF ERRORS (3 bits) at positions " << pos1 << ", " << pos2 << ", and " << pos3 << endl;
            corrupted[pos1] = (corrupted[pos1] == '0') ? '1' : '0';
            corrupted[pos2] = (corrupted[pos2] == '0') ? '1' : '0';
            corrupted[pos3] = (corrupted[pos3] == '0') ? '1' : '0';
            
        } else if (errorType == "burst") {
            // Burst error of specified size
            int burstSize = errorParam;
            int startPos = corrupted.length() / 3;
            cout << "Injecting BURST ERROR of size " << burstSize << " bits starting at position " << startPos << endl;
            
            for (int i = 0; i < burstSize && (startPos + i) < corrupted.length(); i++) {
                corrupted[startPos + i] = (corrupted[startPos + i] == '0') ? '1' : '0';
            }
        }
        
        return corrupted;
    }
    
    bool sendTestData(const string& message, const string& testCase, int errorParam = 0) {
        cout << "\n========================================" << endl;
        cout << "TEST CASE: " << testCase << endl;
        cout << "========================================" << endl;
        cout << "Original Message: " << message << endl;
        
        // Convert message to bytes
        vector<uint8_t> data(message.begin(), message.end());
        
        // Calculate CRC-16
        uint16_t crc = CRC16::calculateCRC(data);
        cout << "Calculated CRC-16: 0x" << hex << crc << dec << endl;
        
        // Append CRC to data
        data.push_back((crc >> 8) & 0xFF);
        data.push_back(crc & 0xFF);
        
        // Convert to bit string
        string bitString = CRC16::toBitString(data);
        
        // Manchester encoding
        string encoded = Manchester::encode(bitString);
        cout << "Encoded length: " << encoded.length() << " bits" << endl;
        
        // Inject errors based on test case
        string transmitted = encoded;
        if (testCase == "single") {
            transmitted = injectErrors(encoded, "single");
        } else if (testCase == "two_isolated") {
            transmitted = injectErrors(encoded, "two_isolated");
        } else if (testCase == "odd") {
            transmitted = injectErrors(encoded, "odd");
        } else if (testCase == "burst") {
            transmitted = injectErrors(encoded, "burst", errorParam);
        } else if (testCase == "no_error") {
            cout << "No error injection - clean transmission" << endl;
        }
        
        // Send length first
        uint32_t length = transmitted.length();
        if (send(clientSocket, (char*)&length, sizeof(length), 0) == SOCKET_ERROR) {
            cerr << "Failed to send length" << endl;
            return false;
        }
        
        // Send transmitted data
        if (send(clientSocket, transmitted.c_str(), transmitted.length(), 0) == SOCKET_ERROR) {
            cerr << "Failed to send data" << endl;
            return false;
        }
        
        cout << "Data transmitted!" << endl;
        cout << "========================================" << endl;
        
        // Wait a bit for receiver to process
        this_thread::sleep_for(chrono::milliseconds(500));
        
        return true;
    }
    
    void cleanup() {
        if (clientSocket != INVALID_SOCKET) {
            closesocket(clientSocket);
        }
        if (serverSocket != INVALID_SOCKET) {
            closesocket(serverSocket);
        }
        WSACleanup();
    }
    
    ~TestSender() {
        cleanup();
    }
};

int main() {
    TestSender sender;
    
    if (!sender.initialize()) {
        return 1;
    }
    
    if (!sender.waitForConnection()) {
        return 1;
    }
    
    cout << "\n*******************************************" << endl;
    cout << "* CRC-16 ERROR DETECTION TEST SUITE      *" << endl;
    cout << "* With Manchester Encoding                *" << endl;
    cout << "*******************************************" << endl;
    
    string testMessage = "Hello CRC16 Test!";
    
    // Test Case i) Single bit error detection
    sender.sendTestData(testMessage, "single");
    
    // Test Case ii) Two isolated single bit error detection
    sender.sendTestData(testMessage, "two_isolated");
    
    // Test Case iii) Odd number of errors
    sender.sendTestData(testMessage, "odd");
    
    // Test Case iv) Burst error of size 8
    sender.sendTestData(testMessage, "burst", 8);
    
    // Test Case iv) Burst error of size 17
    sender.sendTestData(testMessage, "burst", 17);
    
    // Test Case iv) Burst error of size 22
    sender.sendTestData(testMessage, "burst", 22);
    
    // Bonus: No error (should pass)
    sender.sendTestData(testMessage, "no_error");
    
    cout << "\n*******************************************" << endl;
    cout << "* ALL TEST CASES COMPLETED                *" << endl;
    cout << "*******************************************" << endl;
    
    return 0;
}
