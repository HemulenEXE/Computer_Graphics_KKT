#include "Render.h"

#include <iostream>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

namespace
{
    const char* vertexInstancedShaderSource = R"(
        #version 330 core

        layout (location = 0) in vec3 position;
        layout (location = 1) in vec3 vertexColor;
        layout (location = 2) in vec2 texCoord;

        layout (location = 3) in mat4 instanceModel;

        uniform mat4 view;
        uniform mat4 projection;

        out vec3 fragmentColor;
        out vec2 fragmentTexCoord;

        void main() {
            gl_Position = projection * view * instanceModel * vec4(position, 1.0);
            fragmentColor = vertexColor;
            fragmentTexCoord = texCoord;
        }
    )";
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

        void main() {
            vec3 texColor = texture(objectTexture, fragmentTexCoord).rgb;
            vec3 base = mix(texColor, texColor * fragmentColor, 0.5);
            color = vec4(base, 1.0);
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

GLuint createShaderProgram(const char* vertexShaderSource)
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

GLuint initRenderShader()
{
    return createShaderProgram(vertexShaderSource);
}

GLuint initInstancedRenderShader()
{
    return createShaderProgram(vertexInstancedShaderSource);
}

void destroyRenderShader(GLuint program)
{
    glDeleteProgram(program);
}

void drawObject(
    GLuint program,
    const Mesh& mesh,
    GLuint texture,
    const glm::mat4& model,
    const glm::mat4& view,
    const glm::mat4& projection)
{
    glUseProgram(program);

    glUniformMatrix4fv(
        glGetUniformLocation(program, "model"),
        1, GL_FALSE, glm::value_ptr(model)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(program, "view"),
        1, GL_FALSE, glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(program, "projection"),
        1, GL_FALSE, glm::value_ptr(projection)
    );

    glBindVertexArray(mesh.vao);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glUseProgram(0);
}

void drawInstancedObjects(
    GLuint program,
    const Mesh& mesh,
    const std::vector<SceneObject>& objects,
    std::size_t firstObject,
    const glm::mat4& view,
    const glm::mat4& projection)
{
    if (objects.size() <= firstObject)
        return;

    std::vector<InstanceData> instances;
    instances.reserve(objects.size() - firstObject);

    // Собираем матрицы только планет, пропуская Солнце
    for (std::size_t i = firstObject; i < objects.size(); ++i)
    {
        instances.push_back({ objects[i].model });
    }

    glUseProgram(program);

    glUniformMatrix4fv(
        glGetUniformLocation(program, "view"),
        1, GL_FALSE, glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(program, "projection"),
        1, GL_FALSE, glm::value_ptr(projection)
    );

    glBindVertexArray(mesh.vao);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mesh.texture);

    // Обновляем буфер матриц экземпляров
    glBindBuffer(GL_ARRAY_BUFFER, mesh.instanceVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        instances.size() * sizeof(InstanceData),
        instances.data(),
        GL_DYNAMIC_DRAW
    );

    // Один вызов отрисовки для всех планет
    glDrawArraysInstanced(
        GL_TRIANGLES,
        0,
        mesh.vertexCount,
        static_cast<GLsizei>(instances.size())
    );

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glUseProgram(0);
}