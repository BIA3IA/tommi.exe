#pragma once

#include <cstddef>
#include <cstdint>

namespace game {

struct ObjectBarkGroup {
  const char* script;
  const char* seen_flag;
  const char* prefix;
  uint8_t count;
};

inline constexpr ObjectBarkGroup kObjectBarkGroups[] = {
    {"hub_bowl", "ex_hub_bowl", "repeat_hub_bowl", 4},
    {"hub_tally", "ex_hub_tally", "repeat_hub_tally", 4},
    {"hub_cushion", "ex_hub_cushion", "repeat_hub_cushion", 4},
    {"hub_plant", "ex_hub_plant", "repeat_hub_plant", 4},
    {"hub_tree", "ex_hub_tree", "repeat_hub_tree", 4},
    {"library_shelf_names", "ex_library_shelf_names", "repeat_library_shelf_names", 4},
    {"library_spellbook", "ex_library_spellbook", "repeat_library_spellbook", 4},
    {"station_weather_terminal", "ex_station_weather_terminal", "repeat_station_weather_terminal", 4},
    {"station_signs", "ex_station_signs", "repeat_station_signs", 4},
    {"station_bench", "ex_station_bench", "repeat_station_bench", 4},
    {"station_puddle", "ex_station_puddle", "repeat_station_puddle", 4},
    {"station_lost_property", "ex_station_lost_property", "repeat_station_lost_property", 4},
    {"station_vending", "ex_station_vending", "repeat_station_vending", 4},
    {"observer_eye", "ex_observer_eye", "repeat_observer_eye", 4},
    {"observer_static", "ex_observer_static", "repeat_observer_static", 4},
    {"observer_cables", "ex_observer_cables", "repeat_observer_cables", 4},
    {"observer_apples", "ex_observer_apples", "repeat_observer_apples", 4},
    {"observer_nayru", "ex_observer_nayru", "repeat_observer_nayru", 4},
    {"observer_pirate", "ex_observer_pirate", "repeat_observer_pirate", 4},
};
inline constexpr std::size_t kObjectBarkGroupCount = sizeof(kObjectBarkGroups) / sizeof(kObjectBarkGroups[0]);

}  // namespace game
