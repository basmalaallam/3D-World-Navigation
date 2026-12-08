#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

// Loads a vertex + fragment shader from files and has small helpers to set uniforms.
class Shader {
public:
    unsigned int ID = 0;

    void load(const char* vertexPath, const char* fragmentPath);
    void use() const { glUseProgram(ID); }

    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec2(const std::string& name, const glm::vec2& value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setVec4(const std::string& name, const glm::vec4& value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;
};
