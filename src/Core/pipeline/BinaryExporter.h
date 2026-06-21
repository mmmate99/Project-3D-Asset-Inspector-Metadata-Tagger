#pragma once
#include "../common/Types.h"
#include <string>
#include <vector>

namespace AssetInspector {

class BinaryExporter {
public:
    struct ExportOptions {
        bool includeMetadata = true;
        bool compressData = false;
        std::string outputDirectory = "output/";
    };
    
    BinaryExporter(const ExportOptions& options = ExportOptions());
    
    // Exportálja az asset-et bináris formátumba
    BuildResult Export(const Asset& asset, const std::string& outputPath = "");
    
    // Exportál több asset-et egy batch-ben
    std::vector<BuildResult> ExportBatch(const std::vector<Asset>& assets);
    
    // Beállítja az export opciókat
    void SetOptions(const ExportOptions& options);
    
    // Visszaadja az exportált fájl kiterjesztését
    static std::string GetFileExtension();

private:
    struct BinaryHeader {
        char magic[4];          // "A3MI"
        uint32_t version;
        char assetId[37];       // GUID
        uint32_t metadataSize;
        uint32_t meshDataSize;
        uint32_t dependencyCount;
        uint32_t totalSize;
    };
    
    ExportOptions m_options;
    
    std::vector<uint8_t> SerializeMetadata(const Metadata& metadata);
    std::vector<uint8_t> SerializeMeshData(const MeshData& meshData);
    std::vector<uint8_t> SerializeDependencies(const std::vector<AssetID>& dependencies);
    std::vector<uint8_t> SerializeHeader(const BinaryHeader& header);
    
    bool WriteToFile(const std::string& path, const std::vector<uint8_t>& data);
};

} // namespace AssetInspector