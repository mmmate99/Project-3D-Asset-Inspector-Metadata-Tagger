#include "HashCalculator.h"
#include "../common/Utils.h"
#include <nlohmann/json.hpp>

namespace AssetInspector {

Hash HashCalculator::CalculateFileHash(const std::string& filePath) {
    return SHA256::HashFile(filePath);
}

Hash HashCalculator::CalculateMetadataHash(const Metadata& metadata) {
    std::string json = MetadataToJSON(metadata);
    return SHA256::Hash(json);
}

Hash HashCalculator::CalculateDependenciesHash(const std::vector<AssetID>& dependencies,
                                               const std::unordered_map<AssetID, Hash>& dependencyHashes) {
    std::vector<Hash> hashes;
    for (const auto& depId : dependencies) {
        auto it = dependencyHashes.find(depId);
        if (it != dependencyHashes.end()) {
            hashes.push_back(it->second);
        }
    }
    return CombineHashes(hashes);
}

Hash HashCalculator::CalculateCombinedHash(const Asset& asset,
                                           const std::unordered_map<AssetID, Hash>& dependencyHashes) {
    std::vector<Hash> hashes;
    
    // 1. Asset file hash
    hashes.push_back(asset.fileHash);
    
    // 2. Metadata hash
    hashes.push_back(CalculateMetadataHash(asset.metadata));
    
    // 3. Dependencies hash
    hashes.push_back(CalculateDependenciesHash(asset.dependencies, dependencyHashes));
    
    return CombineHashes(hashes);
}

Metadata HashCalculator::ParseMetadataFromJSON(const std::string& json) {
    Metadata metadata;
    try {
        auto j = nlohmann::json::parse(json);
        
        metadata.collisionType = j.value("collisionType", "none");
        metadata.physicalMaterial = j.value("physicalMaterial", "default");
        metadata.isStatic = j.value("isStatic", true);
        metadata.lodLevel = j.value("lodLevel", 0);
        metadata.mass = j.value("mass", 1.0f);
        metadata.customProperties = j.value("customProperties", "{}");
        metadata.friction = j.value("friction", 0.5f);
        metadata.restitution = j.value("restitution", 0.3f);
        metadata.hasCollision = j.value("hasCollision", true);
    } catch (const std::exception& e) {
        // Invalid JSON, return default metadata
    }
    return metadata;
}

std::string HashCalculator::MetadataToJSON(const Metadata& metadata) {
    nlohmann::json j;
    j["collisionType"] = metadata.collisionType;
    j["physicalMaterial"] = metadata.physicalMaterial;
    j["isStatic"] = metadata.isStatic;
    j["lodLevel"] = metadata.lodLevel;
    j["mass"] = metadata.mass;
    j["customProperties"] = nlohmann::json::parse(metadata.customProperties.empty() ? "{}" : metadata.customProperties);
    j["friction"] = metadata.friction;
    j["restitution"] = metadata.restitution;
    j["hasCollision"] = metadata.hasCollision;
    
    return j.dump(4); // Formázott JSON
}

std::vector<uint8_t> HashCalculator::HashToBytes(const Hash& hash) {
    return std::vector<uint8_t>(hash.begin(), hash.end());
}

Hash HashCalculator::CombineHashes(const std::vector<Hash>& hashes) {
    if (hashes.empty()) {
        return {}; // Empty hash
    }
    
    if (hashes.size() == 1) {
        return hashes[0];
    }
    
    // Kombináljuk a hash-eket: hash1 + hash2 + ... + hashN
    std::string combined;
    for (const auto& h : hashes) {
        combined += std::string(reinterpret_cast<const char*>(h.data()), h.size());
    }
    
    return SHA256::Hash(combined);
}

} // namespace AssetInspector