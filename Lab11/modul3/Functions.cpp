#include "Header.h"
#include <array>
#include <cstddef>

// Вершинный шейдер для обычных фигур.
const char* VertexShaderSource = R"(
 #version 330 core
 layout (location = 0) in vec2 coord;
 void main() {
     gl_Position = vec4(coord, 0.0, 1.0);
 }
)";

// Константный цвет.
const char* FragShaderSource = R"(
 #version 330 core
 out vec4 color;
 void main() {
     color = vec4(0, 1, 0, 1);
 }
)";

// Цвет через uniform.
const char* FragShaderUniformSource = R"(
 #version 330 core
 uniform vec4 figureColor;
 out vec4 color;
 void main() {
     color = figureColor;
 }
)";

// Вершинный шейдер для градиентной заливки.
const char* GradientVertexShaderSource = R"(
 #version 330 core
 layout (location = 0) in vec2 coord;
 layout (location = 1) in vec3 vertexColor;
 smooth out vec3 fragmentColor;
 void main() {
     gl_Position = vec4(coord, 0.0, 1.0);
     fragmentColor = vertexColor;
 }
)";

// Фрагментный шейдер получает интерполированный цвет.
const char* GradientFragShaderSource = R"(
 #version 330 core
 smooth in vec3 fragmentColor;
 out vec4 color;
 void main() {
     color = vec4(fragmentColor, 1.0);
 }
)";

struct Vertex {
    GLfloat x, y;
    GLfloat r, g, b;
};

GLuint Program;
GLuint UniformProgram;
GLuint GradientProgram;
GLuint VBO;

constexpr GLuint PositionAttribute = 0;
constexpr GLuint ColorAttribute = 1;
GLint Uniform_color;

GLfloat FigureColor[4] = { 0.0f, 1.0f, 0.0f, 1.0f };

constexpr Vertex Quadrilateral[] = {
    { -0.5f, -0.5f, 1.0f, 0.0f, 0.0f },
    { -0.3f,  0.5f, 0.0f, 1.0f, 0.0f },
    {  0.5f,  0.5f, 0.0f, 0.0f, 1.0f },
    {  0.3f, -0.5f, 1.0f, 1.0f, 0.0f }
};

constexpr Vertex Fan[] = {
    {  0.0f, -0.6f, 1.0f, 0.0f, 0.0f },
    { -0.6f,  0.1f, 1.0f, 1.0f, 0.0f },
    { -0.4f,  0.5f, 0.0f, 1.0f, 0.0f },
    {  0.0f,  0.6f, 0.0f, 1.0f, 1.0f },
    {  0.4f,  0.5f, 0.0f, 0.0f, 1.0f },
    {  0.6f,  0.1f, 1.0f, 0.0f, 1.0f }
};

template <std::size_t VertexCount>
constexpr auto MakeTriangles(const Vertex (&vertices)[VertexCount])
{
    std::array<Vertex, 3 * (VertexCount - 2)> triangles{};
    for (std::size_t i = 0; i < VertexCount - 2; ++i) {
        triangles[3 * i] = vertices[0];
        triangles[3 * i + 1] = vertices[i + 1];
        triangles[3 * i + 2] = vertices[i + 2];
    }
    return triangles;
}

constexpr auto QuadrilateralTriangles = MakeTriangles(Quadrilateral);
constexpr auto FanTriangles = MakeTriangles(Fan);
constexpr std::size_t PentagonVertexCount = 5;
std::array<Vertex, 3 * (PentagonVertexCount - 2)> PentagonTriangles;

const int GradientCircleSegments = 64;
// Центр + 64 точки окружности + повтор первой точки для замыкания.
const int GradientCircleVertexCount = GradientCircleSegments + 2;
Vertex GradientCircle[GradientCircleVertexCount];

void InitPentagon()
{
    Vertex vertices[PentagonVertexCount] = {
        { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f }
    };
    for (std::size_t i = 0; i < PentagonVertexCount; ++i) {
        float angle = 2.0f * 3.14159265f * i / PentagonVertexCount;
        vertices[i].x = 0.5f * cos(angle);
        vertices[i].y = 0.5f * sin(angle);
    }
    PentagonTriangles = MakeTriangles(vertices);
}

// Создаём круг: белый центр и разноцветная окружность.
void InitGradientCircle()
{
    const float pi = 3.14159265f;
    const float radius = 0.65f;

    GradientCircle[0] = { 0.0f, 0.0f, 1.0f, 1.0f, 1.0f };

    for (int i = 0; i <= GradientCircleSegments; i++) {
        int colorIndex = i % GradientCircleSegments;
        float angle = 2.0f * pi * i / GradientCircleSegments;
        float colorAngle = 2.0f * pi * colorIndex / GradientCircleSegments;

        float r = 0.5f + 0.5f * cos(colorAngle);
        float g = 0.5f + 0.5f * cos(colorAngle - 2.0f * pi / 3.0f);
        float b = 0.5f + 0.5f * cos(colorAngle + 2.0f * pi / 3.0f);

        GradientCircle[i + 1] = {
            radius * cos(angle), radius * sin(angle), r, g, b
        };
    }
}

