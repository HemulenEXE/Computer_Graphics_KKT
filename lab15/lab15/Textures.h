#pragma once

#include <SFML/Graphics/Image.hpp>

// Процедурные текстуры (как в lab14 — через sf::Image, без внешних файлов).
// Все изображения 256x256, кроме star (однотонная).
namespace Textures
{
    sf::Image grass();        // заснеженная лужайка
    sf::Image bark();         // кора ствола
    sf::Image foliage();      // хвоя с огоньками гирлянды
    sf::Image fabric();       // ткань дирижабля: полосы и панели
    sf::Image fabricNormal(); // карта нормалей ткани (задание 17)
    sf::Image wall();         // сруб домика с окном
    sf::Image roof();         // черепица
    sf::Image cloud();        // грозовая тучка
    sf::Image balloon();      // полосы воздушного шара
    sf::Image snow();         // снег (снеговики)
    sf::Image parcel();       // картонная посылка с лентой
    sf::Image flag();         // красное полотнище со снежинкой
    sf::Image star();         // звезда на ёлке
}