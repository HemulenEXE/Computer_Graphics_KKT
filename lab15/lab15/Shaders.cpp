#include "Shaders.h"

#include <iostream>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

namespace
{
    // ------------------------------------------------------------------
    // Вершинный шейдер: мировые координаты/нормали + колыхание (задание 16).
    // Смещение считается в ЛОКАЛЬНЫХ координатах до умножения на model:
    //   swayMode 1 — вес растет с высотой aPos.y (ёлка, воздушные шары);
    //   swayMode 2 — вес растет вдоль aPos.x (флаг от древка).
    // Фаза зависит от позиции объекта (model[3]), чтобы экземпляры
    // колыхались вразнобой.
    // ------------------------------------------------------------------
    const char* vertexShaderSource = R"(
        #version 330 core

        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec2 aTexCoord;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;

        uniform float uTime;
        uniform float uSwayAmplitude; // 0 — колыхание выключено
        uniform int   uSwayMode;      // 1 — по высоте, 2 — вдоль X (флаг)
        uniform float uSwayHeight;    // нормировка веса

        out vec3 FragPos;
        out vec3 Normal;
        out vec2 TexCoord;

        void main() {
            vec3 pos = aPos;
            if (uSwayAmplitude > 0.0) {
                float phase = model[3].x * 0.35 + model[3].z * 0.27;
                float coord = (uSwayMode == 2) ? aPos.x : aPos.y;
                float w = clamp(coord / max(uSwayHeight, 0.001), 0.0, 1.0);
                w = w * w; // у основания почти неподвижно, к вершине сильнее
                pos.x += sin(uTime * 1.7 + phase + aPos.y * 0.35) * uSwayAmplitude * w;
                pos.z += cos(uTime * 1.3 + phase * 1.7 + aPos.y * 0.30) * uSwayAmplitude * 0.6 * w;
                if (uSwayMode == 2)
                    pos.y += sin(uTime * 2.3 + phase + aPos.x * 2.0) * uSwayAmplitude * 0.25 * w;
            }
            vec4 worldPos = model * vec4(pos, 1.0);
            FragPos = worldPos.xyz;
            // Матрица нормалей: корректно при неравномерном масштабе
            Normal = mat3(transpose(inverse(model))) * aNormal;
            TexCoord = aTexCoord;
            gl_Position = projection * view * worldPos;
        }
    )";
    // ------------------------------------------------------------------
    // Фрагментный шейдер: Фонг от направленного источника + карта нормалей
    // (задание 17, cotangent-frame через производные, без tangent-атрибута)
    // + emissive + туман по дальности.
    // ------------------------------------------------------------------
    const char* fragShaderSource = R"(
        #version 330 core

        in vec3 FragPos;
        in vec3 Normal;
        in vec2 TexCoord;

        out vec4 color;

        uniform sampler2D objectTexture;
        uniform sampler2D normalMap;
        uniform int uUseNormalMap;
        uniform int uEmissive;

        uniform vec3 uTint;
        uniform vec3 uViewPos;

        uniform vec3 uDirLightDirection;
        uniform vec3 uDirLightColor;
        uniform float uAmbientStrength;
        uniform float uShininess;

        uniform vec3 uFogColor;
        uniform float uFogNear;
        uniform float uFogFar;

        // Карта нормалей без tangent-атрибута: TBN строится по производным
        // позиции и UV (cotangent frame, Christian Schueler).
        vec3 perturbNormal(vec3 N) {
            vec3 dp1 = dFdx(FragPos);
            vec3 dp2 = dFdy(FragPos);
            vec2 duv1 = dFdx(TexCoord);
            vec2 duv2 = dFdy(TexCoord);

            vec3 dp2perp = cross(dp2, N);
            vec3 dp1perp = cross(N, dp1);
            vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;
            vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;

            float invmax = inversesqrt(max(dot(T, T), dot(B, B)) + 1e-8);
            mat3 TBN = mat3(T * invmax, B * invmax, N);

            vec3 mapN = texture(normalMap, TexCoord).xyz * 2.0 - 1.0;
            mapN.xy *= 1.6; // сила рельефа
            return normalize(TBN * mapN);
        }

        void main() {
            vec3 texColor = texture(objectTexture, TexCoord).rgb * uTint;
            vec3 result;

            if (uEmissive != 0) {
                // Светится сам (звезда на ёлке), освещение не считаем
                result = texColor;
            } else {
                vec3 N = normalize(Normal);
                vec3 V = normalize(uViewPos - FragPos);
                if (uUseNormalMap != 0)
                    N = perturbNormal(N);

                vec3 L = normalize(-uDirLightDirection);

                // Фонг: ambient + diffuse + specular
                vec3 ambient = uAmbientStrength * uDirLightColor;
                float diff = max(dot(N, L), 0.0);
                vec3 R = reflect(-L, N);
                float spec = pow(max(dot(R, V), 0.0), uShininess);

                result = (ambient + diff * uDirLightColor) * texColor
                       + 0.35 * spec * uDirLightColor;
            }

            // Дымка по дальности: край поля растворяется в цвете неба
            float dist = length(uViewPos - FragPos);
            float fog = smoothstep(uFogNear, uFogFar, dist);
            result = mix(result, uFogColor, fog);

            color = vec4(result, 1.0);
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

    int linkOk = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linkOk);
    if (!linkOk)
    {
        int infologLen = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
        std::vector<char> infoLog(infologLen > 1 ? infologLen : 1);
        glGetProgramInfoLog(program, infologLen, nullptr, infoLog.data());
        std::cout << "error link shaders: " << infoLog.data() << "\n";
    }

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "objectTexture"), 0);
    glUniform1i(glGetUniformLocation(program, "normalMap"), 1);
    glUseProgram(0);

    glDeleteShader(vShader);
    glDeleteShader(fShader);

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
    const RenderSettings& render,
    float time)
{
    if (objects.empty())
        return;

    glUseProgram(program);

    // Глобальные uniform'ы: камера, свет, туман, время
    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(glGetUniformLocation(program, "uViewPos"), 1, glm::value_ptr(viewPos));

    glUniform3fv(glGetUniformLocation(program, "uDirLightDirection"), 1, glm::value_ptr(lights.dirDirection));
    glUniform3fv(glGetUniformLocation(program, "uDirLightColor"), 1, glm::value_ptr(lights.dirColor));
    glUniform1f(glGetUniformLocation(program, "uAmbientStrength"), lights.ambientStrength);
    glUniform1f(glGetUniformLocation(program, "uShininess"), lights.shininess);

    glUniform3fv(glGetUniformLocation(program, "uFogColor"), 1, glm::value_ptr(render.fogColor));
    glUniform1f(glGetUniformLocation(program, "uFogNear"), render.fogNear);
    glUniform1f(glGetUniformLocation(program, "uFogFar"), render.fogFar);
    glUniform1f(glGetUniformLocation(program, "uTime"), time);

    const GLint modelLocation = glGetUniformLocation(program, "model");
    const GLint tintLocation = glGetUniformLocation(program, "uTint");
    const GLint emissiveLocation = glGetUniformLocation(program, "uEmissive");
    const GLint normalMapLocation = glGetUniformLocation(program, "uUseNormalMap");
    const GLint swayAmpLocation = glGetUniformLocation(program, "uSwayAmplitude");
    const GLint swayModeLocation = glGetUniformLocation(program, "uSwayMode");
    const GLint swayHeightLocation = glGetUniformLocation(program, "uSwayHeight");

    // На каждый экземпляр меняются только model / tint / эффекты
    const Mesh* boundMesh = nullptr;
    for (const SceneObject& object : objects)
    {
        if (object.mesh != boundMesh)
        {
            boundMesh = object.mesh;
            glBindVertexArray(boundMesh->vao);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, boundMesh->texture);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D,
                boundMesh->normalTexture ? boundMesh->normalTexture : boundMesh->texture);
        }
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(object.model));
        glUniform3fv(tintLocation, 1, glm::value_ptr(object.tint));
        glUniform1i(emissiveLocation, object.emissive ? 1 : 0);
        glUniform1i(normalMapLocation, object.normalMapped && boundMesh->normalTexture ? 1 : 0);
        glUniform1f(swayAmpLocation, object.swayAmplitude);
        glUniform1i(swayModeLocation, object.swayMode);
        glUniform1f(swayHeightLocation, object.swayHeight);
        glDrawArrays(GL_TRIANGLES, 0, boundMesh->vertexCount);
    }

    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}