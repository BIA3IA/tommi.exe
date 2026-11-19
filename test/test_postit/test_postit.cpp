#include <unity.h>

#include <array>

#include "game/drawing_scene.h"
#include "game/companion_room.h"
#include "game/postit.h"
#include "engine/save.h"
#include "../support/story_harness.h"

using namespace harness;
using game::Postit;
using game::PostitAlbum;
using Status = PostitAlbum::Status;

namespace {
class Back : public engine::Scene {
 public:
  void update(const engine::Input&) override {}
  void draw(engine::Canvas&) override {}
} back;

void settle() { for (int i = 0; i < 20; ++i) tick(); }
void contact(int x, int y) { fake::set_touch(true, x, y); tick(); }
void release() { fake::set_touch(false); for (int i = 0; i < 3; ++i) tick(); }
// Un tocco breve e fermo: lo stacco arriva in un tick successivo, e da lì il click del rilascio.
void quick(int x, int y) {
  fake::set_touch(true, x, y);
  for (int ms = 0; ms < 40; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
  fake::set_touch(false);
  for (uint32_t ms = 0; ms <= engine::Input::kTouchReleaseMs + 10; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
  tick();
}
// Un dito vero: resta giù un terzo di secondo e il punto letto trema di qualche pixel.
void finger(int x, int y) {
  for (int ms = 0; ms < 330; ++ms) {
    fake::set_touch(true, x + (ms / 7) % 3 * 7 - 7, y + (ms / 11) % 3 * 7 - 7);
    input.poll(++now);
    if (ms % 33 == 32) {
      input.update();
      scenes.update(input);
    }
  }
  release();
}
}

void setUp() {
  input = engine::Input();
  fake::set_touch(false);
  fake::set_buttons(0);
  fake::clear_postits();
  fake::clear_save();
  scenes.start(&back);
}
void tearDown() { scenes.start(&back); }

void test_lines_and_eraser_stay_inside_bitmap() {
  Postit note;
  note.line(0, 0, 95, 95, true);
  for (int i = 0; i < 96; ++i) TEST_ASSERT_TRUE(note.ink(i, i));
  TEST_ASSERT_FALSE(note.ink(-1, 0));
  TEST_ASSERT_FALSE(note.ink(96, 0));
  note.line(48, 48, 48, 48, false);
  TEST_ASSERT_FALSE(note.ink(48, 48));
  TEST_ASSERT_TRUE(note.ink(40, 40));
  note.dot(1000, -1, true);
  note.line(-1000, 0, 1000, 0, true);
  TEST_ASSERT_TRUE(note.ink(95, 0));
}

void test_album_round_trip_delete_and_checkpoint_independence() {
  PostitAlbum album;
  Postit note, loaded;
  TEST_ASSERT_EQUAL(Status::Empty, album.read(0, loaded));
  TEST_ASSERT_FALSE(album.write(0, note));
  note.line(4, 8, 90, 80, true);
  TEST_ASSERT_TRUE(album.write(0, note));
  TEST_ASSERT_EQUAL(Status::Saved, album.read(0, loaded));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(note.pixels.data(), loaded.pixels.data(), Postit::kBytes);
  engine::GameState state;
  engine::SavePoint point;
  TEST_ASSERT_TRUE(engine::save_game(state, point));
  TEST_ASSERT_EQUAL(Status::Saved, album.read(0, loaded));
  TEST_ASSERT_TRUE(album.erase(0));
  TEST_ASSERT_EQUAL(Status::Empty, album.read(0, loaded));
  TEST_ASSERT_TRUE(engine::load_game(state, point));
}

void test_corruption_and_failed_writes_preserve_previous_note() {
  PostitAlbum album;
  Postit note, loaded;
  note.dot(3, 7, true);
  TEST_ASSERT_TRUE(album.write(7, note));
  fake::fail_postit_writes(true);
  TEST_ASSERT_FALSE(album.erase(7));
  note.dot(4, 8, true);
  TEST_ASSERT_FALSE(album.write(7, note));
  TEST_ASSERT_EQUAL(Status::Saved, album.read(7, loaded));
  TEST_ASSERT_FALSE(loaded.ink(4, 8));
  fake::fail_postit_writes(false);
  std::array<uint8_t, 1200> bytes{};
  size_t size = 0;
  TEST_ASSERT_TRUE(platform::postit_read(7, bytes.data(), bytes.size(), size));
  bytes[12] ^= 1;
  TEST_ASSERT_TRUE(platform::postit_write(7, bytes.data(), size));
  TEST_ASSERT_EQUAL(Status::Damaged, album.read(7, loaded));
  TEST_ASSERT_TRUE(platform::postit_write(7, bytes.data(), bytes.size()));
  TEST_ASSERT_EQUAL(Status::Damaged, album.read(7, loaded));
  TEST_ASSERT_TRUE(album.erase(7));
  TEST_ASSERT_EQUAL(Status::Empty, album.read(7, loaded));
  TEST_ASSERT_EQUAL(Status::Error, album.read(8, loaded));
  TEST_ASSERT_FALSE(album.write(-1, note));
}

void test_editor_saves_quest_note_and_returns_to_story() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open_new(&back);
  settle();
  contact(160, 72);
  contact(200, 112);
  release();
  const auto frame = capture(drawing);
  TEST_ASSERT_EQUAL_HEX16(0, frame[72 * 480 + 160]);
  for (int y = 56; y < 240; ++y) {
    for (int x = 144; x < 336; ++x) {
      const uint16_t pixel = frame[y * 480 + x];
      TEST_ASSERT_TRUE(pixel == 0 || pixel == 0x98FC);
    }
  }
  tap(400, 286);
  settle();
  TEST_ASSERT_TRUE(drawing.finished());
  TEST_ASSERT_EQUAL_PTR(&back, scenes.current());
  TEST_ASSERT_TRUE(state.flag(gen::story::Flag::F_postit_drawn));
  TEST_ASSERT_EQUAL(1, state.counter(gen::story::Counter::C_postit_slot));
  Postit note;
  TEST_ASSERT_EQUAL(Status::Saved, PostitAlbum().read(0, note));
  TEST_ASSERT_TRUE(note.ink(8, 12));
  TEST_ASSERT_TRUE(note.ink(28, 32));
  TEST_ASSERT_TRUE(note.ink(18, 22));
}

void test_lifting_pen_does_not_join_strokes() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open_new(&back);
  settle();
  contact(160, 72);
  release();
  contact(300, 200);
  release();
  tap(400, 286);
  settle();
  Postit note;
  TEST_ASSERT_EQUAL(Status::Saved, PostitAlbum().read(0, note));
  TEST_ASSERT_TRUE(note.ink(8, 12));
  TEST_ASSERT_TRUE(note.ink(78, 76));
  TEST_ASSERT_FALSE(note.ink(40, 40));
}

