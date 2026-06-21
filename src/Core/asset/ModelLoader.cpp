#include "ModelLoader.h"
#include "../common/Utils.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>
#include <cmath>

namespace AssetInspector {

ModelLoader::ModelLoader() {}

ModelLoader::~ModelLoader() {}

bool ModelLoader::LoadModel(const std::string& filePath, MeshData& outMesh) {
    std::string ext = Utils::GetFileExtension(filePath);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == ".obj") {
        return LoadOBJ(filePath, outMesh);
    } else if (ext == ".fbx") {
        return LoadFBX(filePath, outMesh);
    } else if (ext == ".gltf" || ext == ".glb") {
        return LoadGLTF(filePath, outMesh);
    }
    
    return false;
}

bool ModelLoader::LoadOBJ(const std::string& filePath, MeshData& outMesh) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    std::vector<Vector3> positions;
    std::vector<Vector3> normals;
    std::vector<Vector2> texCoords;
    
    // Ideiglenes face adatok
    struct FaceData {
        std::vector<int> vIndices;
        std::vector<int> vtIndices;
        std::vector<int> vnIndices;
    };
    std::vector<FaceData> faces;
    
    std::string line;
    while (std::getline(file, line)) {
        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t\n\r"));
        if (line.empty()) continue;
        
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;
        
        if (prefix == "v") {
            // Vertex pozíció
            Vector3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            positions.push_back(pos);
        }
        else if (prefix == "vn") {
            // Vertex normál
            Vector3 normal;
            iss >> normal.x >> normal.y >> normal.z;
            // Normalizálás
            float len = std::sqrt(normal.x*normal.x + normal.y*normal.y + normal.z*normal.z);
            if (len > 0.0001f) {
                normal.x /= len;
                normal.y /= len;
                normal.z /= len;
            }
            normals.push_back(normal);
        }
        else if (prefix == "vt") {
            // Textúra koordináta
            Vector2 uv;
            iss >> uv.x >> uv.y;
            texCoords.push_back(uv);
        }
        else if (prefix == "f") {
            // Face
            FaceData face;
            std::string token;
            while (iss >> token) {
                // Token formátum: v/vt/vn vagy v//vn vagy v
                std::replace(token.begin(), token.end(), '/', ' ');
                std::istringstream tiss(token);
                
                int vIdx = 0, vtIdx = 0, vnIdx = 0;
                tiss >> vIdx;
                if (!(tiss >> vtIdx)) {
                    // Csak vertex index
                    face.vIndices.push_back(vIdx);
                    face.vtIndices.push_back(0);
                    face.vnIndices.push_back(0);
                } else if (!(tiss >> vnIdx)) {
                    // v/vt formátum
                    face.vIndices.push_back(vIdx);
                    face.vtIndices.push_back(vtIdx);
                    face.vnIndices.push_back(0);
                } else {
                    // v/vt/vn formátum
                    face.vIndices.push_back(vIdx);
                    face.vtIndices.push_back(vtIdx);
                    face.vnIndices.push_back(vnIdx);
                }
            }
            faces.push_back(face);
        }
    }
    
    file.close();
    
    // Ha nincsenek normálok, számoljuk ki
    bool hasNormals = !normals.empty();
    
    // Face-ek feldolgozása és trianguláció
    for (const auto& face : faces) {
        if (face.vIndices.size() < 3) continue;
        
        // Trianguláció: fan triangulation
        for (size_t i = 1; i < face.vIndices.size() - 1; ++i) {
            std::array<int, 3> triVerts = {
                face.vIndices[0],
                face.vIndices[i],
                face.vIndices[i + 1]
            };
            std::array<int, 3> triUVs = {
                face.vtIndices[0],
                face.vtIndices[i],
                face.vtIndices[i + 1]
            };
            std::array<int, 3> triNormals = {
                face.vnIndices[0],
                face.vnIndices[i],
                face.vnIndices[i + 1]
            };
            
            // Vertexek hozzáadása
            for (int j = 0; j < 3; ++j) {
                Vertex vertex;
                
                // Pozíció
                int posIdx = triVerts[j] - 1;
                if (posIdx >= 0 && posIdx < static_cast<int>(positions.size())) {
                    vertex.position = positions[posIdx];
                }
                
                // Normál
                if (hasNormals && triNormals[j] > 0) {
                    int normIdx = triNormals[j] - 1;
                    if (normIdx >= 0 && normIdx < static_cast<int>(normals.size())) {
                        vertex.normal = normals[normIdx];
                    }
                }
                
                // UV
                if (triUVs[j] > 0) {
                    int uvIdx = triUVs[j] - 1;
                    if (uvIdx >= 0 && uvIdx < static_cast<int>(texCoords.size())) {
                        vertex.u = texCoords[uvIdx].x;
                        vertex.v = texCoords[uvIdx].y;
                    }
                }
                
                outMesh.vertices.push_back(vertex);
                outMesh.indices.push_back(static_cast<uint32_t>(outMesh.vertices.size() - 1));
            }
        }
    }
    
    // Ha nincsenek normálok, számoljuk
    if (!hasNormals && !outMesh.vertices.empty()) {
        CalculateNormals(outMesh);
    }
    
    // Mesh optimalizáció
    OptimizeMesh(outMesh);
    
    outMesh.name = Utils::GetFileName(filePath);
    return !outMesh.vertices.empty();
}

