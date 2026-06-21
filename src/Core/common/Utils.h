#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <random>
#include "Types.h"

namespace AssetInspector {
namespace Utils {

    inline std::string GenerateGUID() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 15);
        std::uniform_int_distribution<> dis2(8, 11);
        
        std::stringstream ss;
        ss << std::hex << std::setfill('0');
        for (int i = 0; i < 8; i++) ss << dis(gen);
        ss << "-";
        for (int i = 0; i < 4; i++) ss << dis(gen);
        ss << "-4";
        for (int i = 0; i < 3; i++) ss << dis(gen);
        ss << "-";
        ss << dis2(gen);
        for (int i = 0; i < 3; i++) ss << dis(gen);
        ss << "-";
        for (int i = 0; i < 12; i++) ss << dis(gen);
        return ss.str();
    }

    inline std::string GetFileExtension(const std::string& path) {
        std::filesystem::path fsPath(path);
        return fsPath.extension().string();
    }

    inline std::string GetFileName(const std::string& path) {
        std::filesystem::path fsPath(path);
        return fsPath.filename().string();
    }

    inline std::string GetFileDirectory(const std::string& path) {
        std::filesystem::path fsPath(path);
        return fsPath.parent_path().string();
    }

    inline bool FileExists(const std::string& path) {
        return std::filesystem::exists(path);
    }

    inline std::vector<uint8_t> ReadFileBinary(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return {};
        
        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);
        
        std::vector<uint8_t> buffer(size);
        file.read(reinterpret_cast<char*>(buffer.data()), size);
        return buffer;
    }

    inline std::string ReadFileText(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) return "";
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    inline bool WriteFileBinary(const std::string& path, const std::vector<uint8_t>& data) {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return false;
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        return true;
    }

    inline bool WriteFileText(const std::string& path, const std::string& content) {
        std::ofstream file(path);
        if (!file.is_open()) return false;
        file << content;
        return true;
    }

    inline std::string GetCurrentTimeString() {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    inline AssetType GetAssetTypeFromExtension(const std::string& extension) {
        std::string ext = extension;
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        
        if (ext == ".obj" || ext == ".gltf" || ext == ".glb") {
            return AssetType::Mesh;
        } else if (ext == ".fbx") {
            return AssetType::Mesh;  // FBX alapból Mesh
        } else if (ext == ".png" || ext == ".jpg" || ext == ".tga" || ext == ".bmp") {
            return AssetType::Texture;
        } else if (ext == ".anim") {
            return AssetType::Animation;
        } else if (ext == ".mat") {
            return AssetType::Material;
        }
        return AssetType::Unknown;
    }

} // namespace Utils
} // namespace AssetInspector