void test_blank_and_failed_save_keep_editor_open() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open_new(&back);
  settle();
  tap(400, 286);
  TEST_ASSERT_FALSE(drawing.finished());
  tap(180, 90);
  fake::fail_postit_writes(true);
  tap(400, 286);
  TEST_ASSERT_FALSE(drawing.finished());
  TEST_ASSERT_FALSE(state.flag(gen::story::Flag::F_postit_drawn));
  fake::fail_postit_writes(false);
  tap(400, 286);
  settle();
  TEST_ASSERT_TRUE(drawing.finished());
}

void test_cancel_dirty_note_requires_confirmation() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open_new(&back);
  settle();
  tap(180, 90);
  tap(400, 18);
  tick(platform::BTN_A);  // NO
  TEST_ASSERT_FALSE(drawing.finished());
  tap(400, 18);
  tick(platform::BTN_RIGHT);
  tick(platform::BTN_A);
  settle();
  TEST_ASSERT_TRUE(drawing.finished());
  TEST_ASSERT_FALSE(state.flag(gen::story::Flag::F_postit_drawn));
  Postit note;
  TEST_ASSERT_EQUAL(Status::Empty, PostitAlbum().read(0, note));
}

void test_discarding_a_new_album_note_closes_the_drawing() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open(&back);
  settle();
  tap(180, 18);  // NUOVO
  tap(180, 90);
  tap(400, 18);
  tick(platform::BTN_RIGHT);
  tick(platform::BTN_A);  // SI
  settle();
  TEST_ASSERT_TRUE(drawing.finished());
  TEST_ASSERT_EQUAL_PTR(&back, scenes.current());
  Postit note;
  TEST_ASSERT_EQUAL(Status::Empty, PostitAlbum().read(0, note));
}

