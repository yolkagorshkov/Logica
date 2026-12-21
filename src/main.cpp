#include <SFML/Graphics.hpp>
#include <iostream>
#include "./App/Application.hpp"


int main() {
    try {
        if (!sf::Shader::isAvailable()) {
            std::cerr << "Shaders aren't supported by this videocard!\n";
            return -1;
        }
        std::cout << "It's okay.\n";

        Application app(1920, 1080);
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}