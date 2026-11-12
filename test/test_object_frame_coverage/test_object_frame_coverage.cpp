#include <unity.h>

#include <cstring>
#include <string>
#include <vector>

#include "game/object_frames.h"
#include "generated/maps.h"

void setUp() {}
void tearDown() {}

// Ogni oggetto che si può guardare ha la sua cornice per la narrazione.
void test_every_interact_object_has_a_frame() {
  std::string missing;
  for (std::size_t r = 0; r < gen::map::kRoomCount; ++r) {
    const gen::map::Room& room = gen::map::kRooms[r];
    for (int i = 0; i < room.object_count; ++i) {
      const gen::map::Object& o = room.objects[i];
      if (o.kind != gen::map::Kind::Interact || !o.script) continue;
      if (game::object_frame(o.script) || missing.find(" " + std::string(o.script) + ",") != std::string::npos) continue;
      missing += " ";
      missing += o.script;
      missing += ",";
    }
  }
  if (!missing.empty()) TEST_FAIL_MESSAGE(("senza cornice:" + missing).c_str());
}

bool same_look(const game::FrameStyle& a, const game::FrameStyle& b) {
  if (a.width != b.width || a.height != b.height || a.color != b.color || a.border != b.border) return false;
  for (int row = 0; row < a.height; ++row) {
    if (std::strncmp(a.rows[row], b.rows[row], a.width) != 0) return false;
  }
  return true;
}

// Condividere lo stesso stile è voluto (PoliNetwork, i tubi); due copie uguali no.
void test_different_objects_do_not_look_the_same() {
  std::vector<std::pair<const char*, const game::FrameStyle*>> styles;
  for (std::size_t t = 0; t < game::kObjectFrameTableCount; ++t) {
    const game::ObjectFrameTable& table = game::kObjectFrameTables[t];
    for (std::size_t i = 0; i < *table.count; ++i) styles.emplace_back(table.entries[i].script, table.entries[i].style);
  }
  for (std::size_t i = 0; i < styles.size(); ++i) {
    for (std::size_t j = i + 1; j < styles.size(); ++j) {
      if (styles[i].second == styles[j].second || !same_look(*styles[i].second, *styles[j].second)) continue;
      const std::string message = std::string(styles[i].first) + " e " + styles[j].first + " sono identici";
      TEST_FAIL_MESSAGE(message.c_str());
    }
  }
}

void test_no_script_is_registered_twice() {
  std::vector<const char*> seen;
  for (std::size_t t = 0; t < game::kObjectFrameTableCount; ++t) {
    const game::ObjectFrameTable& table = game::kObjectFrameTables[t];
    for (std::size_t i = 0; i < *table.count; ++i) {
      for (const char* s : seen) TEST_ASSERT_TRUE_MESSAGE(std::strcmp(s, table.entries[i].script) != 0, s);
      seen.push_back(table.entries[i].script);
    }
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_interact_object_has_a_frame);
  RUN_TEST(test_different_objects_do_not_look_the_same);
  RUN_TEST(test_no_script_is_registered_twice);
  return UNITY_END();
}
