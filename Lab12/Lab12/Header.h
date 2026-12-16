#include <GL/glew.h>
#include <iostream>
#include <vector>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

enum class Figures { Tetrahedron, Cube, MixedTextureCube };

extern float tetraX;
extern float tetraY;
extern float tetraZ;
extern float tetraRotationX;
extern float tetraRotationY;

extern const float cubeX;
extern const float cubeY;
extern const float cubeZ;
extern const float cubeRotationX;
extern const float cubeRotationY;

void InitTetrahedron();
void InitCube();
void InitShader();
void InitVBO();
void InitTextures();
void Draw(Figures fig);
void UpdateInput(Figures currentFig, float deltaTime);
void Release();
