#include "Header.h"

// Вершинный шейдер для обычных фигур.
const char* VertexShaderSource = R"(
 #version 330 core
 in vec2 coord;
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

// Вершинный шейдер градиентного круга.
const char* GradientVertexShaderSource = R"(
 #version 330 core
 in vec2 coord;
 in vec3 vertexColor;
 out vec3 fragmentColor;
 void main() {
     gl_Position = vec4(coord, 0.0, 1.0);
     fragmentColor = vertexColor;
 }
)";

// Фрагментный шейдер градиентного круга.
const char* GradientFragShaderSource = R"(
 #version 330 core
 in vec3 fragmentColor;
 out vec4 color;
 void main() {
     color = vec4(fragmentColor, 1.0);
 }
)";

struct Vertex {
    GLfloat x;
    GLfloat y;
};

struct GradientVertex {
    GLfloat x, y;
    GLfloat r, g, b;
};

GLuint Program;
GLuint UniformProgram;
GLuint GradientProgram;
GLuint VBO;

GLint Attrib_vertex;
GLint Uniform_color;
GLint GradientAttrib_vertex;
GLint GradientAttrib_color;

GLfloat FigureColor[4] = { 0.0f, 1.0f, 0.0f, 1.0f };

Vertex Quadrilateral[4] = {
    { -0.5f, -0.5f },
    { -0.3f, 0.5f },
    { 0.5f, 0.5f },
    { 0.3f, -0.5f }
};

Vertex Fan[8] = {
    { 0.0f, -0.6f },
    { -0.6f, 0.1f },
    //{ -0.65f, 0.35f },
    { -0.4f, 0.5f },
    { 0.0f, 0.6f },
    { 0.4f, 0.5f },
    //{ 0.65f, 0.35f },
    { 0.6f, 0.1f }
};

Vertex Pentagon[5];

const int GradientCircleSegments = 64;
// Центр + 64 точки окружности + повтор первой точки для замыкания.
const int GradientCircleVertexCount = GradientCircleSegments + 2;
GradientVertex GradientCircle[GradientCircleVertexCount];

void InitPentagon()
{
    for (int i = 0; i < 5; i++) {
        float angle = 2.0f * 3.14159265f * i / 5;
        Pentagon[i].x = 0.5f * cos(angle);
        Pentagon[i].y = 0.5f * sin(angle);
    }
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

    Attrib_vertex = glGetAttribLocation(Program, "coord");
    Uniform_color = glGetUniformLocation(UniformProgram, "figureColor");
    GradientAttrib_vertex = glGetAttribLocation(GradientProgram, "coord");
    GradientAttrib_color = glGetAttribLocation(GradientProgram, "vertexColor");

    if (Attrib_vertex == -1 || Uniform_color == -1 ||
        GradientAttrib_vertex == -1 || GradientAttrib_color == -1) {
        std::cout << "Could not find shader attribute or uniform\n";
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

void DrawFigure(Figures fig)
{
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(Attrib_vertex, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

    switch (fig) {
    case Figures::Quadrilateral:
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Quadrilateral), Quadrilateral);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        break;
    case Figures::Fan:
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Fan), Fan);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 6);
        break;
    case Figures::Pentagon:
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Pentagon), Pentagon);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 5);
        break;
    default:
        break;
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void DrawGradientCircle()
{
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(GradientCircle), GradientCircle);

    glEnableVertexAttribArray(GradientAttrib_vertex);
    glEnableVertexAttribArray(GradientAttrib_color);

    glVertexAttribPointer(GradientAttrib_vertex, 2, GL_FLOAT, GL_FALSE,
        sizeof(GradientVertex), (void*)0);
    glVertexAttribPointer(GradientAttrib_color, 3, GL_FLOAT, GL_FALSE,
        sizeof(GradientVertex), (void*)(2 * sizeof(GLfloat)));

    glDrawArrays(GL_TRIANGLE_FAN, 0, GradientCircleVertexCount);

    glDisableVertexAttribArray(GradientAttrib_vertex);
    glDisableVertexAttribArray(GradientAttrib_color);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Draw(Figures fig, bool useUniformColor)
{
    if (fig == Figures::GradientCircle) {
        glUseProgram(GradientProgram);
        DrawGradientCircle();
    }
    else {
        if (useUniformColor) {
            glUseProgram(UniformProgram);
            glUniform4fv(Uniform_color, 1, FigureColor);
        }
        else {
            glUseProgram(Program);
        }

        glEnableVertexAttribArray(Attrib_vertex);
        DrawFigure(fig);
        glDisableVertexAttribArray(Attrib_vertex);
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
