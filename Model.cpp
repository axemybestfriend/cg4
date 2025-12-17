#include "Model.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <glm/gtc/matrix_transform.hpp>

// aiMatrix4x4 -> glm::mat4
static glm::mat4 AiToGlm(const aiMatrix4x4& m)
{
    glm::mat4 r;
    r[0][0] = m.a1; r[1][0] = m.a2; r[2][0] = m.a3; r[3][0] = m.a4;
    r[0][1] = m.b1; r[1][1] = m.b2; r[2][1] = m.b3; r[3][1] = m.b4;
    r[0][2] = m.c1; r[1][2] = m.c2; r[2][2] = m.c3; r[3][2] = m.c4;
    r[0][3] = m.d1; r[1][3] = m.d2; r[2][3] = m.d3; r[3][3] = m.d4;
    return r;
}

Model::Model(const std::string& path)
{
    aabbMin = glm::vec3(1e9f);
    aabbMax = glm::vec3(-1e9f);
    loadModel(path);
}

void Model::Draw(Shader& shader)
{
    for (auto& m : meshes)
        m.Draw(shader);
}

void Model::loadModel(const std::string& path)
{
    Assimp::Importer importer;

    // ВАЖНО:
    // 1) НЕ используем PreTransformVertices (тогда ты теряешь нормальную обработку нормалей/иерархии в будущем),
    // 2) но ОБЯЗАТЕЛЬНО применяем node transforms вручную (см processNode ниже).
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
        aiProcess_GenNormals |
        aiProcess_JoinIdenticalVertices |
        aiProcess_ImproveCacheLocality |
        aiProcess_CalcTangentSpace |
        aiProcess_FlipUVs
    );

    if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
    {
        std::cout << "ASSIMP ERROR: " << importer.GetErrorString() << std::endl;
        loaded = false;
        return;
    }

    loaded = true;
    meshes.clear();

    processNode(scene->mRootNode, scene, glm::mat4(1.0f));
}

void Model::processNode(aiNode* node, const aiScene* scene, const glm::mat4& parent)
{
    glm::mat4 local = AiToGlm(node->mTransformation);
    glm::mat4 global = parent * local;

    for (unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene, global));
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++)
        processNode(node->mChildren[i], scene, global);
}

Mesh Model::processMesh(aiMesh* mesh, const aiScene* /*scene*/, const glm::mat4& global)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;

    // Нормальная матрица для нормалей
    glm::mat3 Nmat = glm::transpose(glm::inverse(glm::mat3(global)));

    vertices.reserve(mesh->mNumVertices);

    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex v;

        glm::vec3 p = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
        glm::vec3 n = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);

        // APPLY NODE TRANSFORM
        glm::vec3 pw = glm::vec3(global * glm::vec4(p, 1.0f));
        glm::vec3 nw = glm::normalize(Nmat * n);

        v.Position = pw;
        v.Normal = nw;

        if (mesh->HasTextureCoords(0))
            v.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
        else
            v.TexCoords = glm::vec2(0.0f);

        vertices.push_back(v);
        updateAABB(pw);
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);
    }

    return Mesh(vertices, indices, textures);
}

void Model::updateAABB(const glm::vec3& p)
{
    aabbMin = glm::min(aabbMin, p);
    aabbMax = glm::max(aabbMax, p);
}
