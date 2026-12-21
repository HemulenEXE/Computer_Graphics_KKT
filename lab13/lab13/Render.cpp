#include "Render.h"

#include <iostream>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

namespace
{
    const char* vertexShaderSource = R"(
        #version 330 core

        layout (location = 0) in vec3 position;
        layout (location = 1) in vec3 vertexColor;
        layout (location = 2) in vec2 texCoord;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;

        out vec3 fragmentColor;
        out vec2 fragmentTexCoord;

        void main() {
            gl_Position = projection * view * model * vec4(position, 1.0);
            fragmentColor = vertexColor;
            fragmentTexCoord = texCoord;
        }
    )";

    const char* fragShaderSource = R"(
        #version 330 core

        in vec3 fragmentColor;
        in vec2 fragmentTexCoord;

        out vec4 color;

        uniform sampler2D objectTexture;
        uniform vec3 tint;

        void main() {
            vec3 texColor = texture(objectTexture, fragmentTexCoord).rgb;
            vec3 base = mix(texColor, texColor * fragmentColor, 0.5);
            color = vec4(base * tint, 1.0);
        }
    )";

    void shaderLog(GLuint shader)
    {
        int infologLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
        if (infologLen > 1)
        {
            std::vector<char> infoLog(infologLen);
            glGetShaderInfoLog(shader, infologLen, nullptr, infoLog.data());
            std::cout << "InfoLog: " << infoLog.data() << std::endl;
        }
    }
}

GLuint initRenderShader()
{
    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vertexShaderSource, nullptr);
    glCompileShader(vShader);
    std::cout << "vertex shader\n";
    shaderLog(vShader);

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fragShaderSource, nullptr);
    glCompileShader(fShader);
    std::cout << "fragment shader\n";
    shaderLog(fShader);

    GLuint program = glCreateProgram();
    glAttachShader(program, vShader);
    glAttachShader(program, fShader);
    glLinkProgram(program);

    int linkOk = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linkOk);
    if (!linkOk)
        std::cout << "error link shaders\n";

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "objectTexture"), 0);
    glUseProgram(0);

    glDeleteShader(vShader);
    glDeleteShader(fShader);

    return program;
}

void destroyRenderShader(GLuint program)
{
    glDeleteProgram(program);
}

void drawScene(
    GLuint program,
    const std::vector<SceneObject>& objects,
    const glm::mat4& view,
    const glm::mat4& projection)
{
    if (objects.empty())
        return;

    glUseProgram(program);

    const GLint modelLocation = glGetUniformLocation(program, "model");
    const GLint tintLocation = glGetUniformLocation(program, "tint");

    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    // Все объекты используют один меш: VAO и текстура биндятся один раз,
    // в цикле меняется только матрица Model и оттенок экземпляра.
    const Mesh* mesh = objects.front().mesh;
    glBindVertexArray(mesh->vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mesh->texture);

    for (const SceneObject& object : objects)
    {
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(object.model));
        glUniform3fv(tintLocation, 1, glm::value_ptr(object.tint));
        glDrawArrays(GL_TRIANGLES, 0, mesh->vertexCount);
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}