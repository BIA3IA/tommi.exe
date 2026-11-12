#include <unity.h>

#include <string>

#include "engine/image.h"
#include "game/companion_room.h"
#include "../support/story_harness.h"

using namespace harness;

namespace {

void expect_drawing(const Frame& pixels, const gen::img::Image& image, int x, int y) {
  int mismatches = 0;
  for (int sy = 0; sy < image.height; ++sy) {
    for (int sx = 0; sx < image.width; ++sx) {
      const uint8_t index = image.pixels[sy * image.width + sx];
      if (index && pixels[(y + sy) * engine::Canvas::kWidth + x + sx] != image.palette[index]) {
        ++mismatches;
      }
    }
  }
  TEST_ASSERT_EQUAL_MESSAGE(0, mismatches, "gli occhi o l'umore coprono il disegno del ricordo");
}

class Memories : public game::CompanionRoom {
 public:
  using CompanionRoom::CompanionRoom;
  std::string said;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override {
    said += text;
    said += '\n';
  }
};

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_memory_drawings_are_unobscured_and_eyes_return_after_dismissal() {
  engine::GameState state;
  game::StoryRoom story(scenes, state, synth);
  game::CompanionRoom companion(scenes, state, synth, story);
  state.flags[static_cast<std::size_t>(gen::story::Flag::F_kuromi_kept)] = true;
  scenes.start(&companion);
  for (int i = 0; i < 60; ++i) tick();
  const Frame eyes = capture(companion);

  TEST_ASSERT_TRUE(companion.run("companion_memories"));
  tick();
  TEST_ASSERT_TRUE(companion.dialog().is_open());
  snapshot(companion, "companion_cat_notes");
  expect_drawing(capture(companion), gen::img::images_pink_cat_notes, 128, 40);

  tick(platform::BTN_B);
  tick(platform::BTN_A);
  tick();
  TEST_ASSERT_TRUE(companion.dialog().is_open());
  snapshot(companion, "companion_kuromi_note");
  expect_drawing(capture(companion), gen::img::images_pink_kuromi_note, 176, 32);

  TEST_ASSERT_GREATER_OR_EQUAL(0, play(companion, nullptr, 0));
  for (int i = 0; i < 12; ++i) tick();  // il muso torna giù dal posto che lasciava al riquadro
  const Frame dismissed = capture(companion);
  TEST_ASSERT_TRUE(eyes == dismissed);
}

void test_companion_remembers_all_four_memory_fragments() {
  engine::GameState state;
  game::StoryRoom story(scenes, state, synth);
  Memories companion(scenes, state, synth, story);
  scenes.start(&companion);
  TEST_ASSERT_TRUE(companion.run("companion_memories_fragments"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(companion, nullptr, 0));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, companion.said.find("NOME, TEMPO, VICINO, VERITÀ"));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_memory_drawings_are_unobscured_and_eyes_return_after_dismissal);
  RUN_TEST(test_companion_remembers_all_four_memory_fragments);
  return UNITY_END();
}
