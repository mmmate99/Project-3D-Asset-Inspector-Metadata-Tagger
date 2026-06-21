#pragma once
#include "../common/Types.h"
#include <string>
#include <vector>

namespace AssetInspector {

class ModelLoader {
public:
    ModelLoader();
    ~ModelLoader();

    // Fő betöltő függvény - automatikusan felismeri a formátumot
    bool LoadModel(const std::string& filePath, MeshData& outMesh);
    
    // Formátum specifikus betöltők
    bool LoadOBJ(const std::string& filePath, MeshData& outMesh);
    bool LoadFBX(const std::string& filePath, MeshData& outMesh);
    bool LoadGLTF(const std::string& filePath, MeshData& outMesh);
    
    // Segédfüggvények
    static bool IsValidModelFile(const std::string& filePath);
    static std::vector<std::string> GetSupportedExtensions();

private:
    // OBJ parser segédfüggvények
    bool ParseOBJVertex(const std::string& line, Vector3& outPos);
    bool ParseOBJNormal(const std::string& line, Vector3& outNormal);
    bool ParseOBJTexCoord(const std::string& line, Vector2& outUV);
    bool ParseOBJFace(const std::string& line, std::vector<int>& outVerts, 
                      std::vector<int>& outUVs, std::vector<int>& outNormals);
    void TriangulateFace(const std::vector<int>& verts, 
                         const std::vector<int>& uvs,
                         const std::vector<int>& normals,
                         MeshData& outMesh);
    
    // FBX helper (ha van FBX SDK)
    #ifdef USE_FBX_SDK
    bool LoadFBXWithSDK(const std::string& filePath, MeshData& outMesh);
    #endif
    
    // Normal számítás (ha hiányzik a fájlból)
    void CalculateNormals(MeshData& mesh);
    
    // Vertex optimalizáció
    void OptimizeMesh(MeshData& mesh);
};

} // namespace AssetInspector