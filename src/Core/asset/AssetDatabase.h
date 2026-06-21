#pragma once
#include "../common/Types.h"
#include "../common/Utils.h"
#include "../common/SHA256.h"
#include <unordered_map>
#include <mutex>
#include <filesystem>
#include <sqlite3.h>

namespace AssetInspector {

class AssetDatabase {
public:
    static AssetDatabase* GetInstance();
    ~AssetDatabase();

    // Asset CRUD műveletek
    bool AddAsset(const Asset& asset);
    bool UpdateAsset(const Asset& asset);
    bool RemoveAsset(const AssetID& id);
    Asset GetAsset(const AssetID& id) const;
    std::vector<Asset> GetAllAssets() const;
    std::vector<Asset> GetAssetsByType(AssetType type) const;
    
    // Betöltés fájlból
    Asset LoadAsset(const std::string& filePath);
    bool ImportAsset(const std::string& filePath);
    
    // Függőség kezelés
    std::vector<AssetID> FindDependencies(const Asset& asset) const;
    bool AddDependency(const AssetID& assetId, const AssetID& dependencyId);
    bool RemoveDependency(const AssetID& assetId, const AssetID& dependencyId);
    
    // Keresés
    std::vector<Asset> SearchAssets(const std::string& query) const;
    Asset FindAssetByPath(const std::string& filePath) const;
    
    // Adatbázis műveletek
    bool SaveToDatabase();
    bool LoadFromDatabase();
    bool ClearDatabase();

private:
    AssetDatabase();
    AssetDatabase(const AssetDatabase&) = delete;
    AssetDatabase& operator=(const AssetDatabase&) = delete;

    std::unordered_map<AssetID, Asset> m_assets;
    std::unordered_map<AssetID, std::vector<AssetID>> m_dependencies;
    std::string m_dbPath;
    mutable std::mutex m_mutex;
    sqlite3* m_db;

    bool InitializeDatabase();
    bool CreateTables();
    Asset ParseAssetFromRow(sqlite3_stmt* stmt) const;
    std::string AssetToJSON(const Asset& asset) const;
    Asset AssetFromJSON(const std::string& json) const;
    void UpdateAssetHash(Asset& asset);
    bool IsValidAssetPath(const std::string& path) const;
};

} // namespace AssetInspector