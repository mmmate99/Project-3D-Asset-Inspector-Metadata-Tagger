#include "DependencyTracker.h"
#include "../common/Utils.h"
#include <sqlite3.h>
#include <iostream>

namespace AssetInspector {

DependencyTracker::DependencyTracker(const std::string& cacheFilePath) 
    : m_cacheFilePath(cacheFilePath) {
    // Ellenőrizzük, hogy létezik-e a cache könyvtár
    std::filesystem::create_directories(std::filesystem::path(cacheFilePath).parent_path());
    LoadCache();
}

DependencyTracker::~DependencyTracker() {
    SaveCache();
}

void DependencyTracker::RegisterAsset(const Asset& asset) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    CacheEntry entry;
    entry.currentHash = asset.fileHash;
    entry.cachedHash = entry.currentHash; // Kezdetben ugyanaz
    entry.lastUpdate = std::chrono::system_clock::now();
    
    m_cache[asset.id] = entry;
}

void DependencyTracker::UpdateHash(const AssetID& assetId, const Hash& newHash) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_cache.find(assetId);
    if (it != m_cache.end()) {
        it->second.currentHash = newHash;
        it->second.lastUpdate = std::chrono::system_clock::now();
    } else {
        CacheEntry entry;
        entry.currentHash = newHash;
        entry.cachedHash = newHash;
        entry.lastUpdate = std::chrono::system_clock::now();
        m_cache[assetId] = entry;
    }
}

bool DependencyTracker::HasChanged(const AssetID& assetId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_cache.find(assetId);
    if (it == m_cache.end()) {
        return true; // Nincs cache-ben, biztosan változott
    }
    
    return it->second.currentHash != it->second.cachedHash;
}

Hash DependencyTracker::GetCurrentHash(const AssetID& assetId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_cache.find(assetId);
    if (it != m_cache.end()) {
        return it->second.currentHash;
    }
    return {}; // Empty hash
}

Hash DependencyTracker::GetCachedHash(const AssetID& assetId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_cache.find(assetId);
    if (it != m_cache.end()) {
        return it->second.cachedHash;
    }
    return {}; // Empty hash
}

void DependencyTracker::SaveCache() {
    std::lock_guard<std::mutex> lock(m_mutex);
    SaveToDatabase();
}

void DependencyTracker::LoadCache() {
    std::lock_guard<std::mutex> lock(m_mutex);
    LoadFromDatabase();
}

void DependencyTracker::RemoveAsset(const AssetID& assetId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_cache.erase(assetId);
}

std::vector<AssetID> DependencyTracker::GetChangedAssets() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<AssetID> changed;
    for (const auto& [id, entry] : m_cache) {
        if (entry.currentHash != entry.cachedHash) {
            changed.push_back(id);
        }
    }
    return changed;
}

void DependencyTracker::LoadFromDatabase() {
    sqlite3* db = nullptr;
    int rc = sqlite3_open(m_cacheFilePath.c_str(), &db);
    if (rc != SQLITE_OK) {
        sqlite3_close(db);
        return;
    }
    
    // Tábla létrehozása
    const char* createTableSQL = 
        "CREATE TABLE IF NOT EXISTS hash_cache ("
        "asset_id TEXT PRIMARY KEY, "
        "cached_hash TEXT, "
        "current_hash TEXT, "
        "last_update INTEGER"
        ");";
    
    sqlite3_exec(db, createTableSQL, nullptr, nullptr, nullptr);
    
    // Adatok betöltése
    const char* selectSQL = "SELECT asset_id, cached_hash, current_hash, last_update FROM hash_cache;";
    sqlite3_stmt* stmt = nullptr;
    rc = sqlite3_prepare_v2(db, selectSQL, -1, &stmt, nullptr);
    
    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            CacheEntry entry;
            std::string assetId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            
            // Hash-ek kiolvasása hex stringből
            std::string cachedHashStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            std::string currentHashStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            
            // Hex string -> Hash konvertálás (egyszerűsítve)
            // Valós implementációban hex dekódolás kell
            entry.cachedHash = {}; // Placeholder
            entry.currentHash = {}; // Placeholder
            
            entry.lastUpdate = std::chrono::system_clock::time_point(
                std::chrono::seconds(sqlite3_column_int64(stmt, 3))
            );
            
            m_cache[assetId] = entry;
        }
        sqlite3_finalize(stmt);
    }
    
    sqlite3_close(db);
}

void DependencyTracker::SaveToDatabase() {
    sqlite3* db = nullptr;
    int rc = sqlite3_open(m_cacheFilePath.c_str(), &db);
    if (rc != SQLITE_OK) {
        sqlite3_close(db);
        return;
    }
    
    // Tábla létrehozása
    const char* createTableSQL = 
        "CREATE TABLE IF NOT EXISTS hash_cache ("
        "asset_id TEXT PRIMARY KEY, "
        "cached_hash TEXT, "
        "current_hash TEXT, "
        "last_update INTEGER"
        ");";
    
    sqlite3_exec(db, createTableSQL, nullptr, nullptr, nullptr);
    
    // Adatok frissítése (UPSERT)
    const char* upsertSQL = 
        "INSERT OR REPLACE INTO hash_cache (asset_id, cached_hash, current_hash, last_update) "
        "VALUES (?, ?, ?, ?);";
    
    sqlite3_stmt* stmt = nullptr;
    rc = sqlite3_prepare_v2(db, upsertSQL, -1, &stmt, nullptr);
    
    if (rc == SQLITE_OK) {
        for (const auto& [assetId, entry] : m_cache) {
            // Hash-ek hex stringgé alakítása
            std::string cachedHashStr = SHA256::ToHexString(entry.cachedHash);
            std::string currentHashStr = SHA256::ToHexString(entry.currentHash);
            
            sqlite3_bind_text(stmt, 1, assetId.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 2, cachedHashStr.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 3, currentHashStr.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_int64(stmt, 4, 
                std::chrono::duration_cast<std::chrono::seconds>(
                    entry.lastUpdate.time_since_epoch()
                ).count()
            );
            
            sqlite3_step(stmt);
            sqlite3_reset(stmt);
        }
        sqlite3_finalize(stmt);
    }
    
    sqlite3_close(db);
}

} // namespace AssetInspector