void test_closing_a_clean_album_note_closes_the_drawing() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open(&back);
  settle();
  tap(180, 18);  // NUOVO
  tap(400, 18);
  settle();
  TEST_ASSERT_TRUE(drawing.finished());
  TEST_ASSERT_EQUAL_PTR(&back, scenes.current());
}

void test_pen_is_three_pixels_wide_and_the_eraser_wider() {
  Postit note;
  note.line(10, 20, 30, 20, true);
  TEST_ASSERT_TRUE(note.ink(20, 19));
  TEST_ASSERT_TRUE(note.ink(20, 21));
  TEST_ASSERT_FALSE(note.ink(20, 22));
  note.line(20, 20, 20, 20, false);
  TEST_ASSERT_FALSE(note.ink(18, 19));
  TEST_ASSERT_FALSE(note.ink(22, 21));
  TEST_ASSERT_TRUE(note.ink(24, 20));
}

// Il dito resta giù a lungo e trema: i pulsanti devono prenderlo lo stesso.
void test_finger_presses_eraser_clear_and_yes() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open_new(&back);
  settle();
  contact(160, 72);
  contact(240, 72);
  release();
  finger(176, 20);  // GOMMA
  contact(200, 72);
  release();
  tap(400, 286);
  Postit note;
  TEST_ASSERT_EQUAL(Status::Saved, PostitAlbum().read(0, note));
  TEST_ASSERT_TRUE(note.ink(8, 12));
  TEST_ASSERT_FALSE(note.ink(28, 12));

  game::DrawingScene again(scenes, state);
  again.open(&back);
  settle();
  finger(200, 20);  // NUOVO
  contact(160, 72);
  release();
  finger(288, 20);  // PULISCI
  finger(360, 250);  // SI
  settle();
  finger(408, 288);  // SALVA
  TEST_ASSERT_FALSE(again.finished());
  TEST_ASSERT_EQUAL(Status::Empty, PostitAlbum().read(1, note));
}

// Senza touch: le frecce scelgono il pulsante, A lo preme.
// Il rilascio del tocco su ELIMINA non risponde alla domanda; la risposta sul foglio non disegna.
void test_answers_on_touch_ignore_the_release_and_the_finger_left_on_the_paper() {
  Postit kept;
  kept.dot(10, 10, true);
  TEST_ASSERT_TRUE(PostitAlbum().write(0, kept));
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open(&back);
  settle();
  quick(64, 286);  // ELIMINA
  quick(360, 250);  // SI
  Postit note;
  TEST_ASSERT_EQUAL(Status::Empty, PostitAlbum().read(0, note));

  quick(200, 20);  // NUOVO
  contact(160, 72);
  release();
  quick(288, 20);  // PULISCI
  fake::set_touch(true, 300, 230);  // SI, dove il riquadro copre il foglio
  for (int i = 0; i < 6; ++i) hold(0);
  release();
  quick(408, 288);  // SALVA
  TEST_ASSERT_FALSE(drawing.finished());
  TEST_ASSERT_EQUAL(Status::Empty, PostitAlbum().read(0, note));
}

