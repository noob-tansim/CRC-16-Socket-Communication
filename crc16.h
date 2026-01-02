#ifndef CRC16_H
#define CRC16_H

#include <iostream>
#include <vector>
#include <string>
#include <bitset>
#include <cstring>

using namespace std;

// CRC-16-CCITT polynomial: x^16 + x^12 + x^5 + 1
// Binary: 1 0001 0000 0010 0001 (0x11021)
// For calculation we use: 0x1021 (without the leading 1)
const uint16_t CRC16_POLY = 0x1021;

class CRC16 {
public:
    // Calculate CRC-16 for data
    static uint16_t calculateCRC(const vector<uint8_t>& data) {
        uint16_t crc = 0xFFFF;  // Initial value
        
        for (size_t i = 0; i < data.size(); i++) {
            crc ^= (uint16_t)data[i] << 8;
            
            for (int j = 0; j < 8; j++) {
                if (crc & 0x8000) {
                    crc = (crc << 1) ^ CRC16_POLY;
                } else {
                    crc <<= 1;
                }
            }
        }
        
        return crc;
    }
    
    // Verify CRC-16
    static bool verifyCRC(const vector<uint8_t>& data, uint16_t receivedCRC) {
        uint16_t calculatedCRC = calculateCRC(data);
        return (calculatedCRC == receivedCRC);
    }
    
    // Convert data to bit string
    static string toBitString(const vector<uint8_t>& data) {
        string result;
        for (size_t i = 0; i < data.size(); i++) {
            bitset<8> bits(data[i]);
            result += bits.to_string();
        }
        return result;
    }
    
    // Convert bit string to bytes
    static vector<uint8_t> fromBitString(const string& bitStr) {
        vector<uint8_t> result;
        for (size_t i = 0; i < bitStr.length(); i += 8) {
            if (i + 8 <= bitStr.length()) {
                bitset<8> bits(bitStr.substr(i, 8));
                result.push_back((uint8_t)bits.to_ulong());
            }
        }
        return result;
    }
    
    // Display bits
    static void displayBits(const string& label, const vector<uint8_t>& data) {
        cout << label << ": ";
        for (size_t i = 0; i < data.size(); i++) {
            bitset<8> bits(data[i]);
            cout << bits << " ";
        }
        cout << endl;
    }
};

#endif // CRC16_H
