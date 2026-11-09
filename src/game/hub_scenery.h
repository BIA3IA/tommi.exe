#pragma once

#include <cstdint>

#include "../engine/canvas.h"

namespace game {

// L'alberello con le luci di Tommi, in basso a sinistra: anche hub_tree e la sua collisione in HUB.tmj.
constexpr int kHubTreeX = 144, kHubTreeY = 236, kHubTreeW = 32, kHubTreeH = 48;
constexpr int kHubTreeBaseY = 268, kHubTreeBaseH = 16;

// Pavimento e pareti; ring_seen lascia un filo d'oro nello specchio.
void draw_hub_background(engine::Canvas& canvas, bool memory_1, bool memory_2, bool memory_3, bool memory_aula,
                         bool ring_seen = false);

void draw_hub_objects(engine::Canvas& canvas, int min_y, int max_y, uint32_t ticks = 0);

// L'apparizione dopo il quarto sigillo: level da 0 a 256 fa crescere l'anello e abbassa la stanza.
void draw_hub_ring(engine::Canvas& canvas, int level, uint32_t ticks);

// Il riflesso di Halloween: Tommi con il trucco da scheletro, dentro il vetro dello specchio.
void draw_mirror_halloween(engine::Canvas& canvas);

}  // namespace game
