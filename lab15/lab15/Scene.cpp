#include "Scene.h"

#include <algorithm>
#include <cmath>

#include <SFML/Window/Keyboard.hpp>

#include "Textures.h"

namespace
{
    const float FIELD_HALF = 160.0f;  // полуразмер поля (меш 320x320)
    const float PLACE_HALF = 130.0f;  // зона случайного размещения
    const float SHIP_SPEED = 14.0f;   // единиц в секунду
    const float SHIP_TURN = 70.0f;    // градусов в секунду
    const float GRAVITY = 16.0f;
    const float TREE_RADIUS = 5.0f;   // зона вокруг ёлки, куда нельзя ставить
    const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

    glm::mat4 translated(const glm::vec3& offset, const glm::vec3& scale = glm::vec3(1.0f))
    {
        return glm::scale(glm::translate(glm::mat4(1.0f), offset), scale);
    }
}

float Scene::randFloat(float minValue, float maxValue)
{
    return std::uniform_real_distribution<float>(minValue, maxValue)(m_rng);
}

glm::vec3 Scene::getShipForward() const
{
    // Модель дирижабля носом вдоль -Z, поворот model = rotateY(yaw):
    // forward = rotateY(yaw) * (0,0,-1)
    const float yawRad = glm::radians(m_yaw);
    return glm::vec3(-std::sin(yawRad), 0.0f, -std::cos(yawRad));
}

// Свободная точка поля: не пересекается с ёлкой и занятыми местами
// (домики, снеговики, ёлочки). Для респавна домика его старое место
// исключается из проверки через ignoreIndex.
glm::vec3 Scene::findFreeSpot(float radius)
{
    for (int attempt = 0; attempt < 300; ++attempt)
    {
        const glm::vec3 candidate(randFloat(-PLACE_HALF, PLACE_HALF), 0.0f,
                                  randFloat(-PLACE_HALF, PLACE_HALF));
        if (glm::length(glm::vec2(candidate.x, candidate.z)) < TREE_RADIUS + radius + 3.0f)
            continue;

        bool free = true;
        for (const PlacedObject& other : m_occupied)
        {
            if (glm::length(glm::vec2(candidate.x - other.position.x, candidate.z - other.position.z))
                < radius + other.radius + 4.0f)
            {
                free = false;
                break;
            }
        }
        if (free)
            return candidate;
    }
    // Крайний случай: поле забито — ставим у края (практически недостижимо)
    return glm::vec3(randFloat(-PLACE_HALF, PLACE_HALF), 0.0f, PLACE_HALF);
}

