-+
+-#ifndef MANCHESTER_H
#define MANCHESTER_H

#include <iostream>
#include <vector>
#include <string>
#include <bitset>

using namespace std;

class Manchester {
public:
    // Manchester encoding: 0 -> 01, 1 -> 10
    static string encode(const string& data) {
        string encoded;
        for (char bit : data) {
            if (bit == '0') {
                encoded += "01";
            } else if (bit == '1') {
                encoded += "10";
            }
        }
        return encoded;
    }
    
    // Manchester decoding: 01 -> 0, 10 -> 1
    static string decode(const string& encoded) {
        string decoded;
        for (size_t i = 0; i < encoded.length(); i += 2) {
            if (i + 1 < encoded.length()) {
                if (encoded[i] == '0' && encoded[i+1] == '1') {
                    decoded += '0';
                } else if (encoded[i] == '0' && encoded[i+1] == '0') {
                    // Invalid Manchester encoding - error detected
                    decoded += '0';  // Try to recover
                } else if (encoded[i] == '1' && encoded[i+1] == '0') {
                    decoded += '1';
                } else if (encoded[i] == '1' && encoded[i+1] == '1') {
                    // Invalid Manchester encoding - error detected
                    decoded += '1';  // Try to recover
                }
            }
        }
        return decoded;
    }
    
    // Encode byte vector
    static string encodeBytes(const vector<uint8_t>& data) {
        string bitString;
        for (uint8_t byte : data) {
            bitset<8> bits(byte);
            bitString += bits.to_string();
        }
        return encode(bitString);
    }
    
    // Decode to byte vector
    static vector<uint8_t> decodeToBytes(const string& encoded) {
        string decoded = decode(encoded);
        vector<uint8_t> result;
        
        for (size_t i = 0; i < decoded.length(); i += 8) {
            if (i + 8 <= decoded.length()) {
                bitset<8> bits(decoded.substr(i, 8));
                result.push_back((uint8_t)bits.to_ulong());
            }
        }
        return result;
    }
    
    // Display encoded data
    static void displayEncoded(const string& label, const string& encoded) {
        cout << label << " (length=" << encoded.length() << "): ";
        for (size_t i = 0; i < min(encoded.length(), (size_t)64); i++) {
            cout << encoded[i];
            if ((i + 1) % 16 == 0) cout << " ";
        }
        if (encoded.length() > 64) {
            cout << "...";
        }
        cout << endl;
    }
};

#endif // MANCHESTER_H
