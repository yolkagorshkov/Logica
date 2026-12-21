#pragma once
#include <SFML/Graphics.hpp>
#include <fstream>
#include <sstream>
#include <vector>
#include <stdexcept>

// смешно парсит все ненастоящие шейдеры в один файл
inline void loadCombinedShader(sf::Shader& shader, const std::vector<std::string>& filePaths) {
    std::stringstream combinedSource;

    for (const auto& path : filePaths) {
        std::ifstream file(path);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open shader part: " + path);
        }
        combinedSource << "// --- FILE: " << path << " ---\n";
        combinedSource << file.rdbuf() << "\n";
    }

    if (!shader.loadFromMemory(combinedSource.str(), sf::Shader::Type::Fragment)) {
        throw std::runtime_error("Failed to compile combined fragment shader");
    }
}