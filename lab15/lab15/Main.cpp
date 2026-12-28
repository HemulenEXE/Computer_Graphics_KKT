#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>

#include <GL/glew.h>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

#include "Camera.h"
#include "Shaders.h"
#include "Scene.h"

namespace
{
    sf::String utf8(const std::string& s)
    {
        return sf::String::fromUtf8(s.begin(), s.end());
    }

    // HUD: счет доставки, режим камеры и подсказки по управлению
    void drawHud(sf::RenderWindow& window, const sf::Font* font, const Scene& scene, const ChaseCamera& camera)
    {
        if (!font)
            return;

        const sf::Vector2u size = window.getSize();

        window.pushGLStates();

        sf::Text text(*font);
        text.setCharacterSize(16);
        text.setFillColor(sf::Color(240, 240, 240));
        text.setOutlineColor(sf::Color(0, 0, 0));
        text.setOutlineThickness(1.0f);

        auto drawLine = [&](float y, const std::string& s) {
            text.setString(utf8(s));
            text.setPosition({ 12.0f, y });
            window.draw(text);
            };

        drawLine(8.0f, "Lab 15 — доставка посылок на дирижабле");

        std::ostringstream line;
        line << "Доставлено: " << scene.getDelivered() << "   Сброшено: " << scene.getDropped();
        drawLine(30.0f, line.str());

        drawLine(52.0f, camera.isAimMode()
            ? "Камера: ПРИЦЕЛ (под дирижаблем) · C — вернуть вид сзади"
            : "Камера: сзади сверху · C — режим прицеливания");

        drawLine(static_cast<float>(size.y) - 48.0f,
            "W/S — вперёд/назад · A/D — поворот · Q/E — вбок · Space/Shift — вверх/вниз");
        drawLine(static_cast<float>(size.y) - 26.0f,
            "Enter — сбросить посылку · C — прицел · Esc — выход");

        // Прицел в режиме aiming (задание 20)
        if (camera.isAimMode()) {
            const sf::Vector2f center(size.x * 0.5f, size.y * 0.5f);
            sf::CircleShape ring(16.0f);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineColor(sf::Color(255, 90, 70));
            ring.setOutlineThickness(2.0f);
            ring.setOrigin({ 16.0f, 16.0f });
            ring.setPosition(center);
            window.draw(ring);

            sf::RectangleShape hLine({ 44.0f, 2.0f });
            hLine.setOrigin({ 22.0f, 1.0f });
            hLine.setPosition(center);
            hLine.setFillColor(sf::Color(255, 90, 70));
            window.draw(hLine);

            sf::RectangleShape vLine({ 2.0f, 44.0f });
            vLine.setOrigin({ 1.0f, 22.0f });
            vLine.setPosition(center);
            vLine.setFillColor(sf::Color(255, 90, 70));
            window.draw(vLine);
        }

        window.popGLStates();
    }
}

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::RenderWindow window(
        sf::VideoMode({ 1280, 720 }),
        "Lab 15 - Airship Parcel Delivery",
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
    // Цвет неба совпадает с цветом тумана в шейдере
    glClearColor(0.62f, 0.72f, 0.85f, 1.0f);

    const GLuint program = initShadingProgram();

    Scene scene;
    scene.init();

    ChaseCamera camera;
    camera.update(0.0f, scene.getShipPosition(), scene.getShipForward());

    RenderSettings render; // туман к горизонту

    // Шрифт для HUD (системный, есть на любой Windows)
    sf::Font font;
    bool fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    if (!fontLoaded)
        fontLoaded = font.openFromFile("C:/Windows/Fonts/segoeui.ttf");
    if (!fontLoaded)
        std::cout << "HUD font not found, on-screen text disabled\n";

    std::cout << "Lab 15 - airship parcel delivery\n"
              << "  W/S - forward/back, A/D - turn, Q/E - strafe, Space/Shift - up/down\n"
              << "  Enter - drop parcel, C - aiming camera under the airship, Esc - quit\n";

    sf::Clock clock;
    bool running = true;
    while (running) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                running = false;
                break;
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                glViewport(0, 0, resized->size.x, resized->size.y);
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                // Скан-коды: физические клавиши, работают при любой раскладке
                switch (keyPressed->scancode) {
                case sf::Keyboard::Scan::Escape: running = false; break;
                case sf::Keyboard::Scan::C:
                    camera.toggleAimMode();
                    scene.setHideShip(camera.isAimMode());
                    break;
                case sf::Keyboard::Scan::Enter: scene.dropParcel(); break;
                default: break;
                }
            }
        }

        if (!running)
            break;
        const float deltaTime = std::min(clock.restart().asSeconds(), 0.05f);

        scene.handleInput(deltaTime);
        scene.update(deltaTime);
        camera.update(deltaTime, scene.getShipPosition(), scene.getShipForward());

        const sf::Vector2u size = window.getSize();
        const float aspect = static_cast<float>(size.x) / static_cast<float>(size.y);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawScene(program, scene.getObjects(),
                  camera.getViewMatrix(), camera.getProjectionMatrix(aspect),
                  camera.getPosition(), scene.getLights(), render, scene.getTime());

        drawHud(window, fontLoaded ? &font : nullptr, scene, camera);
        window.display();
    }

    destroyShadingProgram(program);

    return 0;
}