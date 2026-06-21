#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <array>

namespace AssetInspector {

class SHA256 {
public:
    SHA256();
    void Update(const uint8_t* data, size_t length);
    void Update(const std::string& data);
    void Update(const std::vector<uint8_t>& data);
    std::array<uint8_t, 32> Finalize();
    
    static std::array<uint8_t, 32> Hash(const std::string& data);
    static std::array<uint8_t, 32> HashFile(const std::string& filePath);
    static std::string ToHexString(const std::array<uint8_t, 32>& hash);

private:
    uint32_t h[8];
    uint8_t buffer[64];
    uint64_t bitLen;
    uint32_t bufferLen;
    
    void Transform(const uint8_t data[64]);
    void PadAndFinalize();
    
    static uint32_t Ch(uint32_t x, uint32_t y, uint32_t z);
    static uint32_t Maj(uint32_t x, uint32_t y, uint32_t z);
    static uint32_t Sigma0(uint32_t x);
    static uint32_t Sigma1(uint32_t x);
    static uint32_t sigma0(uint32_t x);
    static uint32_t sigma1(uint32_t x);
};

} // namespace AssetInspector