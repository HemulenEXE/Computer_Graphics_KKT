#pragma once

#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

#include "SolarSystem.h"

// ВРЕМЕННЫЙ минимальный рендер для проверки камеры и орбит.
// Участник 2 заменит его своим пайплайном (шейдеры + инстансинг).
GLuint initRenderShader();
void destroyRenderShader(GLuint program);

// Отрисовка всех объектов сцены: геометрия общая (один VAO),
// для каждого экземпляра меняется только uniform model.
void drawScene(
    GLuint program,
    const std::vector<SceneObject>& objects,
    const glm::mat4& view,
    const glm::mat4& projection);