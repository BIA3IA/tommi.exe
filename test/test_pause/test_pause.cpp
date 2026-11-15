#include <unity.h>

#include "../support/story_harness.h"
#include "engine/save.h"
#include "generated/audio.h"
#include "game/pause_menu.h"

using namespace harness;

namespace {

struct World {
  engine::GameState state;
  engine::Synth audio;
  game::StoryRoom room{scenes, state, audio};
  World() {
    set(state, "seen_hub_arrival");
    room.start_in("HUB", "start");
    scenes.start(&room);
  }
};

void menu_pick(int target) {
  for (int i = 0; i < target; ++i) tick(platform::BTN_DOWN);
  tick(platform::BTN_A);
}

void sound_is_muted(engine::Synth& audio, bool muted) {
  uint8_t samples[512];
  audio.fill(samples, sizeof(samples));
  TEST_ASSERT_TRUE(audio.play(gen::audio::sfx_kiss));
  audio.fill(samples, sizeof(samples));
  bool heard = false;
  for (uint8_t s : samples) heard |= s != 128;
  TEST_ASSERT_EQUAL(!muted, heard);
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_pause_freezes_movement_and_resume_does_not_leak_input() {
  World w;
  const int x = w.room.player().x();
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(w.room.paused());
  snapshot(w.room, "pause_main");
  for (int i = 0; i < 20; ++i) hold(platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(x, w.room.player().x());
  tick(platform::BTN_A);
  TEST_ASSERT_FALSE(w.room.paused());
  TEST_ASSERT_FALSE(w.room.script_running());
  TEST_ASSERT_EQUAL(x, w.room.player().x());
  fake::set_buttons(platform::BTN_RIGHT);
  for (int ms = 0; ms < 40; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
  TEST_ASSERT_GREATER_THAN(x, w.room.player().x());
}

void test_dialogue_and_choice_resume_at_the_same_point() {
  World w;
  w.room.run("bia_hub");
  for (int i = 0; i < 30 && !w.room.dialog().is_open(); ++i) tick();
  TEST_ASSERT_TRUE(w.room.dialog().is_open());
  TEST_ASSERT_FALSE(w.room.dialog().page_complete());
  tick(platform::BTN_MENU);
  for (int i = 0; i < 200; ++i) tick();
  TEST_ASSERT_FALSE(w.room.dialog().page_complete());
  tick(platform::BTN_B);
  TEST_ASSERT_FALSE(w.room.paused());
  TEST_ASSERT_TRUE(w.room.dialog().is_open());
  for (int i = 0; i < 600 && !w.room.choice_menu().is_open(); ++i) {
    tick(w.room.dialog().is_open() ? (w.room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B) : 0);
  }
  TEST_ASSERT_TRUE(w.room.choice_menu().is_open());
  const int selected = w.room.choice_menu().selected();
  tick(platform::BTN_MENU);
  menu_pick(1);  // inventario vuoto
  tick(platform::BTN_B);
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(w.room.choice_menu().is_open());
  TEST_ASSERT_EQUAL(selected, w.room.choice_menu().selected());
  TEST_ASSERT_EQUAL(0, flag(w.state, "kiss_1"));
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.room, &yes, 1));
  TEST_ASSERT_EQUAL(1, flag(w.state, "kiss_1"));
}

void test_audio_toggle_is_audible_and_restored_from_save() {
  World w;
  sound_is_muted(w.audio, false);
  set(w.state, "memory_1");  // progresso non ancora passato da un checkpoint
  tick(platform::BTN_MENU);
  menu_pick(2);
  TEST_ASSERT_EQUAL(1, flag(w.state, "audio_muted"));
  sound_is_muted(w.audio, true);
  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL(1, flag(loaded, "audio_muted"));
  TEST_ASSERT_EQUAL(0, flag(loaded, "memory_1"));
  TEST_ASSERT_EQUAL(1, flag(w.state, "memory_1"));
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);

  engine::Synth audio;
  game::StoryRoom restarted(scenes, loaded, audio);
  restarted.start_in(where.room, where.spawn);
  scenes.start(&restarted);
  sound_is_muted(audio, true);
  tick(platform::BTN_MENU);
  menu_pick(2);
  sound_is_muted(audio, false);
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL(0, flag(loaded, "audio_muted"));
}

void test_audio_toggle_retries_when_the_audio_queue_is_full() {
  World w;
  uint8_t samples[512];
  w.audio.fill(samples, sizeof(samples));
  for (uint32_t i = 0; i < engine::Synth::kQueueCapacity; ++i) {
    TEST_ASSERT_TRUE(w.audio.play(gen::audio::sfx_kiss));
  }
  tick(platform::BTN_MENU);
  menu_pick(2);
  TEST_ASSERT_EQUAL(1, flag(w.state, "audio_muted"));
  w.audio.fill(samples, sizeof(samples));
  tick();
  sound_is_muted(w.audio, true);
}

void test_inventory_empty_and_collected_drawings() {
  World w;
  tick(platform::BTN_MENU);
  menu_pick(1);
  snapshot(w.room, "pause_empty");
  tick(platform::BTN_A);  // inventario vuoto torna alla pausa
  tick(platform::BTN_A);  // riprendi
  TEST_ASSERT_FALSE(w.room.paused());

  set(w.state, "cat_drawing");
  for (int attempt = 0; attempt < 2; ++attempt) {
    tick(platform::BTN_MENU);
    menu_pick(1);
    tick(platform::BTN_RIGHT);  // con un solo oggetto resta il gatto; con due seleziona Kuromi
    tick(platform::BTN_A);
    snapshot(w.room, attempt == 0 ? "pause_cats" : "pause_kuromi");
    const auto& image = attempt == 0 ? gen::img::images_pink_cat_notes : gen::img::images_pink_kuromi_note;
    LGFX_Sprite band;
    band.setColorDepth(16);
    band.createSprite(engine::Canvas::kWidth, 32);
    engine::Canvas canvas(band, 64);
    w.room.draw(canvas);
    const int x = (engine::Canvas::kWidth - image.width) / 2 + 20;
    TEST_ASSERT_EQUAL_HEX16(image.palette[image.pixels[8 * image.width + 20]], canvas.row(64)[x]);
    tick(platform::BTN_B);  // lista oggetti
    tick(platform::BTN_B);  // pausa
    tick(platform::BTN_MENU);
    TEST_ASSERT_FALSE(w.room.paused());
    set(w.state, "kuromi_kept");
  }
}

void test_deep_sleep_asks_first_and_no_or_b_go_back() {
  World w;
  const int asleep_before = platform::fake::deep_sleeps();
  tick(platform::BTN_MENU);
  menu_pick(3);
  snapshot(w.room, "pause_deep_sleep");
  tick(platform::BTN_A);  // NO è la prima scelta
  TEST_ASSERT_TRUE(w.room.paused());
  menu_pick(3);
  tick(platform::BTN_B);
  TEST_ASSERT_TRUE(w.room.paused());
  TEST_ASSERT_EQUAL(asleep_before, platform::fake::deep_sleeps());
  menu_pick(3);
  tick(platform::BTN_RIGHT);  // NO e DORMI stanno affiancati
  tick(platform::BTN_A);
  TEST_ASSERT_EQUAL(asleep_before + 1, platform::fake::deep_sleeps());
}

// Il menu di pausa ha la sua cornice arancione e viola, anche nella lista degli oggetti che scorre.
void test_pause_menu_has_its_own_frame_and_no_white_border() {
  World w;
  for (const char* item : {"cat_drawing", "kuromi_kept", "library_bookmark", "station_ticket"}) set(w.state, item);
  tick(platform::BTN_MENU);
  for (int page = 0; page < 2; ++page) {
    const Frame pixels = capture(w.room);
    snapshot(pixels, page ? "pause_items_framed" : "pause_main_framed");
    const int top = engine::DialogBox::kBottomY, bottom = top + engine::DialogBox::kHeight;
    int orange = 0, purple = 0;
    for (int y = top; y < bottom; ++y) {
      for (int x = 12; x < 468; ++x) {
        const uint16_t c = static_cast<uint16_t>((pixels[y * 480 + x] >> 8) | (pixels[y * 480 + x] << 8));
        if (x < 16 || x >= 464 || y < top + 4 || y >= bottom - 4) TEST_ASSERT_NOT_EQUAL_HEX16(0xFFFF, c);
        orange += c == engine::DialogBox::kCatOrange;
        purple += c == engine::DialogBox::kCatPurple;
      }
    }
    TEST_ASSERT_GREATER_THAN(300, orange);
    TEST_ASSERT_GREATER_THAN(300, purple);
    menu_pick(1);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_pause_freezes_movement_and_resume_does_not_leak_input);
  RUN_TEST(test_dialogue_and_choice_resume_at_the_same_point);
  RUN_TEST(test_audio_toggle_is_audible_and_restored_from_save);
  RUN_TEST(test_inventory_empty_and_collected_drawings);
  RUN_TEST(test_audio_toggle_retries_when_the_audio_queue_is_full);
  RUN_TEST(test_pause_menu_has_its_own_frame_and_no_white_border);
  RUN_TEST(test_deep_sleep_asks_first_and_no_or_b_go_back);
  return UNITY_END();
}
