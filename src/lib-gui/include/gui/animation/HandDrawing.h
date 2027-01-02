//----------------------------------------------------------------
//
// File: HandDrawing.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/HandMotion.h>
#include <gui/animation/PlayerHands.h>
#include <gui/animation/ThrowView.h>
#include <SFML/Graphics/Color.hpp>
#include <array>
#include <cstddef>
#include <functional>

namespace Gui {

/// Draws a throwing hand in the dice window, a bit like a cartoon: round shaded parts with a
/// dark outline, and a sleeve. The parts are drawn from the farthest to the nearest, and the
/// dice in between.
namespace HandDrawing {

void addShadow(ThrowView::Mesh& mesh, const HandShape& hand);

/// The dice are where they are, and drawDie is called for each of them. held is while the hand
/// has them, and they are then behind it when its back is seen.
void add(ThrowView::Mesh& mesh, const HandShape& hand, SkinTone skin, sf::Color sleeve,
         const std::array<sf::Vector3f, 2>& dice, bool held,
         const std::function<void(std::size_t)>& drawDie);

} // namespace HandDrawing

} // namespace Gui

//----------------------------------------------------------------
