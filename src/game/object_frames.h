#pragma once

#include <cstddef>

#include "../engine/dialog_box.h"

namespace game {

using FrameStyle = engine::DialogBox::FrameStyle;
using Border = engine::DialogBox::Border;

// Uno script che finisce con '*' vale per tutti quelli che iniziano così.
struct ObjectFrame {
  const char* script;
  const FrameStyle* style;
};

struct ObjectFrameTable {
  const char* room;
  const ObjectFrame* entries;
  const std::size_t* count;
};

// La cornice della narrazione mentre si guarda un oggetto; nullptr se l'oggetto non ne ha una.
const FrameStyle* object_frame(const char* script);

extern const FrameStyle kPoliNetworkFrame;

extern const ObjectFrame kSharedObjectFrames[];
extern const std::size_t kSharedObjectFrameCount;
extern const ObjectFrame kHubObjectFrames[];
extern const std::size_t kHubObjectFrameCount;
extern const ObjectFrame kLibraryObjectFrames[];
extern const std::size_t kLibraryObjectFrameCount;
extern const ObjectFrame kStationObjectFrames[];
extern const std::size_t kStationObjectFrameCount;
extern const ObjectFrame kAulaObjectFrames[];
extern const std::size_t kAulaObjectFrameCount;
extern const ObjectFrame kObserverObjectFrames[];
extern const std::size_t kObserverObjectFrameCount;

extern const ObjectFrameTable kObjectFrameTables[];
extern const std::size_t kObjectFrameTableCount;

}  // namespace game
