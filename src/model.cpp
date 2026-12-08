#include "model.h"
#include <glad/glad.h>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <map>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

unsigned int loadTexture(const std::string& path)
{
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    stbi_set_flip_vertically_on_load(true);   // images store the top row first
    int width, height, channels;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
    if (data) {
        GLenum format = GL_RGB;
        if (channels == 1) format = GL_RED;
        if (channels == 4) format = GL_RGBA;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Could not load texture: " << path << std::endl;
    }
    stbi_image_free(data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texture;
}

// Sends the vertex data (8 floats per vertex: position, normal, uv) to the GPU.
static void uploadMesh(Mesh& mesh, const std::vector<float>& vertices)
{
    mesh.vertexCount = (int)vertices.size() / 8;
    glGenVertexArrays(1, &mesh.VAO);
    glGenBuffers(1, &mesh.VBO);
    glBindVertexArray(mesh.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

// Reads the .mtl file: material name -> (diffuse map file, specular map file)
static void loadMaterials(const std::string& mtlPath, std::map<std::string, std::string>& diffuse,
                          std::map<std::string, std::string>& specular)
{
    FILE* f = fopen(mtlPath.c_str(), "r");
    if (!f) {
        std::cout << "Could not open " << mtlPath << std::endl;
        return;
    }
    char line[512], word[256];
    std::string current;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "newmtl %255s", word) == 1) current = word;
        else if (sscanf(line, "map_Kd %255s", word) == 1) diffuse[current] = word;
        else if (sscanf(line, "map_Ks %255s", word) == 1) specular[current] = word;
    }
    fclose(f);
}

bool Model::load(const std::string& objPath)
{
    FILE* f = fopen(objPath.c_str(), "r");
    if (!f) {
        std::cout << "Could not open model: " << objPath << std::endl;
        return false;
    }
    std::string folder = objPath.substr(0, objPath.find_last_of("/\\") + 1);

    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> uvs;
    std::map<std::string, std::string> diffuseFiles, specularFiles;

    std::vector<std::string> materialNames;     // one entry per mesh
    std::vector<std::vector<float>> meshData;   // vertex data per mesh

    minPoint = glm::vec3(1e9f);
    maxPoint = glm::vec3(-1e9f);

    char line[512];
    char word[256];
    while (fgets(line, sizeof(line), f)) {
        float x, y, z;
        if (line[0] == 'v' && line[1] == ' ') {
            sscanf(line + 2, "%f %f %f", &x, &y, &z);
            positions.push_back(glm::vec3(x, y, z));
            minPoint = glm::min(minPoint, positions.back());
            maxPoint = glm::max(maxPoint, positions.back());
        } else if (line[0] == 'v' && line[1] == 't') {
            sscanf(line + 3, "%f %f", &x, &y);
            uvs.push_back(glm::vec2(x, y));
        } else if (line[0] == 'v' && line[1] == 'n') {
            sscanf(line + 3, "%f %f %f", &x, &y, &z);
            normals.push_back(glm::vec3(x, y, z));
        } else if (sscanf(line, "mtllib %255s", word) == 1) {
            loadMaterials(folder + word, diffuseFiles, specularFiles);
        } else if (sscanf(line, "usemtl %255s", word) == 1) {
            materialNames.push_back(word);
            meshData.push_back(std::vector<float>());
        } else if (line[0] == 'f' && line[1] == ' ') {
            if (meshData.empty()) {   // faces before any "usemtl"
                materialNames.push_back("");
                meshData.push_back(std::vector<float>());
            }
            // read every "v/vt/vn" corner of the face
            int v[16], t[16], n[16];
            int count = 0;
            char* p = line + 2;
            while (count < 16 && sscanf(p, "%d/%d/%d", &v[count], &t[count], &n[count]) == 3) {
                count++;
                while (*p && *p != ' ' && *p != '\n') p++;   // skip to the next corner
                while (*p == ' ') p++;
            }
            // split polygons into triangles (a fan)
            for (int i = 1; i + 1 < count; i++) {
                int corners[3] = { 0, i, i + 1 };
                for (int c = 0; c < 3; c++) {
                    int k = corners[c];
                    glm::vec3 pos = positions[v[k] - 1];
                    glm::vec2 uv = uvs[t[k] - 1];
                    glm::vec3 nor = normals[n[k] - 1];
                    float vertex[8] = { pos.x, pos.y, pos.z, nor.x, nor.y, nor.z, uv.x, uv.y };
                    meshData.back().insert(meshData.back().end(), vertex, vertex + 8);
                }
            }
        }
    }
    fclose(f);

    for (size_t i = 0; i < meshData.size(); i++) {
        if (meshData[i].empty()) continue;
        Mesh mesh;
        uploadMesh(mesh, meshData[i]);
        mesh.diffuseMap = loadTexture(folder + diffuseFiles[materialNames[i]]);
        mesh.specularMap = loadTexture(folder + specularFiles[materialNames[i]]);
        meshes.push_back(mesh);
    }
    return !meshes.empty();
}

