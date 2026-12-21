#include "Shading.h"

#include <iostream>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

namespace
{
    // ------------------------------------------------------------------
    // Вершинный шейдер — ЗАГЛУШКА каркаса (участник 2 расширит: прожектор,
    // дополнительные источники). Уже делает то, что нужно моделям света:
    // мировые координаты фрагмента и нормали через матрицу нормалей.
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

        // Источники света (заглушка каркаса участника 2)
        uniform vec3 uDirLightDirection;
        uniform vec3 uDirLightColor;
        uniform int  uDirLightEnabled;
        uniform vec3 uPointLightPosition;
        uniform vec3 uPointLightColor;
        uniform int  uPointLightEnabled;
        uniform float uAttConstant;
        uniform float uAttLinear;
        uniform float uAttQuadratic;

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

            // Направленный источник (заглушка участника 2)
            if (uDirLightEnabled != 0) {
                vec3 L = normalize(-uDirLightDirection);
                result += shadeSurface(N, V, L, uDirLightColor, texColor);
            }

            // Точечный источник с затуханием 1/(kc + kl*d + kq*d^2)
            if (uPointLightEnabled != 0) {
                vec3 toLight = uPointLightPosition - FragPos;
                float d = length(toLight);
                vec3 L = toLight / max(d, 1e-4);
                float attenuation = 1.0 / (uAttConstant + uAttLinear * d + uAttQuadratic * d * d);
                result += shadeSurface(N, V, L, uPointLightColor * attenuation, texColor);
            }

            // Toon: обводка силуэта — затемнение на скользящих углах взгляда
            if (uShadingModel == 1) {
                float rim = dot(N, V);
                result *= smoothstep(0.05, 0.35, rim);
            }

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

    glUniform3fv(glGetUniformLocation(program, "uDirLightDirection"), 1, glm::value_ptr(lights.dirDirection));
    glUniform3fv(glGetUniformLocation(program, "uDirLightColor"), 1, glm::value_ptr(lights.dirColor));
    glUniform1i(glGetUniformLocation(program, "uDirLightEnabled"), lights.dirEnabled ? 1 : 0);
    glUniform3fv(glGetUniformLocation(program, "uPointLightPosition"), 1, glm::value_ptr(lights.pointPosition));
    glUniform3fv(glGetUniformLocation(program, "uPointLightColor"), 1, glm::value_ptr(lights.pointColor));
    glUniform1i(glGetUniformLocation(program, "uPointLightEnabled"), lights.pointEnabled ? 1 : 0);
    glUniform1f(glGetUniformLocation(program, "uAttConstant"), lights.attenuationConstant);
    glUniform1f(glGetUniformLocation(program, "uAttLinear"), lights.attenuationLinear);
    glUniform1f(glGetUniformLocation(program, "uAttQuadratic"), lights.attenuationQuadratic);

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