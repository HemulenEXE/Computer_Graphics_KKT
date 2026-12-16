#include "Header.h"

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(
        sf::VideoMode({ 600, 600 }),
        "My OpenGL window",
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

    // Включаем проверку глубины
    glEnable(GL_DEPTH_TEST);

    // Инициализация шейдеров
    InitShader();

    // Создание геометрии
    InitTetrahedron();
    InitCube();

    // Инициализация VBO
    InitVBO();
    InitTextures();

    // Выбранная фигура
    Figures currentFig = Figures::Tetrahedron;

    // Таймер для расчёта времени между кадрами
    sf::Clock clock;

    bool running = true;
    while (running) {

        // Обработка событий
        while (const std::optional event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>()) {
                running = false;
                break;
            }
            else if (const auto* resized =
                event->getIf<sf::Event::Resized>()) {

                glViewport(
                    0, 0,
                    resized->size.x,
                    resized->size.y
                );
            }
            else if (const auto* keyPressed =
                event->getIf<sf::Event::KeyPressed>()) {

                // Выбор фигуры
                if (keyPressed->code == sf::Keyboard::Key::Num1)
                    currentFig = Figures::Tetrahedron;

                else if (keyPressed->code == sf::Keyboard::Key::Num2)
                    currentFig = Figures::Cube;

                else if (keyPressed->code == sf::Keyboard::Key::Num3)
                    currentFig = Figures::MixedTextureCube;
            }
        }

        if (!running) {
            break;
        }

        // Вычисляем время между кадрами
        float deltaTime = clock.restart().asSeconds();

        // Обрабатываем управление
        UpdateInput(currentFig, deltaTime);

        // Очистка экрана
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Отрисовка выбранной фигуры
        Draw(currentFig);

        window.display();
    }

    Release();

    return 0;
}