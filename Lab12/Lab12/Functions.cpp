#include "Header.h"
#include <algorithm>
#include <array>
#include <cstddef>

// Исходный код вершинного шейдера
const char* VertexShaderSource = R"(
    #version 330 core

    in vec3 position;
    in vec3 vertexColor;
    in vec2 texCoord;

    out vec3 fragmentColor;
    out vec2 fragmentTexCoord;

    uniform vec3 offset;
    uniform vec2 rotation;

    void main() {
        float cosX = cos(rotation.x);
        float sinX = sin(rotation.x);

        float cosY = cos(rotation.y);
        float sinY = sin(rotation.y);

        // Поворот вокруг оси X
        vec3 rotated = vec3(
            position.x,
            position.y * cosX - position.z * sinX,
            position.y * sinX + position.z * cosX
        );

        // Поворот вокруг оси Y
        rotated = vec3(
            rotated.x * cosY + rotated.z * sinY,
            rotated.y,
            -rotated.x * sinY + rotated.z * cosY
        );

        // Перемещение объекта
        gl_Position = vec4(rotated + offset, 1.0);

        // Передача цвета во фрагментный шейдер
        fragmentColor = vertexColor;
        fragmentTexCoord = texCoord;
    }
)";

// Исходный код фрагментного шейдера
const char* FragShaderSource = R"(
    #version 330 core

    in vec3 fragmentColor;
    in vec2 fragmentTexCoord;

    out vec4 color;

    uniform int textureMode;
    uniform sampler2D firstTexture;
    uniform sampler2D secondTexture;
    uniform float colorInfluence;
    uniform float textureMix;

    void main() {
        if (textureMode == 0) {
            color = vec4(fragmentColor, 1.0);
        } else {
            vec3 firstColor = texture(firstTexture, fragmentTexCoord).rgb;
            if (textureMode == 1) {
                color = vec4(mix(firstColor, firstColor * fragmentColor, colorInfluence), 1.0);
            } else {
                vec3 secondColor = texture(secondTexture, fragmentTexCoord).rgb;
                color = vec4(mix(firstColor, secondColor, textureMix), 1.0);
            }
        }
    }
)";

struct Vertex {
	GLfloat x, y, z;
	GLfloat r, g, b;
	GLfloat u = 0.0f, v = 0.0f;
};

GLuint Program;
GLuint VBO; 
GLuint VAO;
GLuint cubeTextures[2];

GLint Attrib_position;
GLint Attrib_color;
GLint Attrib_texCoord;

GLint Uniform_offset;
GLint Uniform_rotation;
GLint Uniform_textureMode;
GLint Uniform_colorInfluence;
GLint Uniform_textureMix;

float colorInfluence = 0.5f;
float textureMix = 0.5f;

//Вектора вершин для Тетраэдра и куба
std::vector<Vertex> Tetrahedron;
std::vector<Vertex> Cube;

//Начальные положения и поворот для Тетраэдра
float tetraX = 0.0f;
float tetraY = 0.0f;
float tetraZ = 0.0f;
float tetraRotationX = 0.615f;
float tetraRotationY = 0.785f;

//Аналогично для куба
const float cubeX = 0.0f;
const float cubeY = 0.0f;
const float cubeZ = 0.0f;
const float cubeRotationX = 0.5f;
const float cubeRotationY = 0.6f;

//Инициализация Тетраэдра
void InitTetrahedron()
{
	//Задаём вершины и грани
	Vertex A = { 0.0f,  0.6f,  0.0f, 1.0f, 0.0f, 0.0f };
	Vertex B = { -0.5f, -0.3f,  0.4f, 0.0f, 1.0f, 0.0f };
	Vertex C = { 0.5f, -0.3f,  0.4f, 0.0f, 0.0f, 1.0f };
	Vertex D = { 0.0f, -0.3f, -0.5f, 1.0f, 1.0f, 0.0f };

	// Передняя грань
	Tetrahedron.insert(Tetrahedron.end(), { A, B, C });

	// Левая грань
	Tetrahedron.insert(Tetrahedron.end(), { A, D, B });

	// Правая грань
	Tetrahedron.insert(Tetrahedron.end(), { A, C, D });

	// Нижняя грань
	Tetrahedron.insert(Tetrahedron.end(), { B, D, C });
}

void AddCubeFace(Vertex a, Vertex b, Vertex c, Vertex d)
{
	// Каждая грань использует всю текстуру.
	a.u = 0.0f;
	a.v = 0.0f;
	b.u = 1.0f;
	b.v = 0.0f;
	c.u = 1.0f;
	c.v = 1.0f;
	d.u = 0.0f;
	d.v = 1.0f;
	Cube.insert(Cube.end(), { a, b, c, a, c, d });
}

