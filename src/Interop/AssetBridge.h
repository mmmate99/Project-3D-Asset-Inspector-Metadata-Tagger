#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

namespace AssetInspectorInterop {

public value struct Vector3Data {
    float X, Y, Z;
};

public value struct VertexData {
    Vector3Data Position;
    Vector3Data Normal;
    float U, V;
};

public ref class MetadataData {
public:
    property System::String^ CollisionType;
    property System::String^ PhysicalMaterial;
    property bool IsStatic;
    property int LodLevel;
    property float Mass;
    property System::String^ CustomProperties;
    property float Friction;
    property float Restitution;
    property bool HasCollision;
};

public ref class AssetData {
public:
    property System::String^ Id;
    property System::String^ FilePath;
    property System::String^ FileName;
    property int AssetType;
    property System::String^ FileHash;
    property array<VertexData>^ Vertices;
    property array<unsigned int>^ Indices;
    property MetadataData^ Metadata;
    property System::Collections::Generic::List<System::String^>^ Dependencies;
    property bool IsValid;
};

public ref class BuildResultData {
public:
    property bool Success;
    property System::String^ ErrorMessage;
    property System::String^ OutputPath;
    property System::DateTime BuildTime;
};

public ref class AssetBridge {
public:
    AssetBridge();
    ~AssetBridge();

    AssetData^ LoadAsset(System::String^ filePath);
    bool SaveAsset(AssetData^ asset);
    bool DeleteAsset(System::String^ assetId);
    System::Collections::Generic::List<AssetData^>^ GetAllAssets();
    bool SaveMetadata(System::String^ assetId, MetadataData^ metadata);
    MetadataData^ LoadMetadata(System::String^ assetId);
    BuildResultData^ ExportAsset(System::String^ assetId, System::String^ outputPath);
    System::Collections::Generic::List<BuildResultData^>^ ExportAllAssets();
    bool CheckDependencyChanges(System::String^ assetId);
    System::Collections::Generic::List<System::String^>^ GetChangedAssets();
    void StartFileWatcher(System::String^ directory);
    void StopFileWatcher();
    int GetTotalAssetCount();
    int GetModifiedAssetCount();

private:
    void* m_nativeCore;
};

} // namespace AssetInspectorInterop