void test_arrows_choose_the_buttons() {
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open(&back);
  settle();
  tick(platform::BTN_A);  // NUOVO
  contact(160, 72);
  release();
  contact(240, 140);
  release();
  tick(platform::BTN_UP);     // da SALVA a CHIUDI
  tick(platform::BTN_LEFT);   // PULISCI
  tick(platform::BTN_LEFT);   // GOMMA
  tick(platform::BTN_A);
  contact(160, 72);
  release();
  tick(platform::BTN_DOWN);   // SALVA
  snapshot(drawing, "postit_focus");
  tick(platform::BTN_A);
  Postit note;
  TEST_ASSERT_EQUAL(Status::Saved, PostitAlbum().read(0, note));
  TEST_ASSERT_FALSE(note.ink(8, 12));
  TEST_ASSERT_TRUE(note.ink(48, 46));
  TEST_ASSERT_FALSE(drawing.finished());

  tick(platform::BTN_LEFT);   // galleria: da NUOVO a >
  tick(platform::BTN_A);      // foglio 2
  tick(platform::BTN_LEFT);   // <
  tick(platform::BTN_A);      // di nuovo il foglio 1
  tick(platform::BTN_DOWN);   // ELIMINA
  tick(platform::BTN_A);
  tick(platform::BTN_RIGHT);  // SI
  tick(platform::BTN_A);
  TEST_ASSERT_EQUAL(Status::Empty, PostitAlbum().read(0, note));
  tick(platform::BTN_UP);
  tick(platform::BTN_RIGHT);
  tick(platform::BTN_RIGHT);
  tick(platform::BTN_RIGHT);  // CHIUDI
  tick(platform::BTN_A);
  settle();
  TEST_ASSERT_TRUE(drawing.finished());
}

void test_gallery_full_never_overwrites_and_delete_asks_first() {
  PostitAlbum album;
  Postit note;
  note.dot(10, 10, true);
  for (int i = 0; i < PostitAlbum::kSlots; ++i) TEST_ASSERT_TRUE(album.write(i, note));
  engine::GameState state;
  game::DrawingScene drawing(scenes, state);
  drawing.open(&back);
  settle();
  tap(180, 18);  // NUOVO, album pieno
  tap(180, 90);
  tap(400, 286);
  Postit loaded;
  TEST_ASSERT_EQUAL(Status::Saved, album.read(0, loaded));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(note.pixels.data(), loaded.pixels.data(), Postit::kBytes);
  tap(64, 286);
  tick(platform::BTN_A);  // NO
  TEST_ASSERT_EQUAL(Status::Saved, album.read(0, loaded));
  tap(64, 286);
  tick(platform::BTN_RIGHT);
  tick(platform::BTN_A);
  TEST_ASSERT_EQUAL(Status::Empty, album.read(0, loaded));
}

void test_optional_quest_can_be_postponed_and_gifted() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  const int later = 1;
  TEST_ASSERT_TRUE(room.run("postit_quest"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &later, 1));
  TEST_ASSERT_FALSE(state.flag(gen::story::Flag::F_postit_given));
  Postit note;
  note.dot(5, 5, true);
  TEST_ASSERT_TRUE(PostitAlbum().write(0, note));
  state.counters[static_cast<int>(gen::story::Counter::C_postit_slot)] = 1;
  game::DrawingScene drawing(scenes, state);
  room.set_drawing_scene(&drawing);
  TEST_ASSERT_TRUE(room.run("postit_quest"));
  for (int i = 0; i < 600 && (room.script_running() || scenes.transitioning()); ++i) {
    if (scenes.current() == &drawing) tick(platform::BTN_A);
    else if (room.dialog().is_open()) tick(room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    else if (room.choice_menu().is_open()) tick(platform::BTN_A);
    else tick();
  }
  TEST_ASSERT_FALSE(room.script_running());
  TEST_ASSERT_EQUAL_PTR(&room, scenes.current());
  TEST_ASSERT_TRUE(state.flag(gen::story::Flag::F_postit_given));
  engine::GameState saved;
  engine::SavePoint point;
  TEST_ASSERT_TRUE(engine::load_game(saved, point));
  TEST_ASSERT_TRUE(saved.flag(gen::story::Flag::F_postit_given));
}

void test_album_returns_to_pause_without_opening_again() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  game::DrawingScene drawing(scenes, state);
  room.set_drawing_scene(&drawing);
  room.start_in("HUB", "start");
  scenes.start(&room);
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(room.paused());
  for (int i = 0; i < 4; ++i) tick(platform::BTN_DOWN);
  tick(platform::BTN_A);
  settle();
  TEST_ASSERT_EQUAL_PTR(&drawing, scenes.current());
  tap(400, 18);
  settle();
  TEST_ASSERT_EQUAL_PTR(&room, scenes.current());
  TEST_ASSERT_TRUE(room.paused());
  tick();
  TEST_ASSERT_EQUAL_PTR(&room, scenes.current());
  tick(platform::BTN_B);
  TEST_ASSERT_FALSE(room.paused());
}

