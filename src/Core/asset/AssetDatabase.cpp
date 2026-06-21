#include "AssetDatabase.h"
#include "../pipeline/HashCalculator.h"
#include "ModelLoader.h"
#include <nlohmann/json.hpp>
#include <iostream>

namespace AssetInspector {

AssetDatabase* AssetDatabase::GetInstance() {
    static AssetDatabase instance;
    return &instance;
}

AssetDatabase::AssetDatabase() {
    m_dbPath = "assets.db";
    InitializeDatabase();
    LoadFromDatabase();
}

AssetDatabase::~AssetDatabase() {
    SaveToDatabase();
    if (m_db) {
        sqlite3_close(m_db);
    }
}

bool AssetDatabase::InitializeDatabase() {
    int rc = sqlite3_open(m_dbPath.c_str(), &m_db);
    if (rc != SQLITE_OK) {
        std::cerr << "Cannot open database: " << sqlite3_errmsg(m_db) << std::endl;
        return false;
    }
    return CreateTables();
}

bool AssetDatabase::CreateTables() {
    const char* sql = 
        "CREATE TABLE IF NOT EXISTS assets ("
        "id TEXT PRIMARY KEY, "
        "file_path TEXT UNIQUE, "
        "file_name TEXT, "
        "asset_type INTEGER, "
        "file_hash TEXT, "
        "mesh_data TEXT, "
        "metadata TEXT, "
        "dependencies TEXT, "
        "last_modified INTEGER, "
        "imported_date INTEGER, "
        "is_valid INTEGER"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_asset_type ON assets(asset_type);"
        "CREATE INDEX IF NOT EXISTS idx_file_path ON assets(file_path);";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(m_db, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQL error: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool AssetDatabase::AddAsset(const Asset& asset) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_assets.find(asset.id) != m_assets.end()) {
        return false; // Már létezik
    }
    
    m_assets[asset.id] = asset;
    return SaveToDatabase();
}

bool AssetDatabase::UpdateAsset(const Asset& asset) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_assets.find(asset.id);
    if (it == m_assets.end()) {
        return false;
    }
    
    it->second = asset;
    return SaveToDatabase();
}

bool AssetDatabase::RemoveAsset(const AssetID& id) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_assets.find(id);
    if (it == m_assets.end()) {
        return false;
    }
    
    m_assets.erase(it);
    m_dependencies.erase(id);
    return SaveToDatabase();
}

Asset AssetDatabase::GetAsset(const AssetID& id) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_assets.find(id);
    if (it != m_assets.end()) {
        return it->second;
    }
    return Asset{};
}

std::vector<Asset> AssetDatabase::GetAllAssets() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<Asset> result;
    result.reserve(m_assets.size());
    for (const auto& [id, asset] : m_assets) {
        result.push_back(asset);
    }
    return result;
}

std::vector<Asset> AssetDatabase::GetAssetsByType(AssetType type) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<Asset> result;
    for (const auto& [id, asset] : m_assets) {
        if (asset.type == type) {
            result.push_back(asset);
        }
    }
    return result;
}

Asset AssetDatabase::LoadAsset(const std::string& filePath) {
    // Ellenőrizzük, hogy már betöltöttük-e
    auto existing = FindAssetByPath(filePath);
    if (existing.isValid) {
        return existing;
    }
    
    // Új asset betöltése
    Asset asset;
    asset.id = Utils::GenerateGUID();
    asset.filePath = filePath;
    asset.fileName = Utils::GetFileName(filePath);
    asset.type = Utils::GetAssetTypeFromExtension(Utils::GetFileExtension(filePath));
    asset.importedDate = std::chrono::system_clock::now();
    
    // Fájl hash számítása
    asset.fileHash = SHA256::HashFile(filePath);
    
    // Mesh betöltése (ha 3D modell)
    if (asset.type == AssetType::Mesh) {
        ModelLoader loader;
        if (loader.LoadModel(filePath, asset.meshData)) {
            asset.isValid = true;
        }
    } else {
        asset.isValid = true;
    }
    
    // Metadata betöltése (ha létezik)
    std::string metaPath = filePath + ".meta.json";
    if (Utils::FileExists(metaPath)) {
        auto json = Utils::ReadFileText(metaPath);
        asset.metadata = HashCalculator::ParseMetadataFromJSON(json);
    }
    
    // Függőségek keresése
    asset.dependencies = FindDependencies(asset);
    
    // Mentés adatbázisba
    AddAsset(asset);
    
    return asset;
}

