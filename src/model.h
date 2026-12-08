#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "shader.h"

// One part of a model that uses one material (one diffuse map + one specular map).
struct Mesh {
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    int vertexCount = 0;
    unsigned int diffuseMap = 0;
    unsigned int specularMap = 0;
};

// A 3D model loaded from an .obj file (with its .mtl file for the textures).
struct Model {
    std::vector<Mesh> meshes;
    glm::vec3 minPoint = glm::vec3(0.0f);   // bounding box, used to aim the camera
    glm::vec3 maxPoint = glm::vec3(0.0f);

    bool load(const std::string& objPath);
    void draw(const Shader& shader) const;
};

unsigned int loadTexture(const std::string& path);

// A unit cube (from -0.5 to 0.5) with normals and texture coordinates.
// Used for the floor, walls, ceiling, pedestals and the small lamp bulbs.
unsigned int createCubeVAO();
