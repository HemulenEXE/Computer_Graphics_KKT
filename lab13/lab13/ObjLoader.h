#pragma once

#include <filesystem>
#include <vector>

struct MeshVertex
{
    float x, y, z;
    float u, v;
};

// Returns a triangle list with texture coordinates in OBJ convention.
std::vector<MeshVertex> loadObj(const std::filesystem::path& path);