bool AssetDatabase::ImportAsset(const std::string& filePath) {
    auto asset = LoadAsset(filePath);
    return asset.isValid;
}

std::vector<AssetID> AssetDatabase::FindDependencies(const Asset& asset) const {
    std::vector<AssetID> dependencies;
    
    // Textúra függőségek keresése a mesh-ben
    if (asset.type == AssetType::Mesh) {
        // A mesh-ben található anyagok/textúrák keresése
        // Egyszerűsítve: keresünk .png, .jpg fájlokat ugyanabban a könyvtárban
        std::string directory = Utils::GetFileDirectory(asset.filePath);
        std::string baseName = asset.fileName.substr(0, asset.fileName.find_last_of('.'));
        
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            std::string ext = entry.path().extension().string();
            if (ext == ".png" || ext == ".jpg" || ext == ".tga") {
                std::string texName = entry.path().filename().string();
                if (texName.find(baseName) != std::string::npos) {
                    auto texAsset = FindAssetByPath(entry.path().string());
                    if (texAsset.isValid) {
                        dependencies.push_back(texAsset.id);
                    }
                }
            }
        }
    }
    
    return dependencies;
}

bool AssetDatabase::AddDependency(const AssetID& assetId, const AssetID& dependencyId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_dependencies.find(assetId);
    if (it == m_dependencies.end()) {
        m_dependencies[assetId] = std::vector<AssetID>{dependencyId};
    } else {
        it->second.push_back(dependencyId);
    }
    return true;
}

bool AssetDatabase::RemoveDependency(const AssetID& assetId, const AssetID& dependencyId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_dependencies.find(assetId);
    if (it != m_dependencies.end()) {
        auto& deps = it->second;
        deps.erase(std::remove(deps.begin(), deps.end(), dependencyId), deps.end());
        return true;
    }
    return false;
}

std::vector<Asset> AssetDatabase::SearchAssets(const std::string& query) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<Asset> result;
    std::string lowerQuery = query;
    std::transform(lowerQuery.begin(), lowerQuery.end(), lowerQuery.begin(), ::tolower);
    
    for (const auto& [id, asset] : m_assets) {
        std::string fileName = asset.fileName;
        std::transform(fileName.begin(), fileName.end(), fileName.begin(), ::tolower);
        
        if (fileName.find(lowerQuery) != std::string::npos) {
            result.push_back(asset);
        }
    }
    return result;
}

Asset AssetDatabase::FindAssetByPath(const std::string& filePath) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    for (const auto& [id, asset] : m_assets) {
        if (asset.filePath == filePath) {
            return asset;
        }
    }
    return Asset{};
}

