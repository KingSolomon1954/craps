// Smallest useful SFML program: proves that a window opens from the build
// container, draws smoothly, and follows the mouse.
//
// A strip of green felt with a gold rail and four bet boxes. A box lights
// up under the mouse, and clicking it slides a chip there.
//
//   sfml-window                      run until closed, or Esc
//   sfml-window --screenshot FILE    draw for a second, save, and exit

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <optional>
#include <string>

namespace
{
    constexpr sf::Vector2f viewSize{960.f, 540.f};

    const sf::Color felt   {  0,  92,  54};
    const sf::Color feltHot{ 34, 139,  90};
    const sf::Color gold   {212, 175,  55};
    const sf::Color purple { 84,  34, 120};

    void drawChip(sf::RenderTarget& target, sf::Vector2f center)
    {
        constexpr float radius = 28.f;

        sf::CircleShape chip(radius, 64);
        chip.setOrigin({radius, radius});
        chip.setPosition(center);
        chip.setFillColor(purple);
        chip.setOutlineColor(gold);
        chip.setOutlineThickness(4.f);
        target.draw(chip);

        sf::CircleShape inner(radius * 0.55f, 48);
        inner.setOrigin({radius * 0.55f, radius * 0.55f});
        inner.setPosition(center);
        inner.setFillColor(sf::Color::Transparent);
        inner.setOutlineColor(gold);
        inner.setOutlineThickness(2.f);
        target.draw(inner);
    }
}

int main(int argc, char* argv[])
{
    std::string screenshot;
    if (argc == 3 && std::string(argv[1]) == "--screenshot")
    {
        screenshot = argv[2];
    }
    else if (argc != 1)
    {
        std::cerr << "usage: sfml-window [--screenshot FILE]\n";
        return 2;
    }

    sf::ContextSettings settings;
    settings.antiAliasingLevel = 4;

    sf::RenderWindow window(sf::VideoMode({960u, 540u}), "Royal Craps - SFML",
                            sf::Style::Default, sf::State::Windowed, settings);
    if (!window.isOpen())
    {
        std::cerr << "Could not open a window\n";
        return 1;
    }
    window.setVerticalSyncEnabled(true);
    window.setView(sf::View(sf::FloatRect({0.f, 0.f}, viewSize)));

    const auto& got = window.getSettings();
    std::cout << "OpenGL " << got.majorVersion << "." << got.minorVersion
              << ", anti-aliasing " << got.antiAliasingLevel << "\n";

    std::array<sf::RectangleShape, 4> boxes;
    for (std::size_t i = 0; i < boxes.size(); ++i)
    {
        boxes[i].setSize({180.f, 180.f});
        boxes[i].setPosition({90.f + 200.f * static_cast<float>(i), 120.f});
        boxes[i].setOutlineColor(sf::Color::White);
        boxes[i].setOutlineThickness(3.f);
    }

    sf::RectangleShape rail(viewSize - sf::Vector2f{40.f, 40.f});
    rail.setPosition({20.f, 20.f});
    rail.setFillColor(felt);
    rail.setOutlineColor(gold);
    rail.setOutlineThickness(12.f);

    const sf::Vector2f home{480.f, 430.f};
    sf::Vector2f chip   = home;
    sf::Vector2f target = home;
    if (!screenshot.empty())
    {
        target = boxes[1].getGlobalBounds().getCenter();
    }

    sf::Clock frameClock;
    sf::Clock runClock;
    unsigned  frames = 0;

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                {
                    window.close();
                }
            }
            else if (const auto* click =
                         event->getIf<sf::Event::MouseButtonPressed>())
            {
                const auto at = window.mapPixelToCoords(click->position);
                for (const auto& box : boxes)
                {
                    if (box.getGlobalBounds().contains(at))
                    {
                        target = box.getGlobalBounds().getCenter();
                    }
                }
            }
        }

        // Ease the chip toward its target, the same at any frame rate.
        const float dt = std::min(frameClock.restart().asSeconds(), 0.1f);
        chip += (target - chip) * (1.f - std::exp(-8.f * dt));

        const auto mouse =
            window.mapPixelToCoords(sf::Mouse::getPosition(window));

        window.clear(sf::Color(40, 24, 16));
        window.draw(rail);
        for (auto& box : boxes)
        {
            const bool hot = box.getGlobalBounds().contains(mouse);
            box.setFillColor(hot ? feltHot : sf::Color::Transparent);
            window.draw(box);
        }
        drawChip(window, chip);
        ++frames;

        const float ran = runClock.getElapsedTime().asSeconds();
        if (!screenshot.empty() && ran > 1.f)
        {
            // Copied before display(), which may discard the back buffer.
            sf::Texture texture(window.getSize());
            texture.update(window);
            std::cout << static_cast<int>(static_cast<float>(frames) / ran)
                      << " frames per second\n";
            return texture.copyToImage().saveToFile(screenshot) ? 0 : 1;
        }
        window.display();
    }
    return 0;
}
