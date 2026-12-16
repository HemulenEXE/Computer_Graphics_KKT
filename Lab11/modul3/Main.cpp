#include "Header.h"

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(
        sf::VideoMode({ 600, 600 }),
        "Lab 11 | 1-4: figure | Space: fill mode | R/G/B/Y: uniform color",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );

    window.setVerticalSyncEnabled(true);
    window.setKeyRepeatEnabled(false);
    if (!window.setActive(true)) {
        std::cout << "OpenGL context activation failed\n";
        return -1;
    }

    if (glewInit() != GLEW_OK) {
        std::cout << "GLEW initialization failed\n";
        return -1;
    }

    InitShader();
    InitVBO();
    InitPentagon();
    InitGradientCircle();

    Figures currentFig = Figures::Quadrilateral;
    FillMode fillMode = FillMode::Constant;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                glViewport(0, 0, resized->size.x, resized->size.y);
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Num1)
                    currentFig = Figures::Quadrilateral;
                else if (keyPressed->code == sf::Keyboard::Key::Num2)
                    currentFig = Figures::Fan;
                else if (keyPressed->code == sf::Keyboard::Key::Num3)
                    currentFig = Figures::Pentagon;
                else if (keyPressed->code == sf::Keyboard::Key::Num4)
                    currentFig = Figures::GradientCircle;

                else if (keyPressed->code == sf::Keyboard::Key::Space) {
                    switch (fillMode) {
                    case FillMode::Constant: fillMode = FillMode::Uniform; break;
                    case FillMode::Uniform: fillMode = FillMode::Gradient; break;
                    case FillMode::Gradient: fillMode = FillMode::Constant; break;
                    }
                }
                else if (keyPressed->code == sf::Keyboard::Key::R)
                    SetFigureColor(1.0f, 0.0f, 0.0f, 1.0f);
                else if (keyPressed->code == sf::Keyboard::Key::G)
                    SetFigureColor(0.0f, 1.0f, 0.0f, 1.0f);
                else if (keyPressed->code == sf::Keyboard::Key::B)
                    SetFigureColor(0.0f, 0.0f, 1.0f, 1.0f);
                else if (keyPressed->code == sf::Keyboard::Key::Y)
                    SetFigureColor(1.0f, 1.0f, 0.0f, 1.0f);
            }
        }

        if (!window.isOpen())
            break;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        Draw(currentFig, fillMode);
        window.display();
    }

    Release();
    return 0;
}