bool AssetDatabase::SaveToDatabase() {
    if (!m_db) return false;

    // Transaction kezdés
    sqlite3_exec(m_db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);

    // Clear existing data
    sqlite3_exec(m_db, "DELETE FROM assets;", nullptr, nullptr, nullptr);

    const char* insertSQL = 
        "INSERT OR REPLACE INTO assets "
        "(id, file_path, file_name, asset_type, file_hash, mesh_data, metadata, dependencies, "
        "last_modified, imported_date, is_valid) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, insertSQL, -1, &stmt, nullptr);

    for (const auto& [id, asset] : m_assets) {
        // JSON sorosítás
        nlohmann::json meshJson;
        meshJson["vertices"] = nlohmann::json::array();
        for (const auto& v : asset.meshData.vertices) {
            meshJson["vertices"].push_back({
                {"x", v.position.x},
                {"y", v.position.y},
                {"z", v.position.z},
                {"nx", v.normal.x},
                {"ny", v.normal.y},
                {"nz", v.normal.z},
                {"u", v.u},
                {"v", v.v}
            });
        }
        meshJson["indices"] = asset.meshData.indices;
        meshJson["name"] = asset.meshData.name;

        auto metadataJson = nlohmann::json::parse(
            HashCalculator::MetadataToJSON(asset.metadata)
        );

        std::vector<std::string> depStrings;
        for (const auto& dep : asset.dependencies) {
            depStrings.push_back(dep);
        }

        sqlite3_bind_text(stmt, 1, asset.id.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, asset.filePath.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 3, asset.fileName.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt, 4, static_cast<int>(asset.type));
        sqlite3_bind_text(stmt, 5, SHA256::ToHexString(asset.fileHash).c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 6, meshJson.dump().c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 7, metadataJson.dump().c_str(), -1, SQLITE_STATIC);
        
        // Dependencies
        std::string depsStr;
        for (const auto& dep : asset.dependencies) {
            if (!depsStr.empty()) depsStr += ",";
            depsStr += dep;
        }
        sqlite3_bind_text(stmt, 8, depsStr.c_str(), -1, SQLITE_STATIC);
        
        sqlite3_bind_int64(stmt, 9, 
            std::chrono::duration_cast<std::chrono::seconds>(
                asset.lastModified.time_since_epoch()
            ).count()
        );
        sqlite3_bind_int64(stmt, 10,
            std::chrono::duration_cast<std::chrono::seconds>(
                asset.importedDate.time_since_epoch()
            ).count()
        );
        sqlite3_bind_int(stmt, 11, asset.isValid ? 1 : 0);

        sqlite3_step(stmt);
        sqlite3_reset(stmt);
    }

    sqlite3_finalize(stmt);
    sqlite3_exec(m_db, "COMMIT;", nullptr, nullptr, nullptr);
    
    return true;
}

bool AssetDatabase::LoadFromDatabase() {
    if (!m_db) return false;

    const char* selectSQL = "SELECT * FROM assets;";
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, selectSQL, -1, &stmt, nullptr);

    std::lock_guard<std::mutex> lock(m_mutex);
    m_assets.clear();

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Asset asset = ParseAssetFromRow(stmt);
        if (asset.isValid) {
            m_assets[asset.id] = asset;
        }
    }

    sqlite3_finalize(stmt);
    return true;
}

bool AssetDatabase::ClearDatabase() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_assets.clear();
    m_dependencies.clear();
    return SaveToDatabase();
}

Asset AssetDatabase::ParseAssetFromRow(sqlite3_stmt* stmt) const {
    Asset asset;
    asset.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    asset.filePath = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    asset.fileName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    asset.type = static_cast<AssetType>(sqlite3_column_int(stmt, 3));
    
    // Hash
    std::string hashStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    // Hex string -> Hash konvertálás (egyszerűsítve)
    // Valós implementációban hex dekódolás kell
    
    // Mesh adatok
    std::string meshJson = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    if (!meshJson.empty()) {
        auto j = nlohmann::json::parse(meshJson);
        // Mesh adatok kiolvasása
        if (j.contains("vertices")) {
            for (const auto& v : j["vertices"]) {
                Vertex vertex;
                vertex.position.x = v["x"];
                vertex.position.y = v["y"];
                vertex.position.z = v["z"];
                vertex.normal.x = v["nx"];
                vertex.normal.y = v["ny"];
                vertex.normal.z = v["nz"];
                vertex.u = v["u"];
                vertex.v = v["v"];
                asset.meshData.vertices.push_back(vertex);
            }
        }
        if (j.contains("indices")) {
            for (const auto& idx : j["indices"]) {
                asset.meshData.indices.push_back(idx);
            }
        }
    }
    
    // Metadata
    std::string metaJson = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    if (!metaJson.empty()) {
        asset.metadata = HashCalculator::ParseMetadataFromJSON(metaJson);
    }
    
    // Dependencies
    std::string depsStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
    if (!depsStr.empty()) {
        std::stringstream ss(depsStr);
        std::string dep;
        while (std::getline(ss, dep, ',')) {
            asset.dependencies.push_back(dep);
        }
    }
    
    asset.lastModified = std::chrono::system_clock::time_point(
        std::chrono::seconds(sqlite3_column_int64(stmt, 8))
    );
    asset.importedDate = std::chrono::system_clock::time_point(
        std::chrono::seconds(sqlite3_column_int64(stmt, 9))
    );
    asset.isValid = sqlite3_column_int(stmt, 10) == 1;
    
    return asset;
}

bool AssetDatabase::IsValidAssetPath(const std::string& path) const {
    return Utils::FileExists(path);
}

} // namespace AssetInspector