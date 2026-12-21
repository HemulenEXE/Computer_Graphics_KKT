#include "DemoMeshes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SFML/Graphics/Image.hpp>

namespace
{
    const float PI = 3.14159265358979323846f;

    // Однократная загрузка геометрии в память GPU
    Mesh uploadMesh(const std::vector<Vertex>& vertices, GLuint texture)
    {
        Mesh mesh;
        mesh.vertexCount = static_cast<GLsizei>(vertices.size());
        mesh.texture = texture;

        if (!vertices.empty())
        {
            mesh.boundsMin = glm::vec3(
                vertices[0].x,
                vertices[0].y,
                vertices[0].z
            );

            mesh.boundsMax = mesh.boundsMin;

            for (const Vertex& v : vertices)
            {
                glm::vec3 p(v.x, v.y, v.z);

                mesh.boundsMin = glm::min(mesh.boundsMin, p);
                mesh.boundsMax = glm::max(mesh.boundsMax, p);
            }
        }
        
        mesh.vertexCount = static_cast<GLsizei>(vertices.size());
        mesh.texture = texture;

        glGenVertexArrays(1, &mesh.vao);
        glBindVertexArray(mesh.vao);

        glGenBuffers(1, &mesh.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        // location 0: aPos, 1: aNormal, 2: aTexCoord (см. Shading.cpp)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, x)));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, nx)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u)));
        glEnableVertexAttribArray(2);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        return mesh;
    }

    GLuint uploadTexture(const sf::Image& image)
    {
        GLuint texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        const sf::Vector2u size = image.getSize();
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size.x, size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        return texture;
    }
}


// Преобразование OBJ-индекса в индекс C++-массива.
// OBJ использует индексацию с 1.
// Отрицательные индексы отсчитываются с конца массива.
int resolveIndex(int index, size_t count)
{
    if (index == 0)
        throw std::runtime_error("OBJ index cannot be zero");

    int result;

    if (index > 0)
        result = index - 1;
    else
        result = static_cast<int>(count) + index;

    if (result < 0 || result >= static_cast<int>(count))
        throw std::runtime_error("OBJ index out of range");

    return result;
}

// Разбор одного элемента грани: v/vt/vn
ObjIndex parseFaceIndex(const std::string& token)
{
    std::istringstream stream(token);

    ObjIndex result{};

    std::string position;
    std::string texCoord;
    std::string normal;
    std::string extra;

    if (!std::getline(stream, position, '/') ||
        !std::getline(stream, texCoord, '/') ||
        !std::getline(stream, normal, '/') ||
        std::getline(stream, extra, '/'))
    {
        throw std::runtime_error(
            "Invalid face format: " + token
        );
    }

    if (position.empty() || texCoord.empty() || normal.empty())
        throw std::runtime_error(
            "Missing position, UV or normal in face: " + token
        );

    try
    {
        size_t used = 0;

        result.position = std::stoi(position, &used);
        if (used != position.size())
            throw std::runtime_error("Invalid position index");

        result.texCoord = std::stoi(texCoord, &used);
        if (used != texCoord.size())
            throw std::runtime_error("Invalid UV index");

        result.normal = std::stoi(normal, &used);
        if (used != normal.size())
            throw std::runtime_error("Invalid normal index");
    }
    catch (const std::exception&)
    {
        throw std::runtime_error(
            "Invalid face index: " + token
        );
    }

    return result;
}

// Получение Vertex по трём индексам OBJ
Vertex makeVertex(
    const ObjIndex& index,
    const std::vector<glm::vec3>& positions,
    const std::vector<glm::vec2>& texCoords,
    const std::vector<glm::vec3>& normals)
{
    const int p = resolveIndex(index.position, positions.size());
    const int t = resolveIndex(index.texCoord, texCoords.size());
    const int n = resolveIndex(index.normal, normals.size());

    const glm::vec3& position = positions[p];
    const glm::vec2& uv = texCoords[t];
    const glm::vec3& normal = normals[n];

    return Vertex{
        position.x, position.y, position.z,
        normal.x, normal.y, normal.z,
        uv.x, 1.0f - uv.y
    };
}

Mesh loadObjMesh(
    const std::string& objPath,
    const std::string& texturePath)
{
    std::ifstream file(objPath);

    if (!file.is_open())
        throw std::runtime_error(
            "Cannot open OBJ file: " + objPath
        );

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> texCoords;
    std::vector<glm::vec3> normals;

    std::vector<Vertex> vertices;

    std::string line;
    size_t lineNumber = 0;

    try
    {
        while (std::getline(file, line))
        {
            ++lineNumber;

            // Игнорируем комментарии и пустые строки
            std::istringstream stream(line);

            std::string type;
            stream >> type;

            if (type.empty() || type[0] == '#')
                continue;

            if (type == "v")
            {
                glm::vec3 position;
                if (!(stream >> position.x >> position.y >> position.z))
                    throw std::runtime_error("Invalid vertex");

                positions.push_back(position);
            }
            else if (type == "vt")
            {
                glm::vec2 uv;
                if (!(stream >> uv.x >> uv.y))
                    throw std::runtime_error("Invalid texture coordinate");

                texCoords.push_back(uv);
            }
            else if (type == "vn")
            {
                glm::vec3 normal;
                if (!(stream >> normal.x >> normal.y >> normal.z))
                    throw std::runtime_error("Invalid normal");

                if (glm::length(normal) < 1e-8f)
                    throw std::runtime_error("Zero-length normal");

                // Нормали из файла сохраняем по направлению,
                // нормализуя их для корректного освещения.
                normals.push_back(glm::normalize(normal));
            }
            else if (type == "f")
            {
                std::vector<ObjIndex> face;

                std::string token;

                while (stream >> token)
                {
                    if (!token.empty() && token[0] == '#')
                        break;

                    face.push_back(parseFaceIndex(token));
                }

                if (face.size() < 3)
                    throw std::runtime_error(
                        "Face must have at least 3 vertices"
                    );

                // Триангуляция методом веера:
                // (0,1,2), (0,2,3)

                for (size_t i = 1; i + 1 < face.size(); ++i)
                {
                    vertices.push_back(
                        makeVertex(face[0], positions, texCoords, normals)
                    );

                    vertices.push_back(
                        makeVertex(face[i], positions, texCoords, normals)
                    );

                    vertices.push_back(
                        makeVertex(face[i + 1], positions, texCoords, normals)
                    );
                }
            }
        }
    }
    catch (const std::exception& e)
    {
        //throw std::runtime_error(
        //    objPath + ":" + std::to_string(lineNumber) +
        //    ": " + e.what()
        //);
        std::cerr
            << "OBJ parsing error!\n"
            << "File: " << objPath << "\n"
            << "Line: " << lineNumber << "\n"
            << "Reason: " << e.what() << "\n"
            << "Content: " << line << "\n";

        throw;
    }

    if (vertices.empty())
        throw std::runtime_error(
            "OBJ contains no geometry: " + objPath
        );

    // Загружаем текстуру
    sf::Image image;

    if (!image.loadFromFile(texturePath))
        throw std::runtime_error(
            "Cannot load texture: " + texturePath
        );

    GLuint texture = uploadTexture(image);

    // Загружаем геометрию в GPU
    try
    {
        return uploadMesh(vertices, texture);
    }
    catch (...)
    {
        glDeleteTextures(1, &texture);
        throw;
    }
}
void destroyMesh(Mesh& mesh)
{
    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);
    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);
    if (mesh.texture)
        glDeleteTextures(1, &mesh.texture);
    mesh = Mesh{};
}