//Инициализация Куба
void InitCube()
{
	// Восемь вершин куба

	Vertex v[8] = {
		{ -0.4f, -0.4f, -0.4f, 1, 0, 0 },
		{  0.4f, -0.4f, -0.4f, 0, 1, 0 },
		{  0.4f, -0.4f,  0.4f, 0, 0, 1 },
		{ -0.4f, -0.4f,  0.4f, 1, 1, 0 },
		{ -0.4f,  0.4f, -0.4f, 1, 0, 1 },
		{  0.4f,  0.4f, -0.4f, 0, 1, 1 },
		{  0.4f,  0.4f,  0.4f, 1, 1, 1 },
		{ -0.4f,  0.4f,  0.4f, 1, 0.5f, 0 }
	};

	// Передняя грань
	AddCubeFace(v[3], v[2], v[6], v[7]);

	// Задняя грань
	AddCubeFace(v[1], v[0], v[4], v[5]);

	// Левая грань
	AddCubeFace(v[0], v[3], v[7], v[4]);

	// Правая грань
	AddCubeFace(v[2], v[1], v[5], v[6]);

	// Верхняя грань
	AddCubeFace(v[5], v[4], v[7], v[6]);

	// Нижняя грань
	AddCubeFace(v[0], v[1], v[2], v[3]);
}

void InitTextures()
{
	constexpr int size = 128;
	using Rgb = std::array<GLubyte, 3>;
	const Rgb checkerColors[] = { { 110, 82, 56 }, { 250, 229, 188 } };
	const Rgb stripeColors[] = { { 20, 66, 130 }, { 93, 220, 218 } };
	std::array<GLubyte, size * size * 3> pixels;

	glGenTextures(2, cubeTextures);
	for (int textureIndex = 0; textureIndex < 2; ++textureIndex)
	{
		for (int y = 0; y < size; ++y)
		{
			for (int x = 0; x < size; ++x)
			{
				const Rgb& rgb = textureIndex == 0
					? checkerColors[(x / 16 + y / 16) % 2]
					: stripeColors[((x + y) / 16) % 2];
				std::copy(rgb.begin(), rgb.end(), pixels.begin() + (y * size + x) * 3);
			}
		}

		glBindTexture(GL_TEXTURE_2D, cubeTextures[textureIndex]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	glBindTexture(GL_TEXTURE_2D, 0);
}

void ShaderLog(unsigned int shader)
{
	int infologLen = 0;
	glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
	if (infologLen > 1)
	{
		int charsWritten = 0;
		std::vector<char> infoLog(infologLen);
		glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
		std::cout << "InfoLog: " << infoLog.data() << std::endl;
	}
}
//Вывод ошибок
void checkOpenGLerror()
{
	GLenum error;
	while ((error = glGetError()) != GL_NO_ERROR)
	{
		std::cout << "OpenGL error: ";

		switch (error)
		{
		case GL_INVALID_ENUM:
			std::cout << "GL_INVALID_ENUM";
			break;

		case GL_INVALID_VALUE:
			std::cout << "GL_INVALID_VALUE";
			break;

		case GL_INVALID_OPERATION:
			std::cout << "GL_INVALID_OPERATION";
			break;

		case GL_OUT_OF_MEMORY:
			std::cout << "GL_OUT_OF_MEMORY";
			break;

		case GL_INVALID_FRAMEBUFFER_OPERATION:
			std::cout << "GL_INVALID_FRAMEBUFFER_OPERATION";
			break;

		default:
			std::cout << "Unknown error (" << error << ")";
			break;
		}

		std::cout << std::endl;
	}
}

void InitShader()
{
	// Создаём вершинный шейдер
	GLuint vShader = glCreateShader(GL_VERTEX_SHADER);

	glShaderSource(vShader, 1, &VertexShaderSource, NULL);
	glCompileShader(vShader);

	std::cout << "vertex shader\n";
	ShaderLog(vShader);

	// Создаём фрагментный шейдер
	GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);

	glShaderSource(fShader, 1, &FragShaderSource, NULL);
	glCompileShader(fShader);

	std::cout << "fragment shader\n";
	ShaderLog(fShader);

	// Создаём программу
	Program = glCreateProgram();

	glAttachShader(Program, vShader);
	glAttachShader(Program, fShader);

	glLinkProgram(Program);

	int link_ok;
	glGetProgramiv(Program, GL_LINK_STATUS, &link_ok);

	if (!link_ok)
	{
		std::cout << "error attach shaders\n";
		return;
	}

	// Получаем атрибуты
	Attrib_position = glGetAttribLocation(Program, "position");

	Attrib_color = glGetAttribLocation(Program, "vertexColor");
	Attrib_texCoord = glGetAttribLocation(Program, "texCoord");

	// Получаем uniform
	Uniform_offset = glGetUniformLocation(Program, "offset");

	Uniform_rotation = glGetUniformLocation(Program, "rotation");
	Uniform_textureMode = glGetUniformLocation(Program, "textureMode");
	Uniform_colorInfluence = glGetUniformLocation(Program, "colorInfluence");
	Uniform_textureMix = glGetUniformLocation(Program, "textureMix");

	glUseProgram(Program);
	glUniform1i(glGetUniformLocation(Program, "firstTexture"), 0);
	glUniform1i(glGetUniformLocation(Program, "secondTexture"), 1);
	glUseProgram(0);

	checkOpenGLerror();

	// Удаляем уже скомпилированные шейдеры
	glDeleteShader(vShader);
	glDeleteShader(fShader);
}

//Инициализация VBO и VAO
void InitVBO()
{
	// Создаём VAO
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	// Создаём VBO
	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);

	// Выделяем память под максимальное количество вершин
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * 36, nullptr, GL_DYNAMIC_DRAW);

	// Настраиваем передачу координат
	glVertexAttribPointer(Attrib_position, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, x)));
	glEnableVertexAttribArray(Attrib_position);

	// Настраиваем передачу цветов
	glVertexAttribPointer(Attrib_color, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, r)));
	glEnableVertexAttribArray(Attrib_color);

	glVertexAttribPointer(Attrib_texCoord, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u)));
	glEnableVertexAttribArray(Attrib_texCoord);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	checkOpenGLerror();
}