void ShaderLog(unsigned int shader)
{
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        int charsWritten = 0;
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cout << "InfoLog: " << infoLog.data() << std::endl;
    }
}

bool CompileShader(GLuint shader)
{
    glCompileShader(shader);
    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    ShaderLog(shader);

    if (status != GL_TRUE)
        std::cout << "Shader compilation failed\n";

    return status == GL_TRUE;
}

void checkOpenGLerror()
{
    GLenum error;
    while ((error = glGetError()) != GL_NO_ERROR) {
        std::cout << "OpenGL error: ";
        switch (error) {
        case GL_INVALID_ENUM: std::cout << "GL_INVALID_ENUM"; break;
        case GL_INVALID_VALUE: std::cout << "GL_INVALID_VALUE"; break;
        case GL_INVALID_OPERATION: std::cout << "GL_INVALID_OPERATION"; break;
        case GL_OUT_OF_MEMORY: std::cout << "GL_OUT_OF_MEMORY"; break;
        case GL_INVALID_FRAMEBUFFER_OPERATION: std::cout << "GL_INVALID_FRAMEBUFFER_OPERATION"; break;
        default: std::cout << "Unknown error (" << error << ")"; break;
        }
        std::cout << std::endl;
    }
}

GLuint CreateProgram(const char* vertexShaderSource, const char* fragmentShaderSource)
{
    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vertexShaderSource, NULL);

    if (!CompileShader(vShader)) {
        glDeleteShader(vShader);
        return 0;
    }

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fragmentShaderSource, NULL);

    if (!CompileShader(fShader)) {
        glDeleteShader(vShader);
        glDeleteShader(fShader);
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vShader);
    glAttachShader(program, fShader);
    glLinkProgram(program);

    GLint link_ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &link_ok);

    if (!link_ok) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        if (logLength > 1) {
            std::vector<char> infoLog(logLength);
            glGetProgramInfoLog(program, logLength, NULL, infoLog.data());
            std::cout << "Program link error: " << infoLog.data() << std::endl;
        }
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vShader);
    glDeleteShader(fShader);
    return program;
}

void InitShader()
{
    Program = CreateProgram(VertexShaderSource, FragShaderSource);
    UniformProgram = CreateProgram(VertexShaderSource, FragShaderUniformSource);
    GradientProgram = CreateProgram(GradientVertexShaderSource, GradientFragShaderSource);

    if (Program == 0 || UniformProgram == 0 || GradientProgram == 0)
        return;

    Uniform_color = glGetUniformLocation(UniformProgram, "figureColor");
    if (Uniform_color == -1) {
        std::cout << "Could not find figureColor uniform\n";
        return;
    }

    checkOpenGLerror();
}

void InitVBO()
{
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GradientCircle), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkOpenGLerror();
}

void SetFigureColor(float r, float g, float b, float a)
{
    FigureColor[0] = r;
    FigureColor[1] = g;
    FigureColor[2] = b;
    FigureColor[3] = a;
}

void DrawVertices(const Vertex* vertices, GLsizei count, GLenum primitive)
{
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Vertex) * count, vertices);
    glEnableVertexAttribArray(PositionAttribute);
    glEnableVertexAttribArray(ColorAttribute);
    glVertexAttribPointer(PositionAttribute, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(ColorAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, r)));
    glDrawArrays(primitive, 0, count);
    glDisableVertexAttribArray(ColorAttribute);
    glDisableVertexAttribArray(PositionAttribute);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Draw(Figures fig, FillMode fillMode)
{
    if (fig == Figures::GradientCircle)
        fillMode = FillMode::Gradient;

    switch (fillMode) {
    case FillMode::Constant:
        glUseProgram(Program);
        break;
    case FillMode::Uniform:
        glUseProgram(UniformProgram);
        glUniform4fv(Uniform_color, 1, FigureColor);
        break;
    case FillMode::Gradient:
        glUseProgram(GradientProgram);
        break;
    }

    switch (fig) {
    case Figures::Quadrilateral:
        DrawVertices(QuadrilateralTriangles.data(), static_cast<GLsizei>(QuadrilateralTriangles.size()), GL_TRIANGLES);
        break;
    case Figures::Fan:
        DrawVertices(FanTriangles.data(), static_cast<GLsizei>(FanTriangles.size()), GL_TRIANGLES);
        break;
    case Figures::Pentagon:
        DrawVertices(PentagonTriangles.data(), static_cast<GLsizei>(PentagonTriangles.size()), GL_TRIANGLES);
        break;
    case Figures::GradientCircle:
        DrawVertices(GradientCircle, GradientCircleVertexCount, GL_TRIANGLE_FAN);
        break;
    }

    glUseProgram(0);
    checkOpenGLerror();
}

void Release()
{
    glDeleteProgram(Program);
    glDeleteProgram(UniformProgram);
    glDeleteProgram(GradientProgram);
    glDeleteBuffers(1, &VBO);
}