void Scene::init()
{
    // --- Текстуры (процедурные, как в lab14 через sf::Image) ---
    const GLuint grassTex = uploadTexture(Textures::grass());
    const GLuint barkTex = uploadTexture(Textures::bark());
    const GLuint foliageTex = uploadTexture(Textures::foliage());
    const GLuint fabricTex = uploadTexture(Textures::fabric());
    const GLuint fabricNormTex = uploadTexture(Textures::fabricNormal());
    const GLuint wallTex = uploadTexture(Textures::wall());
    const GLuint roofTex = uploadTexture(Textures::roof());
    const GLuint cloudTex = uploadTexture(Textures::cloud());
    const GLuint balloonTex = uploadTexture(Textures::balloon());
    const GLuint snowTex = uploadTexture(Textures::snow());
    const GLuint parcelTex = uploadTexture(Textures::parcel());
    const GLuint flagTex = uploadTexture(Textures::flag());
    const GLuint starTex = uploadTexture(Textures::star());
    m_textures = { grassTex, barkTex, foliageTex, fabricTex, fabricNormTex, wallTex,
                   roofTex, cloudTex, balloonTex, snowTex, parcelTex, flagTex, starTex };

    // --- Поле и новогодняя ёлка ---
    m_ground = uploadMesh(makePlane(FIELD_HALF * 2.0f, FIELD_HALF * 2.0f, 8, 32.0f), grassTex);
    m_treeTrunk = uploadMesh(makeCylinder(0.4f, 0.3f, 1.6f, 16), barkTex);

    std::vector<Vertex> foliage;
    appendTransformed(foliage, makeCylinder(2.6f, 0.0f, 3.0f, 24, false), translated({ 0.0f, 1.2f, 0.0f }));
    appendTransformed(foliage, makeCylinder(2.0f, 0.0f, 2.6f, 24, false), translated({ 0.0f, 3.0f, 0.0f }));
    appendTransformed(foliage, makeCylinder(1.4f, 0.0f, 2.2f, 24, false), translated({ 0.0f, 4.6f, 0.0f }));
    m_treeFoliage = uploadMesh(foliage, foliageTex);

    // Звезда «запекается» на высоту верхушки, чтобы колыхание (вес по aPos.y)
    // двигало ее вместе с макушкой ёлки.
    std::vector<Vertex> star;
    appendTransformed(star, makeSphere(0.35f, 16, 8), translated({ 0.0f, 7.05f, 0.0f }));
    m_star = uploadMesh(star, starTex);
    // --- Домики-цели: сруб + двускатная крыша + дверь ---
    std::vector<Vertex> walls;
    appendTransformed(walls, makeBox(4.0f, 2.6f, 4.0f), translated({ 0.0f, 1.3f, 0.0f }));
    m_houseWalls = uploadMesh(walls, wallTex);

    std::vector<Vertex> roof;
    appendTransformed(roof, makeRoofPrism(4.6f, 1.8f, 4.6f), translated({ 0.0f, 2.6f, 0.0f }));
    m_houseRoof = uploadMesh(roof, roofTex);

    std::vector<Vertex> door;
    appendTransformed(door, makeBox(0.9f, 1.7f, 0.12f), translated({ 0.0f, 0.85f, 2.03f }));
    m_door = uploadMesh(door, parcelTex);

    // --- Декорации, вид 1: снеговики ---
    std::vector<Vertex> snowman;
    appendTransformed(snowman, makeSphere(1.0f, 20, 12), translated({ 0.0f, 1.0f, 0.0f }));
    appendTransformed(snowman, makeSphere(0.7f, 20, 12), translated({ 0.0f, 2.3f, 0.0f }));
    appendTransformed(snowman, makeSphere(0.45f, 16, 10), translated({ 0.0f, 3.25f, 0.0f }));
    m_snowmanBody = uploadMesh(snowman, snowTex);

    std::vector<Vertex> hat;
    appendTransformed(hat, makeCylinder(0.55f, 0.55f, 0.07f, 16), translated({ 0.0f, 3.60f, 0.0f }));
    appendTransformed(hat, makeCylinder(0.34f, 0.34f, 0.55f, 16), translated({ 0.0f, 3.62f, 0.0f }));
    m_snowmanHat = uploadMesh(hat, snowTex);

    std::vector<Vertex> nose;
    glm::mat4 noseTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 3.25f, 0.40f));
    noseTransform = glm::rotate(noseTransform, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    appendTransformed(nose, makeCylinder(0.09f, 0.0f, 0.45f, 12, false), noseTransform);
    m_snowmanNose = uploadMesh(nose, parcelTex);

    // --- Грозовые тучки: гроздь сфер ---
    std::vector<Vertex> cloud;
    appendTransformed(cloud, makeSphere(2.2f, 20, 12), translated({ 0.0f, 0.0f, 0.0f }));
    appendTransformed(cloud, makeSphere(1.6f, 18, 10), translated({ 2.2f, 0.3f, 0.5f }));
    appendTransformed(cloud, makeSphere(1.7f, 18, 10), translated({ -2.1f, 0.2f, -0.3f }));
    appendTransformed(cloud, makeSphere(1.4f, 16, 10), translated({ 0.8f, 0.9f, -1.2f }));
    appendTransformed(cloud, makeSphere(1.5f, 16, 10), translated({ -0.9f, 0.8f, 1.1f }));
    appendTransformed(cloud, makeSphere(1.2f, 14, 8), translated({ 3.6f, -0.1f, -0.4f }));
    appendTransformed(cloud, makeSphere(1.2f, 14, 8), translated({ -3.5f, 0.0f, 0.6f }));
    m_cloud = uploadMesh(cloud, cloudTex);

    // --- Воздушные шары: оболочка + корзина ---
    std::vector<Vertex> envelope;
    appendTransformed(envelope, makeSphere(1.6f, 28, 18), translated({ 0.0f, 0.0f, 0.0f }, { 1.0f, 1.15f, 1.0f }));
    m_balloonEnvelope = uploadMesh(envelope, balloonTex);
    m_balloonBasket = uploadMesh(makeBox(0.9f, 0.7f, 0.9f), parcelTex);

    // --- Дирижабль: эллипсоид (ткань + normalmap) + гондола и оперение ---
    std::vector<Vertex> zeppelin;
    appendTransformed(zeppelin, makeSphere(1.0f, 48, 24), translated({ 0.0f, 0.0f, 0.0f }, { 1.5f, 1.5f, 3.6f }));
    m_zeppelinEnvelope = uploadMesh(zeppelin, fabricTex, fabricNormTex);

    std::vector<Vertex> body;
    appendTransformed(body, makeBox(0.9f, 0.6f, 1.9f), translated({ 0.0f, -1.8f, 0.2f }));
    appendTransformed(body, makeBox(0.1f, 0.9f, 0.9f), translated({ 0.0f, 0.95f, 3.15f }));
    appendTransformed(body, makeBox(0.1f, 0.9f, 0.9f), translated({ 0.0f, -0.95f, 3.15f }));
    appendTransformed(body, makeBox(0.9f, 0.1f, 0.9f), translated({ 0.95f, 0.0f, 3.15f }));
    appendTransformed(body, makeBox(0.9f, 0.1f, 0.9f), translated({ -0.95f, 0.0f, 3.15f }));
    // Однотонная «снежная» текстура + красный tint в rebuildObjects:
    // гондола и оперение сплошного цвета, без полос ткани
    m_zeppelinBody = uploadMesh(body, snowTex);

    // --- Посылка, флаг ---
    m_parcel = uploadMesh(makeBox(0.55f, 0.55f, 0.55f), parcelTex);
    m_flagPole = uploadMesh(makeCylinder(0.07f, 0.07f, 4.2f, 10), barkTex);
    m_flag = uploadMesh(makeFlagPlane(1.9f, 1.15f, 12), flagTex);

    // --- Случайное размещение без пересечений (задания 3 и 7) ---
    // Сначала цели-домики, затем декорации; m_occupied хранит занятые места.
    // Первые m_targets.size() записей m_occupied соответствуют домикам.
    for (int i = 0; i < 6; ++i) {
        DeliveryTarget target;
        target.position = findFreeSpot(target.radius);
        m_targets.push_back(target);
        m_occupied.push_back({ target.position, target.radius });
    }
    for (int i = 0; i < 5; ++i) {
        const glm::vec3 pos = findFreeSpot(1.3f);
        m_snowmen.push_back({ pos, 1.3f });
        m_occupied.push_back({ pos, 1.3f });
    }
    for (int i = 0; i < 8; ++i) {
        const glm::vec3 pos = findFreeSpot(1.6f);
        m_firs.push_back({ pos, 1.6f });
        m_occupied.push_back({ pos, 1.6f });
    }
    // Грозовые тучки в небе: проверяем расстояния только между тучками
    for (int i = 0; i < 6; ++i) {
        glm::vec3 pos(0.0f, 32.0f, 0.0f);
        for (int attempt = 0; attempt < 100; ++attempt) {
            pos = glm::vec3(randFloat(-140.0f, 140.0f), randFloat(28.0f, 40.0f), randFloat(-140.0f, 140.0f));
            bool ok = true;
            for (const PlacedObject& c : m_clouds)
                if (glm::length(pos - c.position) < 30.0f) { ok = false; break; }
            if (ok) break;
        }
        m_clouds.push_back({ pos, 5.0f });
    }
    // Воздушные шары ниже тучек
    for (int i = 0; i < 5; ++i) {
        glm::vec3 pos(0.0f, 16.0f, 0.0f);
        for (int attempt = 0; attempt < 100; ++attempt) {
            pos = glm::vec3(randFloat(-120.0f, 120.0f), randFloat(12.0f, 22.0f), randFloat(-120.0f, 120.0f));
            bool ok = true;
            for (const PlacedObject& b : m_balloons)
                if (glm::length(pos - b.position) < 25.0f) { ok = false; break; }
            if (ok) break;
        }
        m_balloons.push_back({ pos, 2.0f });
    }

    // --- Статические объекты сцены ---
    auto addStatic = [&](const Mesh& mesh, const glm::mat4& model,
                         const glm::vec3& tint = glm::vec3(1.0f),
                         float swayAmp = 0.0f, int swayMode = 1, float swayHeight = 1.0f,
                         bool emissive = false) {
        SceneObject obj;
        obj.mesh = &mesh;
        obj.model = model;
        obj.tint = tint;
        obj.swayAmplitude = swayAmp;
        obj.swayMode = swayMode;
        obj.swayHeight = swayHeight;
        obj.emissive = emissive;
        m_staticObjects.push_back(obj);
    };

    addStatic(m_ground, glm::mat4(1.0f));

    // Ёлка колыхается в вершинном шейдере (задание 16), звезда — вместе с ней
    addStatic(m_treeTrunk, glm::mat4(1.0f), glm::vec3(1.0f), 0.12f, 1, 7.0f);
    addStatic(m_treeFoliage, glm::mat4(1.0f), glm::vec3(1.0f), 0.12f, 1, 7.0f);
    addStatic(m_star, glm::mat4(1.0f), glm::vec3(1.0f), 0.12f, 1, 7.0f, true);

    // Флаг у ёлки: полотнище развевается от древка (swayMode 2)
    addStatic(m_flagPole, translated({ 7.0f, 0.0f, 5.0f }), glm::vec3(0.62f, 0.62f, 0.65f));
    addStatic(m_flag, translated({ 7.07f, 2.9f, 5.0f }), glm::vec3(1.0f), 0.28f, 2, 1.9f);

    // Декорации: маленькие ёлочки (те же меши, масштаб 0.45) и снеговики
    for (const PlacedObject& fir : m_firs) {
        const glm::mat4 model = translated(fir.position, glm::vec3(0.45f));
        addStatic(m_treeTrunk, model, glm::vec3(1.0f), 0.12f, 1, 7.0f);
        addStatic(m_treeFoliage, model, glm::vec3(1.0f), 0.12f, 1, 7.0f);
    }
    for (const PlacedObject& snowman : m_snowmen) {
        const glm::mat4 model = glm::rotate(translated(snowman.position),
                                            glm::radians(randFloat(0.0f, 360.0f)), WORLD_UP);
        addStatic(m_snowmanBody, model);
        addStatic(m_snowmanHat, model, glm::vec3(0.16f, 0.16f, 0.19f));
        addStatic(m_snowmanNose, model, glm::vec3(1.0f, 0.52f, 0.15f));
    }
    // Тучки и шары (задание 7); оболочка шара слегка покачивается (задание 16)
    for (const PlacedObject& c : m_clouds) {
        const float s = randFloat(0.9f, 1.5f);
        const float shade = randFloat(0.8f, 1.0f);
        addStatic(m_cloud, translated(c.position, glm::vec3(s)), glm::vec3(shade, shade, shade * 1.02f));
    }
    for (const PlacedObject& b : m_balloons) {
        const float s = randFloat(0.9f, 1.3f);
        addStatic(m_balloonEnvelope, translated(b.position, glm::vec3(s)), glm::vec3(1.0f), 0.08f, 1, 2.0f);
        addStatic(m_balloonBasket, translated(b.position + glm::vec3(0.0f, -2.35f * s, 0.0f), glm::vec3(s)),
                  glm::vec3(0.55f, 0.40f, 0.25f));
    }

    rebuildObjects();
}
Scene::~Scene()
{
    destroyAll();
}

