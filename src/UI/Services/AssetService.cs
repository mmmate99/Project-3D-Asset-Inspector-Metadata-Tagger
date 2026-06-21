using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using AssetInspector.UI.Models;
using AssetInspectorInterop;

namespace AssetInspector.UI.Services
{
    public class AssetService : IAssetService
    {
        private readonly AssetBridge _bridge;

        public AssetService()
        {
            _bridge = new AssetBridge();
        }

        public async Task<AssetModel> LoadAssetAsync(string filePath)
        {
            return await Task.Run(() =>
            {
                try
                {
                    var data = _bridge.LoadAsset(filePath);
                    return ConvertToModel(data);
                }
                catch (Exception ex)
                {
                    throw new Exception($"Failed to load asset: {ex.Message}");
                }
            });
        }

        public async Task<bool> SaveAssetAsync(AssetModel asset)
        {
            return await Task.Run(() =>
            {
                try
                {
                    var data = ConvertToData(asset);
                    return _bridge.SaveAsset(data);
                }
                catch (Exception ex)
                {
                    throw new Exception($"Failed to save asset: {ex.Message}");
                }
            });
        }

        public async Task<bool> DeleteAssetAsync(string assetId)
        {
            return await Task.Run(() => _bridge.DeleteAsset(assetId));
        }

        public async Task<List<AssetModel>> GetAllAssetsAsync()
        {
            return await Task.Run(() =>
            {
                var results = new List<AssetModel>();
                var dataList = _bridge.GetAllAssets();
                foreach (var data in dataList)
                {
                    results.Add(ConvertToModel(data));
                }
                return results;
            });
        }

        public async Task<bool> SaveMetadataAsync(string assetId, MetadataModel metadata)
        {
            return await Task.Run(() =>
            {
                try
                {
                    var data = ConvertToData(metadata);
                    return _bridge.SaveMetadata(assetId, data);
                }
                catch (Exception ex)
                {
                    throw new Exception($"Failed to save metadata: {ex.Message}");
                }
            });
        }

        public async Task<MetadataModel> LoadMetadataAsync(string assetId)
        {
            return await Task.Run(() =>
            {
                var data = _bridge.LoadMetadata(assetId);
                return ConvertToModel(data);
            });
        }

        public async Task<BuildResult> ExportAssetAsync(string assetId, string outputPath = null)
        {
            return await Task.Run(() =>
            {
                var result = _bridge.ExportAsset(assetId, outputPath);
                return new BuildResult
                {
                    Success = result.Success,
                    ErrorMessage = result.ErrorMessage,
                    OutputPath = result.OutputPath,
                    BuildTime = result.BuildTime
                };
            });
        }

        public async Task<List<BuildResult>> ExportAllAssetsAsync()
        {
            return await Task.Run(() =>
            {
                var results = new List<BuildResult>();
                var dataList = _bridge.ExportAllAssets();
                foreach (var data in dataList)
                {
                    results.Add(new BuildResult
                    {
                        Success = data.Success,
                        ErrorMessage = data.ErrorMessage,
                        OutputPath = data.OutputPath,
                        BuildTime = data.BuildTime
                    });
                }
                return results;
            });
        }

        public async Task<bool> CheckDependencyChangesAsync(string assetId)
        {
            return await Task.Run(() => _bridge.CheckDependencyChanges(assetId));
        }

        public async Task<List<string>> GetChangedAssetsAsync()
        {
            return await Task.Run(() =>
            {
                var result = new List<string>();
                var dataList = _bridge.GetChangedAssets();
                foreach (var item in dataList)
                {
                    result.Add(item);
                }
                return result;
            });
        }

        public void StartFileWatcher(string directory)
        {
            _bridge.StartFileWatcher(directory);
        }

        public void StopFileWatcher()
        {
            _bridge.StopFileWatcher();
        }

        public int GetTotalAssetCount()
        {
            return _bridge.GetTotalAssetCount();
        }

        public int GetModifiedAssetCount()
        {
            return _bridge.GetModifiedAssetCount();
        }

        // Konverziós metódusok
        private AssetModel ConvertToModel(AssetData data)
        {
            if (data == null) return null;

            return new AssetModel
            {
                Id = data.Id,
                FilePath = data.FilePath,
                FileName = data.FileName,
                Type = (AssetType)data.AssetType,
                FileHash = data.FileHash,
                IsValid = data.IsValid,
                Metadata = ConvertToModel(data.Metadata)
            };
        }

        private AssetData ConvertToData(AssetModel model)
        {
            if (model == null) return null;

            var data = new AssetData
            {
                Id = model.Id,
                FilePath = model.FilePath,
                FileName = model.FileName,
                AssetType = (int)model.Type,
                FileHash = model.FileHash,
                IsValid = model.IsValid,
                Metadata = ConvertToData(model.Metadata)
            };

            return data;
        }

        private MetadataModel ConvertToModel(MetadataData data)
        {
            if (data == null) return new MetadataModel();

            return new MetadataModel
            {
                CollisionType = data.CollisionType ?? "none",
                PhysicalMaterial = data.PhysicalMaterial ?? "default",
                IsStatic = data.IsStatic,
                LodLevel = data.LodLevel,
                Mass = data.Mass,
                CustomProperties = data.CustomProperties ?? "{}",
                Friction = data.Friction,
                Restitution = data.Restitution,
                HasCollision = data.HasCollision
            };
        }

        private MetadataData ConvertToData(MetadataModel model)
        {
            if (model == null) return new MetadataData();

            return new MetadataData
            {
                CollisionType = model.CollisionType,
                PhysicalMaterial = model.PhysicalMaterial,
                IsStatic = model.IsStatic,
                LodLevel = model.LodLevel,
                Mass = model.Mass,
                CustomProperties = model.CustomProperties,
                Friction = model.Friction,
                Restitution = model.Restitution,
                HasCollision = model.HasCollision
            };
        }
    }
}