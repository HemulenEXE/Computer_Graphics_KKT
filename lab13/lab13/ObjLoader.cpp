#include "ObjLoader.h"

#include <array>
#include <charconv>
#include <cmath>
#include <fstream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
    template <std::size_t N>
    std::array<float, N> readCoordinates(std::istream& input)
    {
        std::array<float, N> coordinates{};
        for (float& coordinate : coordinates)
        {
            if (!(input >> coordinate) || !std::isfinite(coordinate))
                throw std::runtime_error("invalid coordinates");
        }
        return coordinates;
    }

    std::size_t resolveIndex(std::string_view token, std::size_t count)
    {
        if (token.empty())
            throw std::runtime_error("missing face index");

        long long index = 0;
        const auto end = token.data() + token.size();
        const auto result = std::from_chars(token.data(), end, index);
        if (result.ec != std::errc{} || result.ptr != end || index == 0)
            throw std::runtime_error("invalid face index");

        // Negative OBJ indices are relative to the records read so far.
        const auto offset = static_cast<unsigned long long>(index < 0 ? -(index + 1) : index - 1);
        if (offset >= count)
            throw std::runtime_error("face index out of range");
        return index < 0 ? count - 1 - static_cast<std::size_t>(offset) : static_cast<std::size_t>(offset);
    }
}

std::vector<MeshVertex> loadObj(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Could not open OBJ " + path.u8string());

    std::vector<std::array<float, 3>> positions;
    std::vector<std::array<float, 2>> texCoords;
    std::size_t normalCount = 0;
    std::vector<MeshVertex> triangles;
    std::vector<MeshVertex> face;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, "\xef\xbb\xbf") == 0)
            line.erase(0, 3);
        const auto comment = line.find('#');
        if (comment != std::string::npos)
            line.erase(comment);

        std::istringstream input(line);
        input.imbue(std::locale::classic());
        std::string kind;
        input >> kind;

        try
        {
            if (kind == "v")
                positions.push_back(readCoordinates<3>(input));
            else if (kind == "vt")
                texCoords.push_back(readCoordinates<2>(input));
            else if (kind == "vn")
            {
                readCoordinates<3>(input);
                ++normalCount;
            }
            else if (kind == "f")
            {
                face.clear();
                for (std::string corner; input >> corner;)
                {
                    const std::string_view indices(corner);
                    const auto slash = indices.find('/');
                    if (slash == std::string_view::npos)
                        throw std::runtime_error("face requires texture coordinates");

                    const auto normalSlash = indices.find('/', slash + 1);
                    const auto& p = positions[resolveIndex(indices.substr(0, slash), positions.size())];
                    const auto uv = indices.substr(slash + 1, normalSlash == std::string_view::npos
                        ? std::string_view::npos : normalSlash - slash - 1);
                    const auto& t = texCoords[resolveIndex(uv, texCoords.size())];
                    if (normalSlash != std::string_view::npos)
                        resolveIndex(indices.substr(normalSlash + 1), normalCount);

                    face.push_back({ p[0], p[1], p[2], t[0], t[1] });
                }

                if (face.size() < 3)
                    throw std::runtime_error("face requires at least three vertices");
                // Fan triangulation for convex faces.
                for (std::size_t i = 1; i + 1 < face.size(); ++i)
                    triangles.insert(triangles.end(), { face[0], face[i], face[i + 1] });
            }
        }
        catch (const std::runtime_error& error)
        {
            throw std::runtime_error(path.u8string() + ":" + std::to_string(lineNumber) + ": " + error.what());
        }
    }

    if (file.bad())
        throw std::runtime_error("Could not read OBJ " + path.u8string());
    if (triangles.empty())
        throw std::runtime_error("OBJ contains no faces " + path.u8string());
    return triangles;
}
