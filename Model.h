#pragma once
#include <string>
#include <vector>
#include <iostream>

#include <glm/glm.hpp>

#include "Mesh.h"
#include "Shader.h"

struct Model
{
    bool loaded = false;
    std::vector<Mesh> meshes;

    glm::vec3 aabbMin = glm::vec3(1e9f);
    glm::vec3 aabbMax = glm::vec3(-1e9f);

    Model() = default;
    Model(const std::string& path);

    void Draw(Shader& shader);

    glm::vec3 getSize()   const { return aabbMax - aabbMin; }
    glm::vec3 getCenter() const { return (aabbMin + aabbMax) * 0.5f; }

private:
    void loadModel(const std::string& path);

    void processNode(struct aiNode* node, const struct aiScene* scene, const glm::mat4& parent);
    Mesh processMesh(struct aiMesh* mesh, const struct aiScene* scene, const glm::mat4& global);

    void updateAABB(const glm::vec3& p);
};
