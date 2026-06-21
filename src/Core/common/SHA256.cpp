#include "SHA256.h"
#include <fstream>
#include <cstring>
#include <iomanip>
#include <sstream>

namespace AssetInspector {

const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

SHA256::SHA256() {
    h[0] = 0x6a09e667;
    h[1] = 0xbb67ae85;
    h[2] = 0x3c6ef372;
    h[3] = 0xa54ff53a;
    h[4] = 0x510e527f;
    h[5] = 0x9b05688c;
    h[6] = 0x1f83d9ab;
    h[7] = 0x5be0cd19;
    bitLen = 0;
    bufferLen = 0;
}

void SHA256::Update(const uint8_t* data, size_t length) {
    for (size_t i = 0; i < length; i++) {
        buffer[bufferLen++] = data[i];
        if (bufferLen == 64) {
            Transform(buffer);
            bitLen += 512;
            bufferLen = 0;
        }
    }
}

void SHA256::Update(const std::string& data) {
    Update(reinterpret_cast<const uint8_t*>(data.c_str()), data.length());
}

void SHA256::Update(const std::vector<uint8_t>& data) {
    Update(data.data(), data.size());
}

void SHA256::Transform(const uint8_t data[64]) {
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
    uint32_t e = h[4], f = h[5], g = h[6], h8 = h[7];
    uint32_t w[64];
    
    for (int i = 0; i < 16; i++) {
        w[i] = (data[i * 4] << 24) | (data[i * 4 + 1] << 16) | 
               (data[i * 4 + 2] << 8) | (data[i * 4 + 3]);
    }
    
    for (int i = 16; i < 64; i++) {
        w[i] = sigma1(w[i - 2]) + w[i - 7] + sigma0(w[i - 15]) + w[i - 16];
    }
    
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h8 + Sigma1(e) + Ch(e, f, g) + K[i] + w[i];
        uint32_t t2 = Sigma0(a) + Maj(a, b, c);
        h8 = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
    h[5] += f;
    h[6] += g;
    h[7] += h8;
}

void SHA256::PadAndFinalize() {
    bitLen += bufferLen * 8;
    size_t padLen = (bufferLen < 56) ? (56 - bufferLen) : (120 - bufferLen);
    uint8_t* pad = new uint8_t[padLen + 8];
    
    pad[0] = 0x80;
    for (size_t i = 1; i < padLen; i++) pad[i] = 0;
    
    for (size_t i = 0; i < 8; i++) {
        pad[padLen + i] = (bitLen >> (56 - i * 8)) & 0xFF;
    }
    
    Update(pad, padLen + 8);
    delete[] pad;
}

std::array<uint8_t, 32> SHA256::Finalize() {
    PadAndFinalize();
    
    std::array<uint8_t, 32> result;
    for (int i = 0; i < 8; i++) {
        result[i * 4] = (h[i] >> 24) & 0xFF;
        result[i * 4 + 1] = (h[i] >> 16) & 0xFF;
        result[i * 4 + 2] = (h[i] >> 8) & 0xFF;
        result[i * 4 + 3] = h[i] & 0xFF;
    }
    
    return result;
}

std::array<uint8_t, 32> SHA256::Hash(const std::string& data) {
    SHA256 sha;
    sha.Update(data);
    return sha.Finalize();
}

std::array<uint8_t, 32> SHA256::HashFile(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return {};
    
    SHA256 sha;
    char buffer[4096];
    while (file.read(buffer, sizeof(buffer))) {
        sha.Update(reinterpret_cast<uint8_t*>(buffer), file.gcount());
    }
    sha.Update(reinterpret_cast<uint8_t*>(buffer), file.gcount());
    
    return sha.Finalize();
}

std::string SHA256::ToHexString(const std::array<uint8_t, 32>& hash) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (uint8_t byte : hash) {
        ss << std::setw(2) << static_cast<int>(byte);
    }
    return ss.str();
}

uint32_t SHA256::Ch(uint32_t x, uint32_t y, uint32_t z) {
    return (x & y) ^ (~x & z);
}

uint32_t SHA256::Maj(uint32_t x, uint32_t y, uint32_t z) {
    return (x & y) ^ (x & z) ^ (y & z);
}

uint32_t SHA256::Sigma0(uint32_t x) {
    return (x >> 2) | (x << 30) ^ (x >> 13) | (x << 19) ^ (x >> 22) | (x << 10);
}

uint32_t SHA256::Sigma1(uint32_t x) {
    return (x >> 6) | (x << 26) ^ (x >> 11) | (x << 21) ^ (x >> 25) | (x << 7);
}

uint32_t SHA256::sigma0(uint32_t x) {
    return (x >> 7) | (x << 25) ^ (x >> 18) | (x << 14) ^ (x >> 3);
}

uint32_t SHA256::sigma1(uint32_t x) {
    return (x >> 17) | (x << 15) ^ (x >> 19) | (x << 13) ^ (x >> 10);
}

} // namespace AssetInspector