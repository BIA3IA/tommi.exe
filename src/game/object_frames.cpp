#include "object_frames.h"

#include <cstring>
#include <iterator>

namespace game {

namespace {

// Tre nodi collegati, come nel logo: il blu dell'associazione con i nodi chiari.
constexpr const char* kPoliNetworkRows[] = {
    "..##.....##..", ".#++#...#++#.", ".#++#####++#.", "..##..#..##..",
    "......#......", ".....###.....", "....#+++#....", ".....###.....",
};

bool matches(const char* pattern, const char* script, bool prefix) {
  const std::size_t n = std::strlen(pattern);
  if (n > 0 && pattern[n - 1] == '*') return prefix && std::strncmp(pattern, script, n - 1) == 0;
  return !prefix && std::strcmp(pattern, script) == 0;
}

}  // namespace

constexpr FrameStyle kPoliNetworkFrame = {kPoliNetworkRows, 13, 8, 2, 0x12D6, 0xDF1F, Border::Double, 3};
static_assert(engine::DialogBox::fits(kPoliNetworkFrame));

const ObjectFrame kSharedObjectFrames[] = {
    {"station_billboard", &kPoliNetworkFrame},  {"aula_poster", &kPoliNetworkFrame},
    {"hub_polinetwork", &kPoliNetworkFrame},    {"library_polinetwork", &kPoliNetworkFrame},
    {"observer_polinetwork", &kPoliNetworkFrame},
};
const std::size_t kSharedObjectFrameCount = std::size(kSharedObjectFrames);

const ObjectFrameTable kObjectFrameTables[] = {
    {"SHARED", kSharedObjectFrames, &kSharedObjectFrameCount},
    {"HUB", kHubObjectFrames, &kHubObjectFrameCount},
    {"LIBRARY", kLibraryObjectFrames, &kLibraryObjectFrameCount},
    {"STATION", kStationObjectFrames, &kStationObjectFrameCount},
    {"AULA", kAulaObjectFrames, &kAulaObjectFrameCount},
    {"OBSERVER", kObserverObjectFrames, &kObserverObjectFrameCount},
};
const std::size_t kObjectFrameTableCount = std::size(kObjectFrameTables);

const FrameStyle* object_frame(const char* script) {
  if (!script) return nullptr;
  // Prima i nomi esatti: così un tubo può avere la sua cornice anche se c'è "observer_pipe_*".
  for (bool prefix : {false, true}) {
    for (const ObjectFrameTable& table : kObjectFrameTables) {
      for (std::size_t i = 0; i < *table.count; ++i) {
        if (matches(table.entries[i].script, script, prefix)) return table.entries[i].style;
      }
    }
  }
  return nullptr;
}

}  // namespace game