//Отрисовка конкретной фигуры
void DrawFigure(
	const std::vector<Vertex>& figure,
	float offsetX,
	float offsetY,
	float offsetZ,
	float rotationX,
	float rotationY)
{
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);

	// Загружаем данные текущей фигуры в VBO
	glBufferSubData(GL_ARRAY_BUFFER, 0, figure.size() * sizeof(Vertex), figure.data());

	// Передаём смещение в шейдер
	glUniform3f(Uniform_offset, offsetX, offsetY, offsetZ);

	// Передаём углы поворота
	glUniform2f(Uniform_rotation, rotationX, rotationY);

	// Отрисовываем треугольники
	glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(figure.size()));

	glBindVertexArray(0);
}

//Отрисовка сцены
void Draw(Figures currentFig)
{
	glUseProgram(Program);

	switch (currentFig)
	{
	case Figures::Tetrahedron:
		glUniform1i(Uniform_textureMode, 0);
		DrawFigure(
			Tetrahedron,
			tetraX, tetraY, tetraZ,
			tetraRotationX, tetraRotationY
		);
		break;

	case Figures::Cube:
	case Figures::MixedTextureCube:
		glUniform1i(Uniform_textureMode, currentFig == Figures::Cube ? 1 : 2);
		glUniform1f(Uniform_colorInfluence, colorInfluence);
		glUniform1f(Uniform_textureMix, textureMix);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, cubeTextures[1]);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, cubeTextures[0]);

		DrawFigure(
			Cube,
			cubeX, cubeY, cubeZ,
			cubeRotationX, cubeRotationY
		);
		break;
	}

	glUseProgram(0);

	checkOpenGLerror();
}
//Отслеживание нажатия клавиш управления
void UpdateInput(Figures currentFig, float deltaTime)
{
	float speed = 0.8f * deltaTime;

	if (currentFig != Figures::Tetrahedron)
	{
		float& amount = currentFig == Figures::Cube ? colorInfluence : textureMix;
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
			amount -= speed;
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
			amount += speed;
		amount = std::clamp(amount, 0.0f, 1.0f);
		return;
	}

	// Перемещение по оси X
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
		tetraX -= speed;

	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
		tetraX += speed;

	// Перемещение по оси Y
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
		tetraY += speed;

	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
		tetraY -= speed;

	// Перемещение по оси Z
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q))
		tetraZ -= speed;

	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E))
		tetraZ += speed;
}

//Очистка ресурсов
void Release() {
	glDeleteTextures(2, cubeTextures);
	// Удаляем шейдерную программу
	glDeleteProgram(Program);
	//Удаляем буферы
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
}