void Scene::destroyAll()
{
    Mesh* meshes[] = {
        &m_ground, &m_treeTrunk, &m_treeFoliage, &m_star,
        &m_houseWalls, &m_houseRoof, &m_door,
        &m_snowmanBody, &m_snowmanHat, &m_snowmanNose,
        &m_cloud, &m_balloonEnvelope, &m_balloonBasket,
        &m_zeppelinEnvelope, &m_zeppelinBody,
        &m_parcel, &m_flagPole, &m_flag
    };
    for (Mesh* mesh : meshes)
        destroyMesh(*mesh);

    if (!m_textures.empty())
        glDeleteTextures(static_cast<GLsizei>(m_textures.size()), m_textures.data());
    m_textures.clear();
}

// Задание 1: полет во всех направлениях, в том числе вверх и вниз.
// Скан-коды (физические клавиши) — управление работает и при русской раскладке.
void Scene::handleInput(float deltaTime)
{
    const float turn = SHIP_TURN * deltaTime;
    float turnInput = 0.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::A)) { m_yaw += turn; turnInput += 1.0f; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::D)) { m_yaw -= turn; turnInput -= 1.0f; }

    const glm::vec3 forward = getShipForward();
    const glm::vec3 right = glm::normalize(glm::cross(forward, WORLD_UP));

    // Накапливаем направление: диагональ не быстрее движения вдоль оси
    glm::vec3 direction(0.0f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::W)) direction += forward;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::S)) direction -= forward;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::E)) direction += right;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::Q)) direction -= right;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::Space)) direction += WORLD_UP;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::LShift)) direction -= WORLD_UP;

    m_shipVelocity = glm::vec3(0.0f);
    if (glm::length(direction) > 0.0f) {
        m_shipVelocity = glm::normalize(direction) * SHIP_SPEED;
        m_shipPosition += m_shipVelocity * deltaTime;
    }

    // Не улетаем за поле и не падаем под землю
    m_shipPosition.x = std::clamp(m_shipPosition.x, -FIELD_HALF + 6.0f, FIELD_HALF - 6.0f);
    m_shipPosition.z = std::clamp(m_shipPosition.z, -FIELD_HALF + 6.0f, FIELD_HALF - 6.0f);
    m_shipPosition.y = std::clamp(m_shipPosition.y, 4.0f, 46.0f);

    // Визуальный крен при повороте (плавно)
    const float targetRoll = turnInput * 14.0f;
    m_roll += (targetRoll - m_roll) * std::fmin(1.0f, 6.0f * deltaTime);
}

