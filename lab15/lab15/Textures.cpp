#include "Textures.h"

#include <cmath>
#include <cstdint>
#include <functional>

namespace
{
    const unsigned SIZE = 256;
    const float PI = 3.14159265358979323846f;

    // Детерминированный псевдослучайный шум по целочисленной решетке
    float hashNoise(int x, int y, int seed)
    {
        std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u
                        + static_cast<std::uint32_t>(y) * 668265263u
                        + static_cast<std::uint32_t>(seed) * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        h ^= h >> 16;
        return static_cast<float>(h & 0xFFFFFF) / 16777216.0f;
    }

    // Гладкий шум: билинейная интерполяция hashNoise со smoothstep
    float smoothNoise(float x, float y, int seed)
    {
        const int xi = static_cast<int>(std::floor(x));
        const int yi = static_cast<int>(std::floor(y));
        float fx = x - xi, fy = y - yi;
        fx = fx * fx * (3.0f - 2.0f * fx);
        fy = fy * fy * (3.0f - 2.0f * fy);
        const float a = hashNoise(xi, yi, seed);
        const float b = hashNoise(xi + 1, yi, seed);
        const float c = hashNoise(xi, yi + 1, seed);
        const float d = hashNoise(xi + 1, yi + 1, seed);
        return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
    }

    float fbm(float x, float y, int seed)
    {
        return 0.6f * smoothNoise(x, y, seed)
             + 0.3f * smoothNoise(x * 2.0f, y * 2.0f, seed + 1)
             + 0.1f * smoothNoise(x * 4.0f, y * 4.0f, seed + 2);
    }

    unsigned char clampByte(float v)
    {
        return static_cast<unsigned char>(std::fmax(0.0f, std::fmin(255.0f, v)));
    }

    sf::Image createImage(const std::function<sf::Color(float, float)>& pixel)
    {
        sf::Image image(sf::Vector2u(SIZE, SIZE));
        for (unsigned y = 0; y < SIZE; ++y)
            for (unsigned x = 0; x < SIZE; ++x)
                image.setPixel({ x, y }, pixel(static_cast<float>(x), static_cast<float>(y)));
        return image;
    }

    // Высота рельефа ткани дирижабля: канавки швов панелей + заклепки.
    // Используется и для цвета (легкое затемнение швов), и для normalmap.
    float fabricHeight(float x, float y)
    {
        float h = 0.0f;
        // Швы панелей: сетка 64 px, канавка шириной ~3 px
        const float dx = std::fmod(x, 64.0f);
        const float dy = std::fmod(y, 64.0f);
        const float seam = std::fmin(std::fmin(dx, 64.0f - dx), std::fmin(dy, 64.0f - dy));
        if (seam < 3.0f)
            h -= (3.0f - seam) * 0.18f;
        // Заклепки вдоль горизонтальных швов каждые 16 px
        const float rx = std::fmod(x + 8.0f, 16.0f) - 8.0f;
        const float ry = std::fmod(y + 8.0f, 64.0f) - 8.0f;
        const float rd = std::sqrt(rx * rx + ry * ry);
        if (rd < 2.5f)
            h += (1.0f - rd / 2.5f) * 0.55f;
        // Легкая «мятость» ткани
        h += 0.06f * fbm(x * 0.05f, y * 0.05f, 40);
        return h;
    }
}
namespace Textures
{
    sf::Image grass()
    {
        return createImage([](float x, float y) {
            const float n = fbm(x * 0.06f, y * 0.06f, 1);
            const float jitter = hashNoise(static_cast<int>(x), static_cast<int>(y), 2) * 8.0f;
            // Зеленая трава, местами прикрытая снегом
            float r = 74.0f + n * 30.0f + jitter;
            float g = 122.0f + n * 34.0f + jitter;
            float b = 62.0f + n * 22.0f + jitter;
            const float snowPatch = fbm(x * 0.025f, y * 0.025f, 5);
            if (snowPatch > 0.66f) {
                const float t = std::fmin((snowPatch - 0.66f) * 5.0f, 1.0f);
                r += (242.0f - r) * t;
                g += (245.0f - g) * t;
                b += (250.0f - b) * t;
            }
            return sf::Color(clampByte(r), clampByte(g), clampByte(b));
        });
    }

