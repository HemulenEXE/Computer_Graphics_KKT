#pragma once
#include <GL/glew.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

enum class Figures { Quadrilateral, Fan, Pentagon, GradientCircle };
enum class FillMode { Constant, Uniform, Gradient };

void InitPentagon();
void InitGradientCircle();
void InitShader();
void InitVBO();
void Draw(Figures fig, FillMode fillMode);
void SetFigureColor(float r, float g, float b, float a);
void Release();
