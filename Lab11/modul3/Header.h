#pragma once
#include <GL/glew.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

enum class Figures { Quadrilateral, Fan, Pentagon, GradientCircle };

void InitPentagon();
void InitGradientCircle();
void InitShader();
void InitVBO();
void Draw(Figures fig, bool useUniformColor);
void SetFigureColor(float r, float g, float b, float a);
void Release();
