#pragma once
#include "../common/Types.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>

namespace AssetInspector {

class IncrementalBuilder {
public:
    IncrementalBuilder(const std::string& outputDir = "output/");
    ~IncrementalBuilder();

    // Egy asset buildelése
    BuildResult Build(const AssetID& assetId, const std::string& outputPath = "");
    
    // Összes asset buildelése
    std::vector<BuildResult> BuildAll();
    
    // Csak változott asset-ek buildelése
    std::vector<BuildResult> BuildChanged();
    
    // Ellenőrzi, hogy szükség van-e rebuild-re
    bool NeedsRebuild(const AssetID& assetId);
    
    // Build cache törlése
    void ClearBuildCache();
    
    // Build beállítások
    void SetOutputDirectory(const std::string& dir);
    void SetForceRebuild(bool force);
    void SetParallelBuild(bool parallel, int maxThreads = 4);

private:
    std::string m_outputDir;
    bool m_forceRebuild = false;
    bool m_parallelBuild = false;
    int m_maxThreads = 4;
    
    void UpdateDependencies(Asset& asset);
    std::unordered_map<AssetID, Hash> GetDependencyHashes(const std::vector<AssetID>& dependencies);
    bool ValidateAsset(const Asset& asset) const;
    void LogBuildResult(const BuildResult& result) const;
    
    // Szálbiztonság
    mutable std::mutex m_mutex;
};

} // namespace AssetInspector