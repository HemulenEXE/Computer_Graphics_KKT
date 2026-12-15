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
    window.setActive(true);

    if (glewInit() != GLEW_OK) {
        std::cout << "GLEW initialization failed\n";
        return -1;
    }

    InitShader();
    InitVBO();
    InitPentagon();
    InitGradientCircle();

    Figures currentFig = Figures::Quadrilateral;
    bool useUniformColor = false;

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

                // Переключение между константным цветом и uniform.
                else if (keyPressed->code == sf::Keyboard::Key::Space)
                    useUniformColor = !useUniformColor;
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
        Draw(currentFig, useUniformColor);
        window.display();
    }

    Release();
    return 0;
}
