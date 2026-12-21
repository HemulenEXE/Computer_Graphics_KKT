#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include <GL/glew.h>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

#include "Camera.h"
#include "Shading.h"
#include "DemoMeshes.h"
#include "DemoScene.h"

namespace
{
    const char* modelName(int model)
    {
        switch (model)
        {
        case ShadingPhong: return "Phong";
        case ShadingToon: return "Toon";
        case ShadingMinnaert: return "Minnaert";
        case ShadingOrenNayar: return "Oren-Nayar";
        default: return "Emissive";
        }
    }

    sf::String utf8(const std::string& s)
    {
        return sf::String::fromUtf8(s.begin(), s.end());
    }

    // HUD: текущие параметры + подписи столбцов прямо над объектами
    void drawHud(
        sf::RenderWindow& window,
        const sf::Font* font,
        const DemoScene& scene,
        const ShadingSettings& settings,
        const glm::mat4& view,
        const glm::mat4& projection)
    {
        if (!font)
            return;

        const sf::Vector2u size = window.getSize();
        const LightSettings& lights = scene.getLights();

        window.pushGLStates();

        sf::Text text(*font);
        text.setCharacterSize(16);
        text.setFillColor(sf::Color(235, 235, 235));
        text.setOutlineColor(sf::Color(0, 0, 0));
        text.setOutlineThickness(1.0f);

        auto drawLine = [&](float y, const std::string& s) {
            text.setString(utf8(s));
            text.setPosition({ 12.0f, y });
            window.draw(text);
        };

        drawLine(8.0f, "Lab 14 — часть 3: модели освещения");
        const std::string mode = scene.getModelOverride() < 0
            ? "модели по столбцам: Phong | Toon | Minnaert"
            : std::string("все объекты: ") + modelName(scene.getModelOverride());
        drawLine(30.0f, "Режим: " + mode);

        std::ostringstream line;
        line << std::fixed << std::setprecision(2)
             << "Блеск: " << settings.shininess << " [-/=]    Ступени toon: " << settings.toonLevels
             << " [[/]]    Minnaert k: " << settings.minnaertK << " [,/.]    Oren sigma: "
             << settings.orenSigma << " [; / ']";
        drawLine(52.0f, line.str());
        line.str("");

        line << "Свет: солнце [O] " << (lights.dirEnabled ? "вкл" : "выкл")
             << " | лампа [P] " << (lights.pointEnabled ? "вкл" : "выкл")
             << " | орбита лампы [F] " << (scene.isLightOrbitEnabled() ? "вкл" : "выкл");
        drawLine(74.0f, line.str());

        drawLine(static_cast<float>(size.y) - 48.0f,
                 "0 — по столбцам · 1 Phong · 2 Toon · 3 Minnaert · 4 Oren-Nayar · R — сброс");
        drawLine(static_cast<float>(size.y) - 26.0f,
                 "Камера: W/S/A/D + Space/Shift, ПКМ+мышь или стрелки · Esc — выход");

        // Подписи столбцов: 3D-точка над сценой проецируется на экран
        text.setCharacterSize(22);
        const glm::vec4 viewport(0.0f, 0.0f, static_cast<float>(size.x), static_cast<float>(size.y));
        auto drawLabel = [&](const glm::vec3& worldPos, const std::string& s) {
            const glm::vec3 p = glm::project(worldPos, view, projection, viewport);
            if (p.z < 0.0f || p.z > 1.0f)
                return;
            text.setString(utf8(s));
            const sf::FloatRect bounds = text.getLocalBounds();
            text.setOrigin({ bounds.position.x + bounds.size.x * 0.5f, 0.0f });
            text.setPosition({ p.x, static_cast<float>(size.y) - p.y });
            window.draw(text);
        };

        if (scene.getModelOverride() < 0)
            for (int col = 0; col < 3; ++col)
                drawLabel(scene.getColumnLabelPosition(col), modelName(col));
        else
            drawLabel(scene.getColumnLabelPosition(1),
                      std::string("Все: ") + modelName(scene.getModelOverride()));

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
        "Lab 14 - Lighting Models (Phong / Toon / Minnaert)",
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
    glClearColor(0.06f, 0.07f, 0.12f, 1.0f);

    // Заглушки участника 1: процедурные меши + текстуры (будут .obj + файлы)
    const GLuint floorTexture = createCheckerTexture();
    const GLuint cubeTexture = createCheckerTexture();
    const GLuint sphereTexture = createSolidTexture(235, 228, 218);
    const GLuint torusTexture = createStripesTexture();

    Mesh sphere = createSphereMesh(1.15f, 48, 32, sphereTexture);
    Mesh torus = createTorusMesh(0.8f, 0.35f, 64, 32, torusTexture);
    Mesh cube = createCubeMesh(1.6f, cubeTexture);
    Mesh plane = createPlaneMesh(40.0f, floorTexture);

    // Часть 3: шейдер с моделями освещения
    const GLuint program = initShadingProgram();

    Camera camera(glm::vec3(0.0f, 7.5f, 15.0f), -90.0f, -22.0f);
    DemoScene scene;
    scene.init(&sphere, &torus, &cube, &plane);

    ShadingSettings shading;
    LightSettings& lights = scene.getLights();

    // Шрифт для HUD (системный, есть на любой Windows)
    sf::Font font;
    bool fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    if (!fontLoaded)
        fontLoaded = font.openFromFile("C:/Windows/Fonts/segoeui.ttf");
    if (!fontLoaded)
        std::cout << "HUD font not found, on-screen text disabled\n";

    std::cout << "Lab 14 - part 3: lighting models (Phong / Toon / Minnaert / Oren-Nayar)\n"
              << "  0 - per-column models, 1/2/3/4 - force Phong/Toon/Minnaert/Oren-Nayar\n"
              << "  -/= - shininess, [/] - toon levels, ,/. - Minnaert k, ;/' - Oren sigma\n"
              << "  O - sun on/off, P - point light on/off, F - light orbit on/off, R - reset\n"
              << "  Camera: WASD + Space/Shift, right mouse drag or arrows. Escape - quit\n";

    sf::Clock clock;
    sf::Vector2i lastMousePos = sf::Mouse::getPosition(window);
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
                switch (keyPressed->code) {
                case sf::Keyboard::Key::Escape: running = false; break;

                // Диспетчеризация моделей: uniform uShadingModel на объект
                case sf::Keyboard::Key::Num0: scene.setModelOverride(-1); break;
                case sf::Keyboard::Key::Num1: scene.setModelOverride(ShadingPhong); break;
                case sf::Keyboard::Key::Num2: scene.setModelOverride(ShadingToon); break;
                case sf::Keyboard::Key::Num3: scene.setModelOverride(ShadingMinnaert); break;
                case sf::Keyboard::Key::Num4: scene.setModelOverride(ShadingOrenNayar); break;

                // Источники света (заглушка каркаса участника 2)
                case sf::Keyboard::Key::O: lights.dirEnabled = !lights.dirEnabled; break;
                case sf::Keyboard::Key::P: lights.pointEnabled = !lights.pointEnabled; break;
                case sf::Keyboard::Key::F: scene.setLightOrbitEnabled(!scene.isLightOrbitEnabled()); break;

                // Параметры моделей освещения -> uniform-переменные
                case sf::Keyboard::Key::Hyphen:
                    shading.shininess = std::max(2.0f, shading.shininess / 1.25f); break;
                case sf::Keyboard::Key::Equal:
                    shading.shininess = std::min(512.0f, shading.shininess * 1.25f); break;
                case sf::Keyboard::Key::LBracket:
                    shading.toonLevels = std::max(2, shading.toonLevels - 1); break;
                case sf::Keyboard::Key::RBracket:
                    shading.toonLevels = std::min(8, shading.toonLevels + 1); break;
                case sf::Keyboard::Key::Comma:
                    shading.minnaertK = std::max(0.0f, shading.minnaertK - 0.1f); break;
                case sf::Keyboard::Key::Period:
                    shading.minnaertK = std::min(2.0f, shading.minnaertK + 0.1f); break;
                case sf::Keyboard::Key::Semicolon:
                    shading.orenSigma = std::max(0.0f, shading.orenSigma - 0.1f); break;
                case sf::Keyboard::Key::Apostrophe:
                    shading.orenSigma = std::min(1.5f, shading.orenSigma + 0.1f); break;

                case sf::Keyboard::Key::R:
                    shading = ShadingSettings{};
                    scene.setModelOverride(-1);
                    scene.setLightOrbitEnabled(true);
                    lights.dirEnabled = true;
                    lights.pointEnabled = true;
                    break;
                default: break;
                }
            }
            else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
                const sf::Vector2i pos = moved->position;
                if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) {
                    camera.processMouseMovement(
                        static_cast<float>(pos.x - lastMousePos.x),
                        static_cast<float>(pos.y - lastMousePos.y));
                }
                lastMousePos = pos;
            }
            else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                lastMousePos = pressed->position;
            }
        }

        if (!running)
            break;
        const float deltaTime = clock.restart().asSeconds();

        camera.processKeyboard(deltaTime);
        scene.update(deltaTime);

        const sf::Vector2u size = window.getSize();
        const float aspect = static_cast<float>(size.x) / static_cast<float>(size.y);
        const glm::mat4 view = camera.getViewMatrix();
        const glm::mat4 projection = camera.getProjectionMatrix(aspect);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawScene(program, scene.getObjects(), view, projection,
                  camera.getPosition(), scene.getLights(), shading);

        drawHud(window, fontLoaded ? &font : nullptr, scene, shading, view, projection);
        window.display();
    }

    destroyMesh(sphere);
    destroyMesh(torus);
    destroyMesh(cube);
    destroyMesh(plane);
    destroyShadingProgram(program);

    return 0;
}