void test_companion_album_returns_to_cat_and_keeps_drawings() {
  engine::GameState state;
  game::StoryRoom story(scenes, state, synth);
  game::CompanionRoom cat(scenes, state, synth, story);
  game::DrawingScene drawing(scenes, state);
  cat.set_drawing_scene(&drawing);
  Postit note;
  note.dot(12, 24, true);
  TEST_ASSERT_TRUE(PostitAlbum().write(0, note));
  scenes.start(&cat);
  TEST_ASSERT_TRUE(cat.run("companion_drawings"));
  settle();
  TEST_ASSERT_EQUAL_PTR(&drawing, scenes.current());
  tap(400, 18);
  settle();
  TEST_ASSERT_EQUAL_PTR(&cat, scenes.current());
  TEST_ASSERT_FALSE(cat.script_running());
  Postit loaded;
  TEST_ASSERT_EQUAL(Status::Saved, PostitAlbum().read(0, loaded));
  TEST_ASSERT_TRUE(loaded.ink(12, 24));
}

void test_screen_corner_does_not_act_as_menu_or_back() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  const int x = room.player().x(), y = room.player().y();
  tap(460, 14);
  TEST_ASSERT_FALSE(room.paused());
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(room.paused());
  tap(460, 50);
  TEST_ASSERT_TRUE(room.paused());
  tick(platform::BTN_B);
  TEST_ASSERT_FALSE(room.paused());
  TEST_ASSERT_EQUAL(x, room.player().x());
  TEST_ASSERT_EQUAL(y, room.player().y());
}

void test_deleted_note_cannot_be_given_from_an_already_open_choice() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  Postit note;
  note.dot(5, 5, true);
  TEST_ASSERT_TRUE(PostitAlbum().write(0, note));
  state.counters[static_cast<int>(gen::story::Counter::C_postit_slot)] = 1;
  TEST_ASSERT_TRUE(room.run("postit_quest"));
  for (int i = 0; i < 100 && !room.choice_menu().is_open(); ++i)
    tick(room.dialog().is_open() ? (room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B) : 0);
  TEST_ASSERT_TRUE(room.choice_menu().is_open());
  TEST_ASSERT_TRUE(PostitAlbum().erase(0));
  const int give = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &give, 1));
  TEST_ASSERT_FALSE(state.flag(gen::story::Flag::F_postit_given));
  TEST_ASSERT_FALSE(state.flag(gen::story::Flag::F_postit_drawn));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_lines_and_eraser_stay_inside_bitmap);
  RUN_TEST(test_album_round_trip_delete_and_checkpoint_independence);
  RUN_TEST(test_corruption_and_failed_writes_preserve_previous_note);
  RUN_TEST(test_editor_saves_quest_note_and_returns_to_story);
  RUN_TEST(test_lifting_pen_does_not_join_strokes);
  RUN_TEST(test_blank_and_failed_save_keep_editor_open);
  RUN_TEST(test_cancel_dirty_note_requires_confirmation);
  RUN_TEST(test_discarding_a_new_album_note_closes_the_drawing);
  RUN_TEST(test_closing_a_clean_album_note_closes_the_drawing);
  RUN_TEST(test_pen_is_three_pixels_wide_and_the_eraser_wider);
  RUN_TEST(test_finger_presses_eraser_clear_and_yes);
  RUN_TEST(test_answers_on_touch_ignore_the_release_and_the_finger_left_on_the_paper);
  RUN_TEST(test_arrows_choose_the_buttons);
  RUN_TEST(test_gallery_full_never_overwrites_and_delete_asks_first);
  RUN_TEST(test_optional_quest_can_be_postponed_and_gifted);
  RUN_TEST(test_album_returns_to_pause_without_opening_again);
  RUN_TEST(test_companion_album_returns_to_cat_and_keeps_drawings);
  RUN_TEST(test_screen_corner_does_not_act_as_menu_or_back);
  RUN_TEST(test_deleted_note_cannot_be_given_from_an_already_open_choice);
  return UNITY_END();
}
