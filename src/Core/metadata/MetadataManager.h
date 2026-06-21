#pragma once
#include "../common/Types.h"
#include <unordered_map>
#include <mutex>
#include <string>

namespace AssetInspector {

class MetadataManager {
public:
    static MetadataManager* GetInstance();
    ~MetadataManager();

    // Metadata CRUD
    bool SaveMetadata(const AssetID& assetId, const Metadata& metadata);
    Metadata LoadMetadata(const AssetID& assetId) const;
    bool DeleteMetadata(const AssetID& assetId);
    bool HasMetadata(const AssetID& assetId) const;
    
    // Batch műveletek
    bool SaveMetadataBatch(const std::unordered_map<AssetID, Metadata>& metadataMap);
    std::unordered_map<AssetID, Metadata> LoadAllMetadata() const;
    
    // Fájl kezelés
    std::string GetMetadataFilePath(const AssetID& assetId) const;
    bool ImportMetadataFromFile(const std::string& filePath, const AssetID& assetId);
    bool ExportMetadataToFile(const AssetID& assetId, const std::string& filePath) const;
    
    // Séma kezelés
    bool ValidateMetadata(const Metadata& metadata) const;
    std::vector<std::string> GetAvailableCollisionTypes() const;
    std::vector<std::string> GetAvailablePhysicalMaterials() const;

private:
    MetadataManager();
    MetadataManager(const MetadataManager&) = delete;
    MetadataManager& operator=(const MetadataManager&) = delete;

    std::unordered_map<AssetID, Metadata> m_metadataCache;
    std::string m_metadataDirectory;
    mutable std::mutex m_mutex;
    
    bool LoadFromDisk(const AssetID& assetId, Metadata& outMetadata) const;
    bool SaveToDisk(const AssetID& assetId, const Metadata& metadata) const;
    bool EnsureMetadataDirectory() const;
    
    // Séma definíciók
    const std::vector<std::string> m_collisionTypes = {"none", "box", "sphere", "capsule", "mesh"};
    const std::vector<std::string> m_physicalMaterials = {"default", "wood", "metal", "stone", "glass", "plastic", "rubber"};
};

} // namespace AssetInspector