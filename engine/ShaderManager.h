#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

class ShaderManager {
public:
    ShaderManager() = default;
    ~ShaderManager() = default;

    void RegisterShader(const std::string& shaderPath, const std::string& shaderName);
    sf::Shader* GetShader(const std::string& shaderName);
    bool HasShader(const std::string& shaderName) const {
        return mShaders.find(shaderName) != mShaders.end();
    }

private:
    std::unordered_map<std::string, std::unique_ptr<sf::Shader>> mShaders;
};

}
