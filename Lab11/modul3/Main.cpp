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

	Figures currentFig = Figures::Quadrilateral;

	while (window.isOpen()) {
		while (const std::optional event = window.pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				window.close();

			}
			else if (const auto* resized =
				event->getIf<sf::Event::Resized>()) {
				glViewport(0, 0,
					resized->size.x,
					resized->size.y);
			}
			else if (const auto* keyPressed =
				event->getIf<sf::Event::KeyPressed>()) {
				if (keyPressed->code == sf::Keyboard::Key::Num1)
					currentFig = Figures::Quadrilateral;

				else if (keyPressed->code == sf::Keyboard::Key::Num2)
					currentFig = Figures::Fan;

				else if (keyPressed->code == sf::Keyboard::Key::Num3)
				{
					InitPentagon();
					currentFig = Figures::Pentagon;
				}
			}
		}

		if (!window.isOpen()) {
			break;
		}

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		Draw(currentFig);
		window.display();
	}

	Release();
	return 0;
}