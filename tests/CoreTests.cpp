#include <gtest/gtest.h>
#include "../src/Core/common/SHA256.h"
#include "../src/Core/common/Utils.h"
#include "../src/Core/asset/AssetDatabase.h"
#include "../src/Core/metadata/MetadataManager.h"
#include "../src/Core/pipeline/HashCalculator.h"
#include "../src/Core/pipeline/DependencyTracker.h"

using namespace AssetInspector;

class CoreTests : public ::testing::Test {
protected:
    void SetUp() override {
        // Teszt környezet inicializálása
    }
    
    void TearDown() override {
        // Teszt környezet tisztítása
    }
};

TEST_F(CoreTests, SHA256HashTest) {
    std::string testData = "Hello World";
    auto hash = SHA256::Hash(testData);
    auto hex = SHA256::ToHexString(hash);
    
    // Ellenőrizzük, hogy a hash megfelelő hosszú
    EXPECT_EQ(hex.length(), 64);
    
    // Ellenőrizzük, hogy konzisztens
    auto hash2 = SHA256::Hash(testData);
    EXPECT_EQ(hash, hash2);
}

TEST_F(CoreTests, AssetDatabaseTest) {
    auto db = AssetDatabase::GetInstance();
    
    // Asset létrehozása
    Asset testAsset;
    testAsset.id = "test_001";
    testAsset.filePath = "test.obj";
    testAsset.fileName = "test.obj";
    testAsset.type = AssetType::Mesh;
    testAsset.isValid = true;
    
    // Hozzáadás
    EXPECT_TRUE(db->AddAsset(testAsset));
    
    // Lekérdezés
    auto loaded = db->GetAsset("test_001");
    EXPECT_EQ(loaded.id, testAsset.id);
    EXPECT_EQ(loaded.fileName, testAsset.fileName);
    
    // Törlés
    EXPECT_TRUE(db->RemoveAsset("test_001"));
}

TEST_F(CoreTests, MetadataManagerTest) {
    auto metaMgr = MetadataManager::GetInstance();
    
    // Metadata létrehozása
    Metadata meta;
    meta.collisionType = "box";
    meta.physicalMaterial = "metal";
    meta.isStatic = true;
    meta.mass = 10.0f;
    
    // Mentés
    EXPECT_TRUE(metaMgr->SaveMetadata("test_asset", meta));
    
    // Betöltés
    auto loaded = metaMgr->LoadMetadata("test_asset");
    EXPECT_EQ(loaded.collisionType, meta.collisionType);
    EXPECT_EQ(loaded.physicalMaterial, meta.physicalMaterial);
    EXPECT_EQ(loaded.mass, meta.mass);
}

TEST_F(CoreTests, HashCalculatorTest) {
    Metadata meta;
    meta.collisionType = "sphere";
    meta.physicalMaterial = "wood";
    meta.isStatic = false;
    
    auto hash = HashCalculator::CalculateMetadataHash(meta);
    EXPECT_NE(hash, Hash{});
    
    // JSON konverzió
    auto json = HashCalculator::MetadataToJSON(meta);
    auto parsed = HashCalculator::ParseMetadataFromJSON(json);
    EXPECT_EQ(parsed.collisionType, meta.collisionType);
    EXPECT_EQ(parsed.physicalMaterial, meta.physicalMaterial);
}

TEST_F(CoreTests, DependencyTrackerTest) {
    auto tracker = new DependencyTracker(":memory:");
    
    // Asset regisztrálása
    Asset asset;
    asset.id = "test_001";
    asset.fileHash = SHA256::Hash("test_data");
    tracker->RegisterAsset(asset);
    
    // Változás ellenőrzés
    EXPECT_FALSE(tracker->HasChanged("test_001"));
    
    // Hash frissítés
    auto newHash = SHA256::Hash("new_data");
    tracker->UpdateHash("test_001", newHash);
    
    EXPECT_TRUE(tracker->HasChanged("test_001"));
    
    delete tracker;
}