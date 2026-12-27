#include <iostream>
#include <stdexcept>

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <GL/glew.h>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>
#include <Windows.h>

#include "Camera.h"
#include "SolarSystem.h"
#include "Mesh.h"
#include "Render.h"

namespace
{
    std::filesystem::path getAssetDirectory()
    {
        std::wstring executable(32768, L'\0');
        const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
        if (length == 0 || length >= executable.size())
            throw std::runtime_error("Could not find executable directory");

        executable.resize(length);
        return std::filesystem::path(executable).parent_path() / "assets";
    }
}

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(
        sf::VideoMode({ 1280, 720 }),
        "Lab 13 - Solar System (Camera + Orbits)",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );

    window.setVerticalSyncEnabled(true);
    if (!window.setActive(true)) {
        std::cout << "Could not activate the OpenGL context\n";
        return -1;
    }

    if (glewInit() != GLEW_OK) {
        std::cout << "GLEW initialization failed\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.05f, 0.10f, 1.0f);

    
    Mesh saucerMesh;
    GLuint sunTexture = 0;
    try
    {
        const auto assets = getAssetDirectory();
        saucerMesh = loadMesh(assets / "saucer.obj", assets / "saucer_planets.png");
        sunTexture = loadTexture(assets / "saucer_sun.png");
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        destroyMesh(saucerMesh);
        return -1;
    }

    const GLuint sunProgram = initRenderShader();
    const GLuint planetProgram = initInstancedRenderShader();

    // Часть 3: камера и логика орбит
    Camera camera;
    SolarSystem solarSystem;
    solarSystem.init(&saucerMesh);

    std::cout << "Controls:\n"
              << "  W/S - move along view direction (front)\n"
              << "  A/D - strafe left/right\n"
              << "  Space/Shift - move up/down\n"
              << "  Right mouse button + drag - look around (yaw/pitch)\n"
              << "  Arrow keys - look around\n"
              << "  Escape - quit\n";

    sf::Clock clock;
    sf::Vector2i lastMousePos = sf::Mouse::getPosition(window);

    bool running = true;
    while (running) {
        // Обработка событий
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                running = false;
                break;
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                glViewport(0, 0, resized->size.x, resized->size.y);
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Escape)
                    running = false;
            }
            else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
                // Поворот камеры только при зажатой правой кнопке мыши
                const sf::Vector2i pos = moved->position;
                if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) {
                    camera.processMouseMovement(
                        static_cast<float>(pos.x - lastMousePos.x),
                        static_cast<float>(pos.y - lastMousePos.y));
                }
                lastMousePos = pos;
            }
            else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                // Чтобы при захвате мыши не было скачка взгляда
                lastMousePos = pressed->position;
            }
        }

        if (!running)
            break;

        // Время, прошедшее с прошлого кадра
        const float deltaTime = clock.restart().asSeconds();

        // Обновление камеры и матриц Model всех объектов сцены
        camera.processKeyboard(deltaTime);
        solarSystem.update(deltaTime);

        const sf::Vector2u size = window.getSize();
        const float aspect = static_cast<float>(size.x) / static_cast<float>(size.y);
        const glm::mat4 view = camera.getViewMatrix();
        const glm::mat4 projection = camera.getProjectionMatrix(aspect);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const auto& objects = solarSystem.getObjects();
        // Солнце — отдельная отрисовка
        drawObject(
            sunProgram,
            saucerMesh,
            sunTexture,
            objects[0].model,
            view,
            projection
        );

        // Пять планет — один instanced draw call
        drawInstancedObjects(
            planetProgram,
            saucerMesh,
            objects,
            1,
            view,
            projection
        );
        window.display();
    }

    glDeleteTextures(1, &sunTexture);
    destroyMesh(saucerMesh);
    destroyRenderShader(sunProgram);
    destroyRenderShader(planetProgram);

    return 0;
}
