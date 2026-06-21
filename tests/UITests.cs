using System;
using System.Threading.Tasks;
using System.Windows;
using Microsoft.VisualStudio.TestTools.UnitTesting;
using AssetInspector.UI.ViewModels;
using AssetInspector.UI.Services;

namespace AssetInspector.Tests
{
    [TestClass]
    public class UITests
    {
        [TestMethod]
        public async Task AssetService_LoadAsset_ValidFile_ReturnsAsset()
        {
            // Arrange
            var service = new AssetService();
            var testFile = "test_assets/cube.obj";
            
            // Act
            var asset = await service.LoadAssetAsync(testFile);
            
            // Assert
            Assert.IsNotNull(asset);
            Assert.AreEqual("cube.obj", asset.FileName);
            Assert.IsTrue(asset.IsValid);
        }

        [TestMethod]
        public async Task AssetService_SaveMetadata_ValidMetadata_ReturnsTrue()
        {
            // Arrange
            var service = new AssetService();
            var asset = await service.LoadAssetAsync("test_assets/cube.obj");
            var metadata = asset.Metadata;
            metadata.CollisionType = "box";
            metadata.PhysicalMaterial = "metal";
            
            // Act
            var result = await service.SaveMetadataAsync(asset.Id, metadata);
            
            // Assert
            Assert.IsTrue(result);
        }

        [TestMethod]
        public void MainViewModel_LoadAssets_UpdatesCollection()
        {
            // Arrange
            var viewModel = new MainViewModel(new AssetService());
            
            // Act
            viewModel.LoadAssetCommand.Execute(null);
            
            // Assert
            Assert.IsNotNull(viewModel.Assets);
        }
    }
}