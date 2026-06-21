#pragma once
#include "../common/Types.h"
#include "HashCalculator.h"
#include <unordered_map>
#include <mutex>
#include <string>

namespace AssetInspector {

class DependencyTracker {
public:
    static DependencyTracker* GetInstance() {
        static DependencyTracker instance("dependencies/hash_cache.db");
        return &instance;
    }
    
    DependencyTracker(const std::string& cacheFilePath = "dependencies/hash_cache.db");
    ~DependencyTracker();
    
    // Registrál egy asset-et a trackerben
    void RegisterAsset(const Asset& asset);
    
    // Frissíti az asset hash-ét
    void UpdateHash(const AssetID& assetId, const Hash& newHash);
    
    // Ellenőrzi, hogy változott-e az asset
    bool HasChanged(const AssetID& assetId);
    
    // Visszaadja az asset aktuális hash-ét
    Hash GetCurrentHash(const AssetID& assetId);
    
    // Visszaadja a cache-elt hash-t
    Hash GetCachedHash(const AssetID& assetId);
    
    // Mentés a cache-be
    void SaveCache();
    
    // Betöltés a cache-ből
    void LoadCache();
    
    // Törli az asset-et a cache-ből
    void RemoveAsset(const AssetID& assetId);
    
    // Visszaadja az összes változott asset ID-jét
    std::vector<AssetID> GetChangedAssets();

private:
    struct CacheEntry {
        Hash cachedHash;
        Hash currentHash;
        std::chrono::system_clock::time_point lastUpdate;
    };
    
    std::unordered_map<AssetID, CacheEntry> m_cache;
    std::string m_cacheFilePath;
    std::mutex m_mutex;
    
    void LoadFromDatabase();
    void SaveToDatabase();
};

} // namespace AssetInspector