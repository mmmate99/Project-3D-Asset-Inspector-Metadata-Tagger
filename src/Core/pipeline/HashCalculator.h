#pragma once
#include "../common/Types.h"
#include "../common/SHA256.h"
#include <string>
#include <vector>
#include <nlohmann/json.hpp>  // Külső könyvtár

namespace AssetInspector {

class HashCalculator {
public:
    // Kiszámolja az asset fájl hash-ét
    static Hash CalculateFileHash(const std::string& filePath);
    
    // Kiszámolja a metadata hash-ét
    static Hash CalculateMetadataHash(const Metadata& metadata);
    
    // Kiszámolja a függőségek kombiált hash-ét
    static Hash CalculateDependenciesHash(const std::vector<AssetID>& dependencies, 
                                          const std::unordered_map<AssetID, Hash>& dependencyHashes);
    
    // Kiszámolja a teljes asset kombiált hash-ét
    static Hash CalculateCombinedHash(const Asset& asset, 
                                      const std::unordered_map<AssetID, Hash>& dependencyHashes);
    
    // JSON-ből kiolvassa a metadata-t
    static Metadata ParseMetadataFromJSON(const std::string& json);
    
    // Metadata-t JSON-ba konvertál
    static std::string MetadataToJSON(const Metadata& metadata);

private:
    static std::vector<uint8_t> HashToBytes(const Hash& hash);
    static Hash CombineHashes(const std::vector<Hash>& hashes);
};

} // namespace AssetInspector