    sf::Image bark()
    {
        return createImage([](float x, float y) {
            const float stripe = smoothNoise(x * 0.15f, y * 0.02f, 10);
            const float n = hashNoise(static_cast<int>(x), static_cast<int>(y), 11) * 16.0f;
            const float shade = 0.65f + 0.35f * stripe;
            return sf::Color(
                clampByte((112.0f + n) * shade),
                clampByte((78.0f + n) * shade),
                clampByte((50.0f + n) * shade));
        });
    }

    sf::Image foliage()
    {
        return createImage([](float x, float y) {
            const float n = fbm(x * 0.12f, y * 0.12f, 20);
            float r = 22.0f + n * 26.0f;
            float g = 84.0f + n * 40.0f;
            float b = 40.0f + n * 22.0f;
            // Огоньки гирлянды: редкие яркие точки 4x4
            const float light = hashNoise(static_cast<int>(x) / 4, static_cast<int>(y) / 4, 23);
            if (light > 0.982f) {
                const int kind = static_cast<int>(light * 1000.0f) % 3;
                if (kind == 0) { r = 255.0f; g = 90.0f; b = 70.0f; }
                else if (kind == 1) { r = 255.0f; g = 215.0f; b = 90.0f; }
                else { r = 110.0f; g = 200.0f; b = 255.0f; }
            }
            return sf::Color(clampByte(r), clampByte(g), clampByte(b));
        });
    }

    sf::Image fabric()
    {
        return createImage([](float x, float y) {
            // Чередующиеся красные и кремовые полосы ткани вдоль корпуса (u)
            const int band = static_cast<int>(x) / 32 % 2;
            float r = band ? 226.0f : 168.0f;
            float g = band ? 216.0f : 42.0f;
            float b = band ? 198.0f : 48.0f;
            const float n = (hashNoise(static_cast<int>(x), static_cast<int>(y), 30) - 0.5f) * 12.0f;
            // Швы панелей слегка затемнены (рельеф — в fabricNormal)
            const float h = fabricHeight(x, y);
            const float shade = 1.0f + std::fmin(h, 0.0f) * 0.9f;
            return sf::Color(clampByte((r + n) * shade), clampByte((g + n) * shade), clampByte((b + n) * shade));
        });
    }

    sf::Image fabricNormal()
    {
        // Карта нормалей из карты высот fabricHeight: центральные разности
        return createImage([](float x, float y) {
            const float strength = 2.2f;
            const float hx = (fabricHeight(x - 1.0f, y) - fabricHeight(x + 1.0f, y)) * strength;
            const float hy = (fabricHeight(x, y - 1.0f) - fabricHeight(x, y + 1.0f)) * strength;
            const float inv = 1.0f / std::sqrt(hx * hx + hy * hy + 1.0f);
            return sf::Color(
                clampByte((hx * inv * 0.5f + 0.5f) * 255.0f),
                clampByte((hy * inv * 0.5f + 0.5f) * 255.0f),
                clampByte((inv * 0.5f + 0.5f) * 255.0f));
        });
    }
    sf::Image wall()
    {
        return createImage([](float x, float y) {
            // Горизонтальные бревна сруба, ряд 32 px
            const float rowFrac = std::fmod(y, 32.0f) / 32.0f;
            const float round = 0.72f + 0.28f * std::sin(rowFrac * PI);
            const float n = hashNoise(static_cast<int>(x), static_cast<int>(y), 50) * 14.0f;
            float r = (156.0f + n) * round;
            float g = (110.0f + n) * round;
            float b = (68.0f + n) * round;
            // Окно с рамой и переплетом по центру текстуры
            if (x > 92.0f && x < 164.0f && y > 92.0f && y < 164.0f) {
                const bool frame = x < 100.0f || x > 156.0f || y < 100.0f || y > 156.0f;
                const bool cross = std::fabs(x - 128.0f) < 3.0f || std::fabs(y - 128.0f) < 3.0f;
                if (frame || cross) { r = 92.0f; g = 62.0f; b = 40.0f; }
                else { r = 150.0f; g = 202.0f; b = 235.0f; }
            }
            return sf::Color(clampByte(r), clampByte(g), clampByte(b));
        });
    }

