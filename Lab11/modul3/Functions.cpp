#include "Header.h"

// Исходный код вершинного шейдера
const char* VertexShaderSource = R"(
 #version 330 core
 in vec2 coord;
 void main() {
 gl_Position = vec4(coord, 0.0, 1.0);
 }
)";

// Исходный код фрагментного шейдера
const char* FragShaderSource = R"(
 #version 330 core
 out vec4 color;
 void main() {
 color = vec4(0, 1, 0, 1);
 }
)";

struct Vertex {
	GLfloat x;
	GLfloat y;
};

GLuint Program;
GLuint VBO; //объект буфера (массив данных в видеопамяти)
GLint Attrib_vertex; //атрибут для передачи вершин в шейдер

// Вершины четырёхугольника
Vertex Quadrilateral[4] = {
 { -0.5f, -0.5f },
 { -0.3f, 0.5f },
 { 0.5f, 0.5f },
 { 0.3f, -0.5f }
};
// Вершины Веера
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
//Вершины правильного пятиугольника
Vertex Pentagon[5]; 

//Координаты вычисляються математически
void InitPentagon()
{
	for (int i = 0; i < 5; i++)
	{
		float angle = 2.0f * 3.14159265f * i / 5;

		Pentagon[i].x = 0.5f * cos(angle);
		Pentagon[i].y = 0.5f * sin(angle);
	}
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

void InitShader() {
	//1. Инициализировать шейдеры (вершинный и фрагментный)

	// Создаем вершинный шейдер
	GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vShader, 1, &VertexShaderSource, NULL);
	glCompileShader(vShader);
	std::cout << "vertex shader \n";
	ShaderLog(vShader);

	// Создаем фрагментный шейдер
	GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fShader, 1, &FragShaderSource, NULL);
	glCompileShader(fShader);
	std::cout << "fragment shader \n";
	ShaderLog(fShader);


	//2. Инициализировать шейдерную программу
	Program = glCreateProgram();

	glAttachShader(Program, vShader);
	glAttachShader(Program, fShader);
	glLinkProgram(Program);

	// Проверяем статус сборки
	int link_ok;
	glGetProgramiv(Program, GL_LINK_STATUS, &link_ok);
	if (!link_ok) {
		std::cout << "error attach shaders \n";
		return;
	}

	//3. Получить id аттрибутов из шейдерной программы
	const char* attr_name = "coord"; 

	Attrib_vertex = glGetAttribLocation(Program, attr_name);
	if (Attrib_vertex == -1) {
		std::cout << "could not bind attrib " << attr_name << std::endl;
		return;
	}
	checkOpenGLerror();
}

//4. Инициализировать VBO 
void InitVBO() {

	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);

	//Резервируем в буфере место под 10 вершин (с запасом)
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * 10, nullptr, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, NULL);

	checkOpenGLerror();
}

//Отрисовка конкретной фигуры
void DrawFigure(Figures fig)
{
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glVertexAttribPointer(Attrib_vertex, 2, GL_FLOAT, GL_FALSE, 0, 0);

	// Перезаписываем данные в уже выделенной памяти и рисуем
	switch (fig) 
	{
	case Figures::Quadrilateral:
		
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Quadrilateral), Quadrilateral);
		glDrawArrays(GL_QUADS, 0, 4); 
		break;
	case Figures::Fan:
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Fan), Fan);
		glDrawArrays(GL_TRIANGLE_FAN, 0, 6); 
		break;
	case Figures::Pentagon:
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Pentagon), Pentagon);
		glDrawArrays(GL_POLYGON, 0, 5);
		break;
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

//5. Отрисовать сцену
void Draw(Figures fig) {
	glUseProgram(Program); // Устанавливаем шейдерную программу текущей
	glEnableVertexAttribArray(Attrib_vertex); // Включаем массив атрибутов
	
	DrawFigure(fig);

	glDisableVertexAttribArray(Attrib_vertex); // Отключаем массив атрибутов
	glUseProgram(0); // Отключаем шейдерную программу

	checkOpenGLerror();
}

//6. Очистить ресурсы
void Release() {
	// Удаляем шейдерную программу
	glDeleteProgram(Program);
	//Удаляем буфер
	glDeleteBuffers(1, &VBO);
}

