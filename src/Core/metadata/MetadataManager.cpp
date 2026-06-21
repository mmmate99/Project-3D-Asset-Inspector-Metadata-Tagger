#include "MetadataManager.h"
#include "../common/Utils.h"
#include "../pipeline/HashCalculator.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

namespace AssetInspector {

MetadataManager* MetadataManager::GetInstance() {
    static MetadataManager instance;
    return &instance;
}

MetadataManager::MetadataManager() {
    m_metadataDirectory = "metadata/";
    EnsureMetadataDirectory();
}

MetadataManager::~MetadataManager() {
    // Cache mentése
    for (const auto& [id, metadata] : m_metadataCache) {
        SaveToDisk(id, metadata);
    }
}

bool MetadataManager::SaveMetadata(const AssetID& assetId, const Metadata& metadata) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // Validáció
    if (!ValidateMetadata(metadata)) {
        return false;
    }
    
    // Cache frissítése
    m_metadataCache[assetId] = metadata;
    
    // Mentés lemezre
    return SaveToDisk(assetId, metadata);
}

Metadata MetadataManager::LoadMetadata(const AssetID& assetId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // Cache ellenőrzés
    auto it = m_metadataCache.find(assetId);
    if (it != m_metadataCache.end()) {
        return it->second;
    }
    
    // Betöltés lemezről
    Metadata metadata;
    if (LoadFromDisk(assetId, metadata)) {
        const_cast<MetadataManager*>(this)->m_metadataCache[assetId] = metadata;
        return metadata;
    }
    
    // Alapértelmezett metadata
    return Metadata{};
}

bool MetadataManager::DeleteMetadata(const AssetID& assetId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    m_metadataCache.erase(assetId);
    
    std::string filePath = GetMetadataFilePath(assetId);
    if (Utils::FileExists(filePath)) {
        return std::filesystem::remove(filePath);
    }
    return true;
}

bool MetadataManager::HasMetadata(const AssetID& assetId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_metadataCache.find(assetId);
    if (it != m_metadataCache.end()) {
        return true;
    }
    
    std::string filePath = GetMetadataFilePath(assetId);
    return Utils::FileExists(filePath);
}

bool MetadataManager::SaveMetadataBatch(const std::unordered_map<AssetID, Metadata>& metadataMap) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    bool allSuccess = true;
    for (const auto& [id, metadata] : metadataMap) {
        if (!ValidateMetadata(metadata)) {
            allSuccess = false;
            continue;
        }
        m_metadataCache[id] = metadata;
        if (!SaveToDisk(id, metadata)) {
            allSuccess = false;
        }
    }
    return allSuccess;
}

std::unordered_map<AssetID, Metadata> MetadataManager::LoadAllMetadata() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::unordered_map<AssetID, Metadata> result;
    
    for (const auto& entry : std::filesystem::directory_iterator(m_metadataDirectory)) {
        if (entry.path().extension() == ".meta.json") {
            std::string filename = entry.path().filename().string();
            // Fájlnévből asset ID kinyerése
            size_t pos = filename.find(".meta.json");
            if (pos != std::string::npos) {
                AssetID id = filename.substr(0, pos);
                Metadata metadata;
                if (LoadFromDisk(id, metadata)) {
                    result[id] = metadata;
                }
            }
        }
    }
    
    return result;
}

std::string MetadataManager::GetMetadataFilePath(const AssetID& assetId) const {
    return m_metadataDirectory + assetId + ".meta.json";
}

bool MetadataManager::ImportMetadataFromFile(const std::string& filePath, const AssetID& assetId) {
    if (!Utils::FileExists(filePath)) {
        return false;
    }
    
    std::string json = Utils::ReadFileText(filePath);
    Metadata metadata = HashCalculator::ParseMetadataFromJSON(json);
    
    return SaveMetadata(assetId, metadata);
}

bool MetadataManager::ExportMetadataToFile(const AssetID& assetId, const std::string& filePath) const {
    Metadata metadata = LoadMetadata(assetId);
    std::string json = HashCalculator::MetadataToJSON(metadata);
    return Utils::WriteFileText(filePath, json);
}

bool MetadataManager::ValidateMetadata(const Metadata& metadata) const {
    // Collision type ellenőrzés
    auto it = std::find(m_collisionTypes.begin(), m_collisionTypes.end(), metadata.collisionType);
    if (it == m_collisionTypes.end()) {
        return false;
    }
    
    // Physical material ellenőrzés
    it = std::find(m_physicalMaterials.begin(), m_physicalMaterials.end(), metadata.physicalMaterial);
    if (it == m_physicalMaterials.end()) {
        return false;
    }
    
    // Értékek ellenőrzése
    if (metadata.mass < 0.0f || metadata.mass > 10000.0f) {
        return false;
    }
    if (metadata.friction < 0.0f || metadata.friction > 1.0f) {
        return false;
    }
    if (metadata.restitution < 0.0f || metadata.restitution > 1.0f) {
        return false;
    }
    if (metadata.lodLevel < 0 || metadata.lodLevel > 4) {
        return false;
    }
    
    return true;
}

std::vector<std::string> MetadataManager::GetAvailableCollisionTypes() const {
    return m_collisionTypes;
}

std::vector<std::string> MetadataManager::GetAvailablePhysicalMaterials() const {
    return m_physicalMaterials;
}

bool MetadataManager::LoadFromDisk(const AssetID& assetId, Metadata& outMetadata) const {
    std::string filePath = GetMetadataFilePath(assetId);
    if (!Utils::FileExists(filePath)) {
        return false;
    }
    
    std::string json = Utils::ReadFileText(filePath);
    outMetadata = HashCalculator::ParseMetadataFromJSON(json);
    return true;
}

bool MetadataManager::SaveToDisk(const AssetID& assetId, const Metadata& metadata) const {
    EnsureMetadataDirectory();
    
    std::string filePath = GetMetadataFilePath(assetId);
    std::string json = HashCalculator::MetadataToJSON(metadata);
    
    return Utils::WriteFileText(filePath, json);
}

bool MetadataManager::EnsureMetadataDirectory() const {
    try {
        std::filesystem::create_directories(m_metadataDirectory);
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to create metadata directory: " << e.what() << std::endl;
        return false;
    }
}

} // namespace AssetInspector