    sf::Image roof()
    {
        return createImage([](float x, float y) {
            // Черепица: ряды 32 px со смещением через ряд
            const int row = static_cast<int>(y) / 32;
            const float offset = (row % 2) * 16.0f;
            const int brick = static_cast<int>(x + offset) / 32;
            const float tint = 0.85f + 0.3f * hashNoise(brick, row, 60);
            const float fx = std::fmod(x + offset, 32.0f);
            const float fy = std::fmod(y, 32.0f);
            const bool mortar = fx < 2.0f || fy < 3.0f;
            const float n = hashNoise(static_cast<int>(x), static_cast<int>(y), 61) * 12.0f;
            if (mortar)
                return sf::Color(clampByte(96.0f + n), clampByte(44.0f + n), clampByte(40.0f + n));
            return sf::Color(
                clampByte((178.0f + n) * tint),
                clampByte((62.0f + n) * tint),
                clampByte((54.0f + n) * tint));
        });
    }

    sf::Image cloud()
    {
        return createImage([](float x, float y) {
            const float n = fbm(x * 0.05f, y * 0.05f, 70);
            // Грозовая тучка: серо-сизая, светлее к верху
            const float base = 205.0f - n * 55.0f + (128.0f - y) * 0.10f;
            return sf::Color(clampByte(base), clampByte(base + 3.0f), clampByte(base + 12.0f));
        });
    }

    sf::Image balloon()
    {
        return createImage([](float x, float y) {
            static const float colors[4][3] = {
                { 205.0f, 62.0f, 55.0f },
                { 240.0f, 228.0f, 205.0f },
                { 232.0f, 182.0f, 62.0f },
                { 72.0f, 142.0f, 162.0f }
            };
            const int stripe = static_cast<int>(x) / 32 % 4;
            const float n = (hashNoise(static_cast<int>(x), static_cast<int>(y), 80) - 0.5f) * 10.0f;
            return sf::Color(
                clampByte(colors[stripe][0] + n),
                clampByte(colors[stripe][1] + n),
                clampByte(colors[stripe][2] + n));
        });
    }

    sf::Image snow()
    {
        return createImage([](float x, float y) {
            const float n = fbm(x * 0.1f, y * 0.1f, 90) * 10.0f;
            return sf::Color(clampByte(238.0f + n), clampByte(241.0f + n), clampByte(248.0f + n));
        });
    }
    sf::Image parcel()
    {
        return createImage([](float x, float y) {
            const float n = (hashNoise(static_cast<int>(x), static_cast<int>(y), 100) - 0.5f) * 16.0f;
            float r = 188.0f + n, g = 144.0f + n, b = 94.0f + n;
            // Упаковочная лента крест-накрест
            if (std::fabs(x - 128.0f) < 14.0f || std::fabs(y - 128.0f) < 14.0f) {
                r = 214.0f + n; g = 184.0f + n; b = 134.0f + n;
            }
            // Белый ярлык с линиями «адреса»
            if (x > 152.0f && x < 224.0f && y > 152.0f && y < 216.0f) {
                r = 244.0f; g = 242.0f; b = 236.0f;
                const float ly = std::fmod(y - 160.0f, 14.0f);
                if (y > 162.0f && y < 208.0f && ly < 3.0f && x > 160.0f && x < 216.0f) {
                    r = 130.0f; g = 130.0f; b = 140.0f;
                }
            }
            // Темная окантовка короба
            if (x < 5.0f || x > 250.0f || y < 5.0f || y > 250.0f) {
                r *= 0.72f; g *= 0.72f; b *= 0.72f;
            }
            return sf::Color(clampByte(r), clampByte(g), clampByte(b));
        });
    }

    sf::Image flag()
    {
        return createImage([](float x, float y) {
            const float n = (hashNoise(static_cast<int>(x), static_cast<int>(y), 110) - 0.5f) * 10.0f;
            float r = 192.0f + n, g = 46.0f + n, b = 46.0f + n;
            // Белая снежинка: 6 лучей из центра
            const float dx = x - 128.0f, dy = y - 128.0f;
            const float radius = std::sqrt(dx * dx + dy * dy);
            if (radius < 88.0f) {
                const float angle = std::atan2(dy, dx);
                float sector = std::fmod(angle + 2.0f * PI, PI / 3.0f);
                sector = std::fmin(sector, PI / 3.0f - sector);
                const float spokeDist = radius * std::sin(sector);
                if (spokeDist < 5.5f || radius < 14.0f) {
                    r = 246.0f; g = 246.0f; b = 250.0f;
                }
            }
            return sf::Color(clampByte(r), clampByte(g), clampByte(b));
        });
    }

    sf::Image star()
    {
        return createImage([](float, float) {
            return sf::Color(255, 216, 92);
        });
    }
}