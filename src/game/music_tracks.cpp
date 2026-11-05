#include "music_tracks.h"

#include "../generated/audio.h"

namespace game {

const engine::Music* find_music(const char* name) { return gen::audio::find_music(name); }

}  // namespace game
