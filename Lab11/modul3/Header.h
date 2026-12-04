#include <GL/glew.h>
#include <iostream>
#include <vector>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

enum class Figures { Quadrilateral, Fan, Pentagon };

void InitPentagon();
void InitShader();
void InitVBO();
void Draw(Figures fig);
void Release();
