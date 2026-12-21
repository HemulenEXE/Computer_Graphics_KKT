#pragma once

#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

#include "SolarSystem.h"

GLuint initRenderShader();
GLuint initInstancedRenderShader();
void destroyRenderShader(GLuint program);

//Отрисока центрального объекта солнечной системы 
void drawObject(
    GLuint program,
    const Mesh& mesh,
    GLuint texture,
    const glm::mat4& model,
    const glm::mat4& view,
    const glm::mat4& projection
);
//Отрисовка инстанцированных объектов (орбита)
void drawInstancedObjects(
    GLuint program,
    const Mesh& mesh,
    const std::vector<SceneObject>& objects,
    std::size_t firstObject,
    const glm::mat4& view,
    const glm::mat4& projection
);