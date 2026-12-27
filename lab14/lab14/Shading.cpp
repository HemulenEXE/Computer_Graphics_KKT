#include "Shading.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

namespace
{
    // ------------------------------------------------------------------
    // Вершинный шейдер передаёт позицию и нормаль в мировом пространстве и UV.
    // ------------------------------------------------------------------
    const char* vertexShaderSource = R"(
        #version 330 core

        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec2 aTexCoord;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;

        out vec3 FragPos;
        out vec3 Normal;
        out vec2 TexCoord;

        void main() {
            vec4 worldPos = model * vec4(aPos, 1.0);
            FragPos = worldPos.xyz;
            // Матрица нормалей: корректно при неравномерном масштабе
            Normal = mat3(transpose(inverse(model))) * aNormal;
            TexCoord = aTexCoord;
            gl_Position = projection * view * worldPos;
        }
    )";

    // ------------------------------------------------------------------
    // Фрагментный шейдер — ЧАСТЬ 3: модели освещения.
    // Три изолированные функции с единой сигнатурой:
    //   vec3 shadeX(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 texColor)
    //   N — нормаль, V — направление на камеру, L — направление на свет,
    //   lightColor — цвет/интенсивность света, texColor — цвет поверхности.
    // Диспетчеризация — по uniform int uShadingModel.
    // ------------------------------------------------------------------
    const char* fragShaderSource = R"(
        #version 330 core

        in vec3 FragPos;
        in vec3 Normal;
        in vec2 TexCoord;

        out vec4 color;

        uniform sampler2D objectTexture;
        uniform vec3 uTint;
        uniform vec3 uViewPos;

        // Диспетчер моделей: -1 emissive, 0 Phong, 1 Toon, 2 Minnaert, 3 Oren-Nayar
        uniform int uShadingModel;

        // Настраиваемые параметры моделей (клавиши в демо -> uniform)
        uniform float uAmbientStrength;
        uniform float uShininess;      // Phong / Toon
        uniform int   uToonLevels;     // Toon: число ступеней яркости
        uniform float uMinnaertK;      // Minnaert: степень «бархатности»
        uniform float uOrenSigma;      // Oren-Nayar: шероховатость в радианах

        struct DirLight {
            vec3 direction;
            vec3 color;
            float intensity;
            bool enabled;
        };

        struct PointLight {
            vec3 position;
            vec3 color;
            float intensity;
            vec3 attenuation;
            bool enabled;
        };

        struct SpotLight {
            vec3 position;
            vec3 direction;
            vec3 color;
            float intensity;
            vec3 attenuation;
            float cutOff;
            float outerCutOff;
            bool enabled;
        };

        uniform DirLight uDirLight;
        uniform PointLight uPointLight;
        uniform SpotLight uSpotLight;

        // ============================================================
        // МОДЕЛЬ 1: Phong — Ambient + Diffuse + Specular.
        // Блик через вектор отражения reflect(-L, N).
        // ============================================================
        vec3 shadePhong(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 texColor)
        {
            vec3 ambient = uAmbientStrength * lightColor * texColor;

            float diff = max(dot(N, L), 0.0);
            vec3 diffuse = diff * lightColor * texColor;

            vec3 R = reflect(-L, N);
            float spec = pow(max(dot(R, V), 0.0), uShininess);
            vec3 specular = spec * lightColor;

            return ambient + diffuse + specular;
        }

        // ============================================================
        // МОДЕЛЬ 2: Toon (cel-shading) — дискретизация яркости на
        // uToonLevels ступеней, ступенчатый блик. Обводка силуэта —
        // в main() после суммирования всех источников.
        // ============================================================
        vec3 shadeToon(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 texColor)
        {
            vec3 ambient = uAmbientStrength * lightColor * texColor;

            float diff = max(dot(N, L), 0.0);
            float levels = float(max(uToonLevels, 2));
            float stepped = floor(diff * levels) / levels;
            // Нижняя ступень не полностью черная — тень остается читаемой
            stepped = max(stepped, 0.25);
            vec3 diffuse = stepped * lightColor * texColor;

            vec3 R = reflect(-L, N);
            float spec = pow(max(dot(R, V), 0.0), uShininess);
            float specStep = step(0.5, spec); // резкая граница блика
            vec3 specular = specStep * 0.6 * lightColor;

            return ambient + diffuse + specular;
        }
        // ============================================================
        // МОДЕЛЬ 3: Minnaert («бархат/луна») — третья модель из задания
        // (не Блинн и не Ламберт). Диффуз зависит и от направления взгляда:
        //   D = (N·L) * ((N·L)·(N·V))^k
        // k = 0 вырождается в Ламберта, k > 0 затемняет края силуэта —
        // поверхность выглядит бархатной. Блика нет (матовая ткань).
        // ============================================================
        vec3 shadeMinnaert(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 texColor)
        {
            vec3 ambient = uAmbientStrength * lightColor * texColor;

            float ndl = max(dot(N, L), 0.0);
            float ndv = max(dot(N, V), 0.0);
            float diffuse = ndl * pow(max(ndl * ndv, 1e-4), uMinnaertK);

            return ambient + diffuse * lightColor * texColor;
        }

        // ============================================================
        // БОНУС: Oren-Nayar — шероховатые матовые поверхности (запасной
        // вариант третьей модели, если в лекции 20 разбирался он).
        // Качественная модель: D = N·L * (A + B·cos(phi)·sin(alpha)·tan(beta)),
        // sigma — СКО углов микровыступов (шероховатость).
        // ============================================================
        vec3 shadeOrenNayar(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 texColor)
        {
            vec3 ambient = uAmbientStrength * lightColor * texColor;

            float sigma2 = uOrenSigma * uOrenSigma;
            float A = 1.0 - 0.5 * sigma2 / (sigma2 + 0.33);
            float B = 0.45 * sigma2 / (sigma2 + 0.09);

            float ndl = max(dot(N, L), 0.0);
            float ndv = max(dot(N, V), 0.0);
            float thetaI = acos(clamp(ndl, 0.0, 1.0));
            float thetaR = acos(clamp(ndv, 0.0, 1.0));
            float alpha = max(thetaI, thetaR);
            float beta = min(thetaI, thetaR);

            // Разность азимутов: проекции L и V на плоскость поверхности
            vec3 lightTangent = L - N * ndl;
            vec3 viewTangent = V - N * ndv;
            float ltLen = length(lightTangent);
            float vtLen = length(viewTangent);
            float cosPhi = 0.0;
            if (ltLen > 1e-4 && vtLen > 1e-4)
                cosPhi = max(dot(lightTangent / ltLen, viewTangent / vtLen), 0.0);

            float diffuse = ndl * (A + B * cosPhi * sin(alpha) * tan(beta));
            return ambient + max(diffuse, 0.0) * lightColor * texColor;
        }

        // ============================================================
        // ДИСПЕТЧЕРИЗАЦИЯ: выбор модели по uniform int uShadingModel.
        // Единая точка входа для любого источника света.
        // ============================================================
        vec3 shadeSurface(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 texColor)
        {
            if (uShadingModel == 1) return shadeToon(N, V, L, lightColor, texColor);
            if (uShadingModel == 2) return shadeMinnaert(N, V, L, lightColor, texColor);
            if (uShadingModel == 3) return shadeOrenNayar(N, V, L, lightColor, texColor);
            return shadePhong(N, V, L, lightColor, texColor);
        }

        float distanceAttenuation(vec3 coefficients, float d)
        {
            return 1.0 / max(dot(coefficients, vec3(1.0, d, d * d)), 1e-4);
        }

        vec3 shadeDirLight(vec3 N, vec3 V, vec3 texColor)
        {
            vec3 L = -uDirLight.direction;
            vec3 lightColor = uDirLight.color * uDirLight.intensity;
            return shadeSurface(N, V, L, lightColor, texColor);
        }

        vec3 shadePointLight(vec3 N, vec3 V, vec3 texColor)
        {
            vec3 toLight = uPointLight.position - FragPos;
            float d = length(toLight);
            vec3 L = toLight / max(d, 1e-4);
            float attenuation = distanceAttenuation(uPointLight.attenuation, d);
            vec3 lightColor = uPointLight.color * (uPointLight.intensity * attenuation);
            return shadeSurface(N, V, L, lightColor, texColor);
        }

        vec3 shadeSpotLight(vec3 N, vec3 V, vec3 texColor)
        {
            vec3 toLight = uSpotLight.position - FragPos;
            float d = length(toLight);
            vec3 L = toLight / max(d, 1e-4);
            // -L направлен от прожектора к фрагменту.
            float cosAngle = dot(-L, uSpotLight.direction);
            float coneWeight = smoothstep(uSpotLight.outerCutOff, uSpotLight.cutOff, cosAngle);
            if (coneWeight <= 0.0)
                return vec3(0.0);

            float attenuation = distanceAttenuation(uSpotLight.attenuation, d);
            vec3 lightColor = uSpotLight.color * (uSpotLight.intensity * attenuation * coneWeight);
            return shadeSurface(N, V, L, lightColor, texColor);
        }

        void main()
        {
            vec3 texColor = texture(objectTexture, TexCoord).rgb * uTint;

            // Emissive: маркер лампочки светится сам, освещение не считаем
            if (uShadingModel < 0) {
                color = vec4(texColor, 1.0);
                return;
            }

            vec3 N = normalize(Normal);
            vec3 V = normalize(uViewPos - FragPos);
            vec3 result = vec3(0.0);

            if (uDirLight.enabled)
                result += shadeDirLight(N, V, texColor);
            if (uPointLight.enabled)
                result += shadePointLight(N, V, texColor);
            if (uSpotLight.enabled)
                result += shadeSpotLight(N, V, texColor);

            // Toon: обводка силуэта — затемнение на скользящих углах взгляда
            if (uShadingModel == 1) {
                float rim = dot(N, V);
                result *= smoothstep(0.05, 0.35, rim);
            }

            color = vec4(result, 1.0);
        }
    )";

    glm::vec3 unitLightDirection(const glm::vec3& direction)
    {
        const float lengthSquared = glm::dot(direction, direction);
        if (lengthSquared <= 1e-8f)
            return glm::vec3(0.0f, -1.0f, 0.0f);
        return direction / std::sqrt(lengthSquared);
    }

    void uploadLights(GLuint program, const LightSettings& lights)
    {
        const DirLight& dir = lights.directional;
        const PointLight& point = lights.point;
        const SpotLight& spot = lights.spot;
        const glm::vec3 dirDirection = unitLightDirection(dir.direction);
        const glm::vec3 spotDirection = unitLightDirection(spot.direction);

        // smoothstep требует outerCutOff < cutOff, а cos убывает с ростом угла.
        const float innerAngle = std::clamp(spot.innerAngle, 0.0f, 89.0f);
        const float outerAngle = std::clamp(spot.outerAngle, innerAngle + 0.1f, 89.9f);

        glUniform3fv(glGetUniformLocation(program, "uDirLight.direction"), 1, glm::value_ptr(dirDirection));
        glUniform3fv(glGetUniformLocation(program, "uDirLight.color"), 1, glm::value_ptr(dir.color));
        glUniform1f(glGetUniformLocation(program, "uDirLight.intensity"), dir.intensity);
        glUniform1i(glGetUniformLocation(program, "uDirLight.enabled"), dir.enabled);

        glUniform3fv(glGetUniformLocation(program, "uPointLight.position"), 1, glm::value_ptr(point.position));
        glUniform3fv(glGetUniformLocation(program, "uPointLight.color"), 1, glm::value_ptr(point.color));
        glUniform1f(glGetUniformLocation(program, "uPointLight.intensity"), point.intensity);
        glUniform3fv(glGetUniformLocation(program, "uPointLight.attenuation"), 1, glm::value_ptr(point.attenuation));
        glUniform1i(glGetUniformLocation(program, "uPointLight.enabled"), point.enabled);

        glUniform3fv(glGetUniformLocation(program, "uSpotLight.position"), 1, glm::value_ptr(spot.position));
        glUniform3fv(glGetUniformLocation(program, "uSpotLight.direction"), 1, glm::value_ptr(spotDirection));
        glUniform3fv(glGetUniformLocation(program, "uSpotLight.color"), 1, glm::value_ptr(spot.color));
        glUniform1f(glGetUniformLocation(program, "uSpotLight.intensity"), spot.intensity);
        glUniform3fv(glGetUniformLocation(program, "uSpotLight.attenuation"), 1, glm::value_ptr(spot.attenuation));
        glUniform1f(glGetUniformLocation(program, "uSpotLight.cutOff"), std::cos(glm::radians(innerAngle)));
        glUniform1f(glGetUniformLocation(program, "uSpotLight.outerCutOff"), std::cos(glm::radians(outerAngle)));
        glUniform1i(glGetUniformLocation(program, "uSpotLight.enabled"), spot.enabled);
    }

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
GLuint initShadingProgram()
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
    glDeleteShader(vShader);
    glDeleteShader(fShader);

    int linkOk = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linkOk);
    if (!linkOk)
    {
        int infologLen = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
        std::vector<char> infoLog(infologLen > 1 ? infologLen : 1);
        glGetProgramInfoLog(program, infologLen, nullptr, infoLog.data());
        std::cout << "error link shaders: " << infoLog.data() << "\n";
        glDeleteProgram(program);
        return 0;
    }

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "objectTexture"), 0);
    glUseProgram(0);

    return program;
}

