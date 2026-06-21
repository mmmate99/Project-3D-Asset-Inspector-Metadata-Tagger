#include "IncrementalBuilder.h"
#include "BinaryExporter.h"
#include "DependencyTracker.h"
#include "HashCalculator.h"
#include "../asset/AssetDatabase.h"
#include "../common/Utils.h"
#include <iostream>
#include <thread>
#include <future>

namespace AssetInspector {

IncrementalBuilder::IncrementalBuilder(const std::string& outputDir) 
    : m_outputDir(outputDir) {
    std::filesystem::create_directories(outputDir);
}

IncrementalBuilder::~IncrementalBuilder() {}

BuildResult IncrementalBuilder::Build(const AssetID& assetId, const std::string& outputPath) {
    BuildResult result;
    result.success = false;
    result.buildTime = std::chrono::system_clock::now();
    
    try {
        // 1. Asset betöltése
        auto asset = AssetDatabase::GetInstance()->GetAsset(assetId);
        if (!asset.isValid) {
            result.errorMessage = "Asset not found or invalid: " + assetId;
            LogBuildResult(result);
            return result;
        }
        
        // 2. Asset validálás
        if (!ValidateAsset(asset)) {
            result.errorMessage = "Asset validation failed: " + assetId;
            LogBuildResult(result);
            return result;
        }
        
        // 3. Függőségek frissítése
        UpdateDependencies(asset);
        
        // 4. Hash ellenőrzés (ha nem force rebuild)
        if (!m_forceRebuild) {
            if (!NeedsRebuild(assetId)) {
                result.success = true;
                result.outputPath = "Skipped - No changes detected for: " + asset.fileName;
                LogBuildResult(result);
                return result;
            }
        }
        
        // 5. Output path meghatározása
        std::string finalOutputPath = outputPath;
        if (finalOutputPath.empty()) {
            finalOutputPath = m_outputDir + asset.fileName + BinaryExporter::GetFileExtension();
        }
        
        // 6. Exportálás
        BinaryExporter exporter;
        result = exporter.Export(asset, finalOutputPath);
        
        // 7. Ha sikeres, frissítjük a hash cache-t
        if (result.success) {
            auto depHashes = GetDependencyHashes(asset.dependencies);
            auto newHash = HashCalculator::CalculateCombinedHash(asset, depHashes);
            DependencyTracker::GetInstance()->UpdateHash(assetId, newHash);
            DependencyTracker::GetInstance()->SaveCache();
            
            result.outputPath = finalOutputPath;
        }
        
    } catch (const std::exception& e) {
        result.errorMessage = "Build error: " + std::string(e.what());
    }
    
    LogBuildResult(result);
    return result;
}

std::vector<BuildResult> IncrementalBuilder::BuildAll() {
    std::vector<BuildResult> results;
    auto assets = AssetDatabase::GetInstance()->GetAllAssets();
    
    if (m_parallelBuild) {
        // Párhuzamos build
        std::vector<std::future<BuildResult>> futures;
        
        for (const auto& asset : assets) {
            futures.push_back(std::async(std::launch::async, 
                [this, asset]() { return Build(asset.id); }));
        }
        
        for (auto& future : futures) {
            results.push_back(future.get());
        }
    } else {
        // Szekvenciális build
        for (const auto& asset : assets) {
            results.push_back(Build(asset.id));
        }
    }
    
    return results;
}

std::vector<BuildResult> IncrementalBuilder::BuildChanged() {
    std::vector<BuildResult> results;
    auto changedAssets = DependencyTracker::GetInstance()->GetChangedAssets();
    
    for (const AssetID& assetId : changedAssets) {
        results.push_back(Build(assetId));
    }
    return results;
}

bool IncrementalBuilder::NeedsRebuild(const AssetID& assetId) {
    return DependencyTracker::GetInstance()->HasChanged(assetId);
}

void IncrementalBuilder::ClearBuildCache() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // Hash cache törlése
    DependencyTracker::GetInstance()->SaveCache();
    // Output könyvtár törlése (opcionális)
    // std::filesystem::remove_all(m_outputDir);
    std::filesystem::create_directories(m_outputDir);
}

void IncrementalBuilder::SetOutputDirectory(const std::string& dir) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_outputDir = dir;
    std::filesystem::create_directories(dir);
}

void IncrementalBuilder::SetForceRebuild(bool force) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_forceRebuild = force;
}

void IncrementalBuilder::SetParallelBuild(bool parallel, int maxThreads) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_parallelBuild = parallel;
    m_maxThreads = maxThreads;
}

void IncrementalBuilder::UpdateDependencies(Asset& asset) {
    auto deps = AssetDatabase::GetInstance()->FindDependencies(asset);
    asset.dependencies = deps;
}

std::unordered_map<AssetID, Hash> IncrementalBuilder::GetDependencyHashes(
    const std::vector<AssetID>& dependencies) {
    std::unordered_map<AssetID, Hash> result;
    for (const auto& depId : dependencies) {
        result[depId] = DependencyTracker::GetInstance()->GetCurrentHash(depId);
    }
    return result;
}

bool IncrementalBuilder::ValidateAsset(const Asset& asset) const {
    // Ellenőrizzük, hogy a fájl létezik-e
    if (!Utils::FileExists(asset.filePath)) {
        return false;
    }
    
    // Ellenőrizzük, hogy a mesh adatok érvényesek-e
    if (asset.type == AssetType::Mesh) {
        if (asset.meshData.vertices.empty() || asset.meshData.indices.empty()) {
            return false;
        }
        // Ellenőrizzük az indexeket
        for (uint32_t idx : asset.meshData.indices) {
            if (idx >= asset.meshData.vertices.size()) {
                return false;
            }
        }
    }
    
    return true;
}

void IncrementalBuilder::LogBuildResult(const BuildResult& result) const {
    std::string status = result.success ? "SUCCESS" : "FAILED";
    std::string timestamp = Utils::GetCurrentTimeString();
    
    std::cout << "[" << timestamp << "] Build " << status;
    if (result.success) {
        std::cout << " - " << result.outputPath << std::endl;
    } else {
        std::cout << " - " << result.errorMessage << std::endl;
    }
}

} // namespace AssetInspector