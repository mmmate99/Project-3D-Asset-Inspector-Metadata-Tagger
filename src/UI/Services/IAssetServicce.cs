using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using AssetInspector.UI.Models;

namespace AssetInspector.UI.Services
{
    public interface IAssetService
    {
        Task<AssetModel> LoadAssetAsync(string filePath);
        Task<bool> SaveAssetAsync(AssetModel asset);
        Task<bool> DeleteAssetAsync(string assetId);
        Task<List<AssetModel>> GetAllAssetsAsync();
        Task<bool> SaveMetadataAsync(string assetId, MetadataModel metadata);
        Task<MetadataModel> LoadMetadataAsync(string assetId);
        Task<BuildResult> ExportAssetAsync(string assetId, string outputPath = null);
        Task<List<BuildResult>> ExportAllAssetsAsync();
        Task<bool> CheckDependencyChangesAsync(string assetId);
        Task<List<string>> GetChangedAssetsAsync();
        void StartFileWatcher(string directory);
        void StopFileWatcher();
        int GetTotalAssetCount();
        int GetModifiedAssetCount();
    }

    public class BuildResult
    {
        public bool Success { get; set; }
        public string ErrorMessage { get; set; }
        public string OutputPath { get; set; }
        public DateTime BuildTime { get; set; }
    }
}