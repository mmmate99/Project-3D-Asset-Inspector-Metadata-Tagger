#include "BinaryExporter.h"
#include "HashCalculator.h"
#include "../common/Utils.h"
#include <cstring>
#include <iostream>

namespace AssetInspector {

BinaryExporter::BinaryExporter(const ExportOptions& options) 
    : m_options(options) {
    std::filesystem::create_directories(m_options.outputDirectory);
}

BuildResult BinaryExporter::Export(const Asset& asset, const std::string& outputPath) {
    BuildResult result;
    result.success = false;
    result.buildTime = std::chrono::system_clock::now();
    
    try {
        // Output path meghatározása
        std::string finalOutputPath = outputPath;
        if (finalOutputPath.empty()) {
            finalOutputPath = m_options.outputDirectory + asset.fileName + ".a3mi";
        }
        
        // Header összeállítása
        BinaryHeader header;
        memcpy(header.magic, "A3MI", 4);
        header.version = 1;
        strcpy(header.assetId, asset.id.c_str());
        
        // Adatok sorosítása
        auto metadataData = SerializeMetadata(asset.metadata);
        auto meshData = SerializeMeshData(asset.meshData);
        auto depData = SerializeDependencies(asset.dependencies);
        
        header.metadataSize = static_cast<uint32_t>(metadataData.size());
        header.meshDataSize = static_cast<uint32_t>(meshData.size());
        header.dependencyCount = static_cast<uint32_t>(asset.dependencies.size());
        
        // Teljes adatcsomag összeállítása
        std::vector<uint8_t> finalData;
        auto headerData = SerializeHeader(header);
        finalData.insert(finalData.end(), headerData.begin(), headerData.end());
        finalData.insert(finalData.end(), metadataData.begin(), metadataData.end());
        finalData.insert(finalData.end(), meshData.begin(), meshData.end());
        finalData.insert(finalData.end(), depData.begin(), depData.end());
        
        header.totalSize = static_cast<uint32_t>(finalData.size());
        
        // Header újraírása a teljes mérettel
        headerData = SerializeHeader(header);
        memcpy(finalData.data(), headerData.data(), headerData.size());
        
        // Fájl írása
        if (WriteToFile(finalOutputPath, finalData)) {
            result.success = true;
            result.outputPath = finalOutputPath;
        } else {
            result.errorMessage = "Failed to write file: " + finalOutputPath;
        }
        
    } catch (const std::exception& e) {
        result.errorMessage = "Export error: " + std::string(e.what());
    }
    
    return result;
}

std::vector<BuildResult> BinaryExporter::ExportBatch(const std::vector<Asset>& assets) {
    std::vector<BuildResult> results;
    for (const auto& asset : assets) {
        results.push_back(Export(asset));
    }
    return results;
}

void BinaryExporter::SetOptions(const ExportOptions& options) {
    m_options = options;
}

std::string BinaryExporter::GetFileExtension() {
    return ".a3mi";
}

std::vector<uint8_t> BinaryExporter::SerializeMetadata(const Metadata& metadata) {
    std::string json = HashCalculator::MetadataToJSON(metadata);
    return std::vector<uint8_t>(json.begin(), json.end());
}

std::vector<uint8_t> BinaryExporter::SerializeMeshData(const MeshData& meshData) {
    std::vector<uint8_t> data;
    
    // Vertex count
    uint32_t vertexCount = meshData.vertexCount();
    data.insert(data.end(), 
                reinterpret_cast<uint8_t*>(&vertexCount),
                reinterpret_cast<uint8_t*>(&vertexCount) + sizeof(uint32_t));
    
    // Vertices
    for (const auto& vertex : meshData.vertices) {
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.position.x),
                    reinterpret_cast<const uint8_t*>(&vertex.position.x) + sizeof(float));
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.position.y),
                    reinterpret_cast<const uint8_t*>(&vertex.position.y) + sizeof(float));
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.position.z),
                    reinterpret_cast<const uint8_t*>(&vertex.position.z) + sizeof(float));
        
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.normal.x),
                    reinterpret_cast<const uint8_t*>(&vertex.normal.x) + sizeof(float));
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.normal.y),
                    reinterpret_cast<const uint8_t*>(&vertex.normal.y) + sizeof(float));
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.normal.z),
                    reinterpret_cast<const uint8_t*>(&vertex.normal.z) + sizeof(float));
        
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.u),
                    reinterpret_cast<const uint8_t*>(&vertex.u) + sizeof(float));
        data.insert(data.end(), 
                    reinterpret_cast<const uint8_t*>(&vertex.v),
                    reinterpret_cast<const uint8_t*>(&vertex.v) + sizeof(float));
    }
    
    // Index count
    uint32_t indexCount = meshData.indexCount();
    data.insert(data.end(), 
                reinterpret_cast<uint8_t*>(&indexCount),
                reinterpret_cast<uint8_t*>(&indexCount) + sizeof(uint32_t));
    
    // Indices
    for (uint32_t index : meshData.indices) {
        data.insert(data.end(), 
                    reinterpret_cast<uint8_t*>(&index),
                    reinterpret_cast<uint8_t*>(&index) + sizeof(uint32_t));
    }
    
    return data;
}

std::vector<uint8_t> BinaryExporter::SerializeDependencies(const std::vector<AssetID>& dependencies) {
    std::vector<uint8_t> data;
    
    uint32_t count = static_cast<uint32_t>(dependencies.size());
    data.insert(data.end(), 
                reinterpret_cast<uint8_t*>(&count),
                reinterpret_cast<uint8_t*>(&count) + sizeof(uint32_t));
    
    for (const auto& depId : dependencies) {
        data.insert(data.end(), depId.begin(), depId.end());
        data.push_back('\0'); // Null terminator
    }
    
    return data;
}

std::vector<uint8_t> BinaryExporter::SerializeHeader(const BinaryHeader& header) {
    std::vector<uint8_t> data;
    const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&header);
    data.insert(data.end(), ptr, ptr + sizeof(BinaryHeader));
    return data;
}

bool BinaryExporter::WriteToFile(const std::string& path, const std::vector<uint8_t>& data) {
    return Utils::WriteFileBinary(path, data);
}

} // namespace AssetInspector