void Scene::dropParcel()
{
    Parcel parcel;
    parcel.position = m_shipPosition + glm::vec3(0.0f, -2.2f, 0.0f);
    // Посылка наследует скорость дирижабля — летит по инерции вперед
    parcel.velocity = m_shipVelocity * 0.9f + glm::vec3(0.0f, -2.0f, 0.0f);
    parcel.spin = randFloat(0.0f, 6.28f);
    m_parcels.push_back(parcel);
    ++m_dropped;
}

void Scene::update(float deltaTime)
{
    m_time += deltaTime;

    for (size_t i = 0; i < m_parcels.size();)
    {
        Parcel& parcel = m_parcels[i];
        parcel.velocity.y -= GRAVITY * deltaTime;
        parcel.position += parcel.velocity * deltaTime;
        parcel.spin += 2.5f * deltaTime;

        bool removed = false;

        // Столкновение с целью: расстояние между центрами < суммы радиусов
        for (size_t t = 0; t < m_targets.size(); ++t)
        {
            DeliveryTarget& target = m_targets[t];
            const glm::vec3 center = target.position + glm::vec3(0.0f, 1.6f, 0.0f);
            if (glm::length(parcel.position - center) < parcel.radius + target.radius)
            {
                ++m_delivered;
                // Цель появляется в новом случайном месте без пересечений:
                // старое место домика временно исключаем из проверки
                m_occupied[t].position = glm::vec3(100000.0f);
                target.position = findFreeSpot(target.radius);
                m_occupied[t] = { target.position, target.radius };
                removed = true;
                break;
            }
        }

        // Столкновение с землей — посылка исчезает
        if (!removed && parcel.position.y <= parcel.radius)
            removed = true;

        if (removed)
            m_parcels.erase(m_parcels.begin() + static_cast<std::ptrdiff_t>(i));
        else
            ++i;
    }

    rebuildObjects();
}
glm::mat4 Scene::shipModelMatrix() const
{
    // Дирижабль: курс + визуальный крен
    glm::mat4 ship = glm::translate(glm::mat4(1.0f), m_shipPosition);
    ship = glm::rotate(ship, glm::radians(m_yaw), WORLD_UP);
    ship = glm::rotate(ship, glm::radians(m_roll), glm::vec3(0.0f, 0.0f, 1.0f));
    return ship;
}

