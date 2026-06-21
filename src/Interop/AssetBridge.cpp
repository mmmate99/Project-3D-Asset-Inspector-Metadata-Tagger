// 1. Először a Windows headerek
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

// 2. Aztán a Core headerek
#include "../Core/asset/AssetDatabase.h"
#include "../Core/metadata/MetadataManager.h"
#include "../Core/pipeline/DependencyTracker.h"
#include "../Core/pipeline/BinaryExporter.h"
#include "../Core/pipeline/IncrementalBuilder.h"

// 3. Végül a CLR/interop headerek
#include "AssetBridge.h"
#include <msclr/marshal_cppstd.h>
#include <chrono>

// 4. .NET és egyéb névterek megnyitása (CSAK az include-ok után!)
using namespace System;
using namespace System::Collections::Generic;
using namespace msclr::interop;
using namespace AssetInspector; // Natív mag névtere

namespace AssetInspectorInterop {

// Helper konverziós függvények a névtéren belül
namespace Conversion {
    inline Vector3Data ToManaged(const Vector3& native) {
        return { native.x, native.y, native.z };
    }
    
    inline Vector3 ToNative(const Vector3Data& managed) {
        return Vector3{ managed.X, managed.Y, managed.Z };
    }
    
    inline VertexData ToManaged(const Vertex& native) {
        VertexData managed;
        managed.Position = ToManaged(native.position);
        managed.Normal = ToManaged(native.normal);
        managed.U = native.u;
        managed.V = native.v;
        return managed;
    }
    
    inline Vertex ToNative(const VertexData& managed) {
        Vertex native;
        native.position = ToNative(managed.Position);
        native.normal = ToNative(managed.Normal);
        native.u = managed.U;
        native.v = managed.V;
        return native;
    }
    
    inline Metadata ToNative(MetadataData^ managed) {
        Metadata native;
        native.collisionType = marshal_as<std::string>(managed->CollisionType);
        native.physicalMaterial = marshal_as<std::string>(managed->PhysicalMaterial);
        native.isStatic = managed->IsStatic;
        native.lodLevel = managed->LodLevel;
        native.mass = managed->Mass;
        native.customProperties = marshal_as<std::string>(managed->CustomProperties);
        native.friction = managed->Friction;
        native.restitution = managed->Restitution;
        native.hasCollision = managed->HasCollision;
        return native;
    }
    
    inline MetadataData^ ToManaged(const Metadata& native) {
        MetadataData^ managed = gcnew MetadataData();
        managed->CollisionType = marshal_as<String^>(native.collisionType);
        managed->PhysicalMaterial = marshal_as<String^>(native.physicalMaterial);
        managed->IsStatic = native.isStatic;
        managed->LodLevel = native.lodLevel;
        managed->Mass = native.mass;
        managed->CustomProperties = marshal_as<String^>(native.customProperties);
        managed->Friction = native.friction;
        managed->Restitution = native.restitution;
        managed->HasCollision = native.hasCollision;
        return managed;
    }
    
    inline AssetData^ ToManaged(const Asset& native) {
        AssetData^ managed = gcnew AssetData();
        managed->Id = marshal_as<String^>(native.id);
        managed->FilePath = marshal_as<String^>(native.filePath);
        managed->FileName = marshal_as<String^>(native.fileName);
        managed->AssetType = static_cast<int>(native.type);
        
        // Explicit natív névtér használat ütközés ellen
        managed->FileHash = marshal_as<String^>(::AssetInspector::SHA256::ToHexString(native.fileHash));
        managed->IsValid = native.isValid;
        managed->Metadata = ToManaged(native.metadata);
        
        // Mesh adatok
        managed->Vertices = gcnew array<VertexData>(native.meshData.vertices.size());
        for (size_t i = 0; i < native.meshData.vertices.size(); i++) {
            managed->Vertices[i] = ToManaged(native.meshData.vertices[i]);
        }
        
        managed->Indices = gcnew array<unsigned int>(native.meshData.indices.size());
        for (size_t i = 0; i < native.meshData.indices.size(); i++) {
            managed->Indices[i] = native.meshData.indices[i];
        }
        
        // Dependencies
        managed->Dependencies = gcnew List<String^>();
        for (const auto& dep : native.dependencies) {
            managed->Dependencies->Add(marshal_as<String^>(dep));
        }
        
        return managed;
    }
}

// AssetBridge implementáció az AssetInspectorInterop-on BELÜL
AssetBridge::AssetBridge() {
    m_nativeCore = nullptr; 
}

AssetBridge::~AssetBridge() {
}

AssetData^ AssetBridge::LoadAsset(String^ filePath) {
    try {
        std::string nativePath = marshal_as<std::string>(filePath);
        
        Asset asset;
        asset.filePath = nativePath;
        asset.fileName = Utils::GetFileName(nativePath);
        asset.type = Utils::GetAssetTypeFromExtension(
            Utils::GetFileExtension(nativePath));
        asset.fileHash = SHA256::HashFile(nativePath);
        asset.isValid = Utils::FileExists(nativePath);
        asset.id = Utils::GenerateGUID();
        
        // SQLite hívás try-catch-ben
        try {
            AssetDatabase::GetInstance()->AddAsset(asset);
        } catch (...) {
            // Ha az adatbázis hívás sikertelen, az alapadatok még megvannak
        }
        
        return Conversion::ToManaged(asset);
    }
    catch (const std::exception& e) {
        // Visszaadunk egy üres de valid objektumot
        AssetData^ empty = gcnew AssetData();
        empty->IsValid = false;
        empty->FileName = marshal_as<String^>(std::string("Error: ") + e.what());
        return empty;
    }
    catch (...) {
        AssetData^ empty = gcnew AssetData();
        empty->IsValid = false;
        empty->FileName = "Unknown native error";
        return empty;
    }
}

bool AssetBridge::SaveAsset(AssetData^ asset) {
    return true;
}

bool AssetBridge::DeleteAsset(String^ assetId) {
    return true;
}

List<AssetData^>^ AssetBridge::GetAllAssets() {
    return gcnew List<AssetData^>();
}

bool AssetBridge::SaveMetadata(String^ assetId, MetadataData^ metadata) {
    std::string nativeId = marshal_as<std::string>(assetId);
    auto nativeMetadata = Conversion::ToNative(metadata);
    return true;
}

MetadataData^ AssetBridge::LoadMetadata(String^ assetId) {
    std::string nativeId = marshal_as<std::string>(assetId);
    Metadata metadata;
    return Conversion::ToManaged(metadata);
}

BuildResultData^ AssetBridge::ExportAsset(String^ assetId, String^ outputPath) {
    std::string nativeId = marshal_as<std::string>(assetId);
    std::string nativePath = marshal_as<std::string>(outputPath);
    
    BuildResultData^ result = gcnew BuildResultData();
    result->Success = true;
    result->BuildTime = DateTime::Now;
    
    return result;
}

List<BuildResultData^>^ AssetBridge::ExportAllAssets() {
    return gcnew List<BuildResultData^>();
}

bool AssetBridge::CheckDependencyChanges(String^ assetId) {
    return false;
}

List<String^>^ AssetBridge::GetChangedAssets() {
    return gcnew List<String^>();
}

void AssetBridge::StartFileWatcher(String^ directory) {
}

void AssetBridge::StopFileWatcher() {
}

int AssetBridge::GetTotalAssetCount() {
    return 0;
}

int AssetBridge::GetModifiedAssetCount() {
    return static_cast<int>(GetChangedAssets()->Count);
}

} // namespace AssetInspectorInterop