void destroyShadingProgram(GLuint program)
{
    glDeleteProgram(program);
}

void drawScene(
    GLuint program,
    const std::vector<SceneObject>& objects,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& viewPos,
    const LightSettings& lights,
    const ShadingSettings& settings)
{
    if (objects.empty())
        return;

    glUseProgram(program);

    // Глобальные uniform'ы: камера, параметры моделей, источники света
    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(glGetUniformLocation(program, "uViewPos"), 1, glm::value_ptr(viewPos));

    glUniform1f(glGetUniformLocation(program, "uAmbientStrength"), settings.ambientStrength);
    glUniform1f(glGetUniformLocation(program, "uShininess"), settings.shininess);
    glUniform1i(glGetUniformLocation(program, "uToonLevels"), settings.toonLevels);
    glUniform1f(glGetUniformLocation(program, "uMinnaertK"), settings.minnaertK);
    glUniform1f(glGetUniformLocation(program, "uOrenSigma"), settings.orenSigma);

    uploadLights(program, lights);

    const GLint modelLocation = glGetUniformLocation(program, "model");
    const GLint tintLocation = glGetUniformLocation(program, "uTint");
    const GLint shadingModelLocation = glGetUniformLocation(program, "uShadingModel");

    glActiveTexture(GL_TEXTURE0);

    // На каждый экземпляр меняются только model / tint / uShadingModel
    const Mesh* boundMesh = nullptr;
    for (const SceneObject& object : objects)
    {
        if (object.mesh != boundMesh)
        {
            boundMesh = object.mesh;
            glBindVertexArray(boundMesh->vao);
            glBindTexture(GL_TEXTURE_2D, boundMesh->texture);
        }
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(object.model));
        glUniform3fv(tintLocation, 1, glm::value_ptr(object.tint));
        glUniform1i(shadingModelLocation, object.shadingModel);
        glDrawArrays(GL_TRIANGLES, 0, boundMesh->vertexCount);
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}
