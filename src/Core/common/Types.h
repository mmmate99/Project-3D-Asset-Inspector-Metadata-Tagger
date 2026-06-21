#pragma once
#include <string>
#include <vector>
#include <array>
#include <unordered_map>
#include <chrono>
#include <cstdint>

namespace AssetInspector {

using AssetID = std::string;
using Hash = std::array<uint8_t, 32>; // SHA-256

enum class AssetType {
    Unknown,
    Mesh,
    Texture,
    Animation,
    Material
};

enum class ViewMode {
    Wireframe,
    Shaded,
    Both
};

struct Vector3 {
    float x, y, z;
    Vector3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
};

struct Vector2{
    float x, y;
    Vector2(float x = 0, float y = 0) : x(x), y(y) {} 
};

struct Vertex {
    Vector3 position;
    Vector3 normal;
    float u, v;
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::string name;
    uint32_t vertexCount() const { return static_cast<uint32_t>(vertices.size()); }
    uint32_t indexCount() const { return static_cast<uint32_t>(indices.size()); }
};

struct Metadata {
    std::string collisionType;      // "box", "sphere", "mesh", "none"
    std::string physicalMaterial;   // "wood", "metal", "stone", "glass"
    bool isStatic = true;
    int lodLevel = 0;
    float mass = 1.0f;
    std::string customProperties;   // JSON string for extensibility
    
    // Optional: physics properties
    float friction = 0.5f;
    float restitution = 0.3f;
    bool hasCollision = true;
};

struct Asset {
    AssetID id;
    std::string filePath;
    std::string fileName;
    AssetType type = AssetType::Unknown;
    Hash fileHash;
    MeshData meshData;
    Metadata metadata;
    std::vector<AssetID> dependencies;
    std::chrono::system_clock::time_point lastModified;
    std::chrono::system_clock::time_point importedDate;
    bool isValid = false;
};

struct BuildResult {
    bool success;
    std::string errorMessage;
    std::string outputPath;
    std::chrono::system_clock::time_point buildTime;
};

} // namespace AssetInspector