bool ModelLoader::LoadFBX(const std::string& filePath, MeshData& outMesh) {
    // FBX SDK implementáció - egyszerűsített verzió
    // Valós implementációhoz FBX SDK szükséges
    
    #ifdef USE_FBX_SDK
    return LoadFBXWithSDK(filePath, outMesh);
    #else
    // Fallback: próbáljuk OBJ-ként betölteni
    return LoadOBJ(filePath, outMesh);
    #endif
}

bool ModelLoader::LoadGLTF(const std::string& filePath, MeshData& outMesh) {
    // GLTF betöltés - egyszerűsített implementáció
    // Valós implementációhoz glTF SDK szükséges
    return false;
}

void ModelLoader::CalculateNormals(MeshData& mesh) {
    // Normálok számítása
    std::vector<Vector3> normals(mesh.vertices.size(), Vector3(0, 0, 0));
    
    for (size_t i = 0; i < mesh.indices.size(); i += 3) {
        uint32_t i0 = mesh.indices[i];
        uint32_t i1 = mesh.indices[i + 1];
        uint32_t i2 = mesh.indices[i + 2];
        
        Vector3 v0 = mesh.vertices[i0].position;
        Vector3 v1 = mesh.vertices[i1].position;
        Vector3 v2 = mesh.vertices[i2].position;
        
        Vector3 edge1 = {v1.x - v0.x, v1.y - v0.y, v1.z - v0.z};
        Vector3 edge2 = {v2.x - v0.x, v2.y - v0.y, v2.z - v0.z};
        
        Vector3 normal = {
            edge1.y * edge2.z - edge1.z * edge2.y,
            edge1.z * edge2.x - edge1.x * edge2.z,
            edge1.x * edge2.y - edge1.y * edge2.x
        };
        
        // Normalizálás
        float len = std::sqrt(normal.x*normal.x + normal.y*normal.y + normal.z*normal.z);
        if (len > 0.0001f) {
            normal.x /= len;
            normal.y /= len;
            normal.z /= len;
        }
        
        normals[i0].x += normal.x;
        normals[i0].y += normal.y;
        normals[i0].z += normal.z;
        normals[i1].x += normal.x;
        normals[i1].y += normal.y;
        normals[i1].z += normal.z;
        normals[i2].x += normal.x;
        normals[i2].y += normal.y;
        normals[i2].z += normal.z;
    }
    
    // Normalizálás és alkalmazás
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        float len = std::sqrt(normals[i].x*normals[i].x + 
                             normals[i].y*normals[i].y + 
                             normals[i].z*normals[i].z);
        if (len > 0.0001f) {
            mesh.vertices[i].normal.x = normals[i].x / len;
            mesh.vertices[i].normal.y = normals[i].y / len;
            mesh.vertices[i].normal.z = normals[i].z / len;
        }
    }
}

void ModelLoader::OptimizeMesh(MeshData& mesh) {
    // Vertex deduplikáció
    std::unordered_map<uint64_t, uint32_t> vertexMap;
    std::vector<Vertex> uniqueVertices;
    std::vector<uint32_t> newIndices;
    
    for (uint32_t index : mesh.indices) {
        const auto& v = mesh.vertices[index];
        
        // Hash kulcs generálása
        uint64_t hash = 0;
        // Egyszerűsített hash - valós implementációban pontosabb kell
        hash ^= std::hash<float>{}(v.position.x) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        hash ^= std::hash<float>{}(v.position.y) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        hash ^= std::hash<float>{}(v.position.z) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        
        auto it = vertexMap.find(hash);
        if (it != vertexMap.end()) {
            newIndices.push_back(it->second);
        } else {
            uint32_t newIndex = static_cast<uint32_t>(uniqueVertices.size());
            uniqueVertices.push_back(v);
            vertexMap[hash] = newIndex;
            newIndices.push_back(newIndex);
        }
    }
    
    mesh.vertices = uniqueVertices;
    mesh.indices = newIndices;
}

bool ModelLoader::IsValidModelFile(const std::string& filePath) {
    auto extensions = GetSupportedExtensions();
    std::string ext = Utils::GetFileExtension(filePath);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return std::find(extensions.begin(), extensions.end(), ext) != extensions.end();
}

std::vector<std::string> ModelLoader::GetSupportedExtensions() {
    return {".obj", ".fbx", ".gltf", ".glb"};
}

} // namespace AssetInspector