#include "ShaderManager.h"
#include <stdexcept>
#include <utility>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName) {
    if (mShaders.find(shaderName) != mShaders.end()) {
        throw std::runtime_error("Shader already registered: " + shaderName);
    }

    if (!sf::Shader::isAvailable()) {
        throw std::runtime_error("Shaders are not supported");
    }

    auto shader = std::make_unique<sf::Shader>();

    if (!shader->loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
        throw std::runtime_error("Failed to load shader: " + shaderPath);
    }

    mShaders.emplace(shaderName, std::move(shader));
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);

    if (it == mShaders.end()) {
        throw std::out_of_range("Shader not found: " + shaderName);
    }

    return it->second.get();
}

}
