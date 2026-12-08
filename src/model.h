#pragma once

#include "engine.h"
#include "mesh.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <string>
#include <vector>
#include <map>

class Model {
public:
    std::vector<Texture> textures_loaded;
    std::vector<Mesh> meshes;
    std::string directory;

    // Skeletal animation data
    std::map<std::string, BoneInfo> m_BoneInfoMap;
    int m_BoneCounter = 0;

    explicit Model(const std::string& path);
    ~Model();

    void Draw(unsigned int shaderProgram);

    auto& GetBoneInfoMap() { return m_BoneInfoMap; }
    int& GetBoneCount() { return m_BoneCounter; }

private:
    void loadModel(const std::string& path);
    void processNode(aiNode* node, const aiScene* scene);
    Mesh processMesh(aiMesh* mesh, const aiScene* scene);

    void ExtractBoneWeightForVertices(std::vector<Vertex>& vertices, aiMesh* mesh);
    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, const std::string& typeName, const aiScene* scene);
    unsigned int TextureFromFile(const char* path, const std::string& directory);
    unsigned int TextureFromEmbedded(const aiTexture* embeddedTex);
    unsigned int CreateFallbackWhiteTexture();

    static glm::mat4 ConvertMatrixToGLM(const aiMatrix4x4& from);
};
