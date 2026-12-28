#pragma once

#include <random>
#include <vector>

#include <glm/glm.hpp>

#include "Shaders.h"
#include "Meshes.h"

// Цель доставки — домик. Столкновение проверяется по расстоянию между
// центрами и сумме радиусов (см. Scene::update).
struct DeliveryTarget
{
    glm::vec3 position{ 0.0f };
    float radius = 3.2f;
};

// Летящая вниз посылка.
struct Parcel
{
    glm::vec3 position{ 0.0f };
    glm::vec3 velocity{ 0.0f };
    float radius = 0.35f;
    float spin = 0.0f; // угол вращения для красоты
};

// Занятое место на поле (для случайного размещения без пересечений).
struct PlacedObject
{
    glm::vec3 position{ 0.0f };
    float radius = 1.0f;
};

// Мир игры: поле, ёлка, цели-домики, декорации, тучки, шары, дирижабль.
class Scene
{
public:
    void init();
    ~Scene();

    // Управление дирижаблем с клавиатуры (задание 1): W/S вперед/назад,
    // A/D поворот, Q/E вбок, Space/Shift вверх/вниз.
    void handleInput(float deltaTime);

    // Физика посылок, столкновения, счет, пересборка списка объектов.
    void update(float deltaTime);

    // Сброс посылки из брюха дирижабля (Enter).
    void dropParcel();

    // В режиме прицеливания дирижабль скрывается (камера под ним).
    void setHideShip(bool hide) { m_hideShip = hide; }

    const std::vector<SceneObject>& getObjects() const { return m_objects; }
    const glm::vec3& getShipPosition() const { return m_shipPosition; }
    glm::vec3 getShipForward() const;
    int getDelivered() const { return m_delivered; }
    int getDropped() const { return m_dropped; }
    float getTime() const { return m_time; }
    const LightSettings& getLights() const { return m_lights; }

private:
    float randFloat(float minValue, float maxValue);
    glm::mat4 shipModelMatrix() const;
    // Случайная свободная точка поля: не пересекается с ёлкой и занятыми местами.
    glm::vec3 findFreeSpot(float radius);
    void rebuildObjects();
    void destroyAll();

    // Меши (геометрия в GPU)
    Mesh m_ground;
    Mesh m_treeTrunk;
    Mesh m_treeFoliage;
    Mesh m_star;
    Mesh m_houseWalls;
    Mesh m_houseRoof;
    Mesh m_door;
    Mesh m_snowmanBody;
    Mesh m_snowmanHat;
    Mesh m_snowmanNose;
    Mesh m_cloud;
    Mesh m_balloonEnvelope;
    Mesh m_balloonBasket;
    Mesh m_zeppelinEnvelope;
    Mesh m_zeppelinBody;
    Mesh m_parcel;
    Mesh m_flagPole;
    Mesh m_flag;

    // Все созданные текстуры (включая карту нормалей) — для очистки.
    std::vector<GLuint> m_textures;

    std::vector<SceneObject> m_staticObjects; // поле, ёлка, декорации, тучки, шары
    std::vector<SceneObject> m_objects;       // статика + динамика на текущий кадр

    std::vector<DeliveryTarget> m_targets; // домики-цели (задание 3)
    std::vector<PlacedObject> m_snowmen;   // декорации, вид 1
    std::vector<PlacedObject> m_firs;      // декорации, вид 2
    std::vector<PlacedObject> m_clouds;    // грозовые тучки (задание 7)
    std::vector<PlacedObject> m_balloons;  // воздушные шары (задание 7)
    std::vector<Parcel> m_parcels;
    std::vector<PlacedObject> m_occupied;  // занятые места на поле

    // Состояние дирижабля
    // Старт сбоку от ёлки, чтобы она была видна в кадре рядом с дирижаблем
    glm::vec3 m_shipPosition{ 12.0f, 18.0f, 36.0f };
    glm::vec3 m_shipVelocity{ 0.0f };
    float m_yaw = 0.0f;   // 0 — нос смотрит вдоль -Z (к ёлке)
    float m_roll = 0.0f;  // визуальный крен при повороте
    float m_time = 0.0f;
    bool m_hideShip = false; // скрыть дирижабль в режиме прицеливания

    int m_delivered = 0;
    int m_dropped = 0;

    LightSettings m_lights;
    std::mt19937 m_rng{ std::random_device{}() };
};