// Пересборка кадра: статика + дирижабль + домики + летящие посылки.
void Scene::rebuildObjects()
{
    m_objects = m_staticObjects;

    auto addDynamic = [&](const Mesh& mesh, const glm::mat4& model,
                          const glm::vec3& tint = glm::vec3(1.0f), bool normalMapped = false) {
        SceneObject obj;
        obj.mesh = &mesh;
        obj.model = model;
        obj.tint = tint;
        obj.normalMapped = normalMapped;
        m_objects.push_back(obj);
    };

    // В режиме прицеливания камера висит под дирижаблем, поэтому
    // сам дирижабль не рисуем (иначе оболочка закрыла бы весь обзор).
    if (!m_hideShip)
    {
        // Оболочка с картой нормалей (задание 17)
        const glm::mat4 ship = shipModelMatrix();
        addDynamic(m_zeppelinEnvelope, ship, glm::vec3(1.0f), true);
        addDynamic(m_zeppelinBody, ship, glm::vec3(0.80f, 0.22f, 0.22f));
    }

    // Домики-цели
    for (const DeliveryTarget& target : m_targets)
    {
        const glm::mat4 model = translated(target.position);
        addDynamic(m_houseWalls, model);
        addDynamic(m_houseRoof, model);
        addDynamic(m_door, model, glm::vec3(0.45f, 0.30f, 0.18f));
    }

    // Летящие посылки (слегка вращаются)
    for (const Parcel& parcel : m_parcels)
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), parcel.position);
        model = glm::rotate(model, parcel.spin, WORLD_UP);
        model = glm::rotate(model, parcel.spin * 0.7f, glm::vec3(1.0f, 0.0f, 0.0f));
        addDynamic(m_parcel, model);
    }
}