void Model::draw(const Shader& shader) const
{
    for (size_t i = 0; i < meshes.size(); i++) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, meshes[i].diffuseMap);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, meshes[i].specularMap);
        glBindVertexArray(meshes[i].VAO);
        glDrawArrays(GL_TRIANGLES, 0, meshes[i].vertexCount);
    }
    glBindVertexArray(0);
}

unsigned int createCubeVAO()
{
    // position, normal, texture coordinates (same layout as the models)
    float v[] = {
        // back face
        -0.5f,-0.5f,-0.5f,  0,0,-1,  0,0,   0.5f, 0.5f,-0.5f,  0,0,-1,  1,1,   0.5f,-0.5f,-0.5f,  0,0,-1,  1,0,
         0.5f, 0.5f,-0.5f,  0,0,-1,  1,1,  -0.5f,-0.5f,-0.5f,  0,0,-1,  0,0,  -0.5f, 0.5f,-0.5f,  0,0,-1,  0,1,
        // front face
        -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,   0.5f,-0.5f, 0.5f,  0,0,1,   1,0,   0.5f, 0.5f, 0.5f,  0,0,1,   1,1,
         0.5f, 0.5f, 0.5f,  0,0,1,   1,1,  -0.5f, 0.5f, 0.5f,  0,0,1,   0,1,  -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,
        // left face
        -0.5f, 0.5f, 0.5f, -1,0,0,   1,1,  -0.5f, 0.5f,-0.5f, -1,0,0,   0,1,  -0.5f,-0.5f,-0.5f, -1,0,0,   0,0,
        -0.5f,-0.5f,-0.5f, -1,0,0,   0,0,  -0.5f,-0.5f, 0.5f, -1,0,0,   1,0,  -0.5f, 0.5f, 0.5f, -1,0,0,   1,1,
        // right face
         0.5f, 0.5f, 0.5f,  1,0,0,   0,1,   0.5f,-0.5f,-0.5f,  1,0,0,   1,0,   0.5f, 0.5f,-0.5f,  1,0,0,   1,1,
         0.5f,-0.5f,-0.5f,  1,0,0,   1,0,   0.5f, 0.5f, 0.5f,  1,0,0,   0,1,   0.5f,-0.5f, 0.5f,  1,0,0,   0,0,
        // bottom face
        -0.5f,-0.5f,-0.5f,  0,-1,0,  0,1,   0.5f,-0.5f,-0.5f,  0,-1,0,  1,1,   0.5f,-0.5f, 0.5f,  0,-1,0,  1,0,
         0.5f,-0.5f, 0.5f,  0,-1,0,  1,0,  -0.5f,-0.5f, 0.5f,  0,-1,0,  0,0,  -0.5f,-0.5f,-0.5f,  0,-1,0,  0,1,
        // top face
        -0.5f, 0.5f,-0.5f,  0,1,0,   0,1,   0.5f, 0.5f, 0.5f,  0,1,0,   1,0,   0.5f, 0.5f,-0.5f,  0,1,0,   1,1,
         0.5f, 0.5f, 0.5f,  0,1,0,   1,0,  -0.5f, 0.5f,-0.5f,  0,1,0,   0,1,  -0.5f, 0.5f, 0.5f,  0,1,0,   0,0,
    };
    Mesh mesh;
    std::vector<float> data(v, v + sizeof(v) / sizeof(float));
    uploadMesh(mesh, data);
    return mesh.VAO;
}
