#include <unity.h>

#include <vector>

#include "../support/frame_style_check.h"
#include "../support/story_harness.h"
#include "game/object_frames.h"

using namespace harness;
using BoxFrame = engine::DialogBox::Frame;

namespace {

class Probe : public game::StoryRoom {
 public:
  using StoryRoom::on_script;
  using StoryRoom::StoryRoom;
};

struct Seen {
  const game::FrameStyle* style;
  BoxFrame frame;
};

// Gioca lo script già avviato e raccoglie le cornici di ogni battuta apparsa.
std::vector<Seen> watch(Probe& room, const char* shot = nullptr) {
  std::vector<Seen> seen;
  bool shot_taken = false;
  for (int t = 0; t < 30 * 120 && room.script_running(); ++t) {
    if (room.dialog().is_open()) {
      const Seen now = {room.dialog().style(), room.dialog().frame()};
      bool known = false;
      for (const Seen& s : seen) known = known || (s.style == now.style && s.frame == now.frame);
      if (!known) seen.push_back(now);
      if (shot && !shot_taken && now.style && room.dialog().page_complete()) {
        snapshot(room, shot);
        shot_taken = true;
      }
      tick(room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else if (room.choice_menu().is_open()) {
      tick(platform::BTN_A);
    } else {
      tick();
    }
  }
  TEST_ASSERT_FALSE_MESSAGE(room.script_running(), "lo script non è finito");
  return seen;
}

bool saw(const std::vector<Seen>& seen, const game::FrameStyle* style, BoxFrame frame) {
  for (const Seen& s : seen) {
    if (s.style == style && s.frame == frame) return true;
  }
  return false;
}

void enter(Probe& room, engine::GameState& state) {
  for (const char* f : {"seen_hub_arrival", "seen_station_arrival", "seen_observer_arrival", "seen_aula_arrival"}) {
    set(state, f);
  }
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  tick();
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_buttons(0);
}
void tearDown() {}

void test_lookup_matches_exact_names_and_prefixes() {
  TEST_ASSERT_NOT_NULL(game::object_frame("hub_tree"));
  TEST_ASSERT_NULL(game::object_frame("hub_tree_again"));
  TEST_ASSERT_NULL(game::object_frame(nullptr));
  const game::FrameStyle* pipe = game::object_frame("observer_pipe_0_1");
  TEST_ASSERT_NOT_NULL(pipe);
  TEST_ASSERT_EQUAL_PTR(pipe, game::object_frame("observer_pipe_3_3"));
  TEST_ASSERT_NULL(game::object_frame("observer_pipes_intro"));
  for (const char* poster : {"station_billboard", "aula_poster", "hub_polinetwork", "library_polinetwork",
                             "observer_polinetwork"}) {
    TEST_ASSERT_EQUAL_PTR_MESSAGE(&game::kPoliNetworkFrame, game::object_frame(poster), poster);
  }
}

// L'albero: due righe di narrazione, poi il gatto e Bia con le loro cornici.
void test_object_narration_uses_the_object_frame_and_characters_keep_theirs() {
  engine::GameState state;
  Probe room(scenes, state, synth);
  enter(room, state);
  const game::FrameStyle* tree = game::object_frame("hub_tree");
  TEST_ASSERT_NOT_NULL(tree);
  room.on_script("hub_tree");
  const auto seen = watch(room, "story_hub_tree");
  TEST_ASSERT_TRUE(saw(seen, tree, BoxFrame::Narrator));
  TEST_ASSERT_TRUE(saw(seen, nullptr, BoxFrame::Cat));
  TEST_ASSERT_TRUE(saw(seen, nullptr, BoxFrame::Bia));
  for (const Seen& s : seen) {
    if (s.style) TEST_ASSERT_EQUAL(static_cast<int>(BoxFrame::Narrator), static_cast<int>(s.frame));
  }

  // Lo stesso script avviato da altro, non dall'oggetto: narrazione come prima.
  TEST_ASSERT_TRUE(room.run("hub_tree_again"));
  const auto again = watch(room);
  TEST_ASSERT_TRUE(saw(again, nullptr, BoxFrame::Narrator));
  for (const Seen& s : again) TEST_ASSERT_NULL(s.style);
}

// "Ti dà una goccia di pioggia": senza oggetto sarebbe la cornice della pioggia.
void test_object_frame_beats_rain_keyword_and_ends_with_the_script() {
  engine::GameState state;
  Probe room(scenes, state, synth);
  enter(room, state);
  const game::FrameStyle* vending = game::object_frame("station_vending");
  TEST_ASSERT_NOT_NULL(vending);
  room.on_script("station_vending");
  const auto seen = watch(room, "story_station_vending");
  TEST_ASSERT_TRUE(saw(seen, vending, BoxFrame::Rain));
  TEST_ASSERT_TRUE(saw(seen, nullptr, BoxFrame::Cat));
  TEST_ASSERT_FALSE(saw(seen, nullptr, BoxFrame::Rain));

  room.on_script("hub_bench");
  const auto bench = watch(room);
  TEST_ASSERT_FALSE(bench.empty());
  for (const Seen& s : bench) TEST_ASSERT_TRUE(s.style != vending);
}

void test_every_object_frame_stays_on_the_perimeter() {
  std::vector<const game::FrameStyle*> checked;
  for (std::size_t t = 0; t < game::kObjectFrameTableCount; ++t) {
    const game::ObjectFrameTable& table = game::kObjectFrameTables[t];
    for (std::size_t i = 0; i < *table.count; ++i) {
      const game::ObjectFrame& entry = table.entries[i];
      TEST_ASSERT_NOT_NULL_MESSAGE(entry.script, table.room);
      TEST_ASSERT_NOT_NULL_MESSAGE(entry.style, entry.script);
      bool done = false;
      for (const auto* style : checked) done = done || style == entry.style;
      if (done) continue;
      checked.push_back(entry.style);
      check_frame_style(*entry.style, entry.script);
      if (std::getenv("TOMMI_FRAMES")) {
        char name[64];
        std::snprintf(name, sizeof(name), "object_frame_%s", entry.script);
        for (char& c : name) c = c == '*' ? 'x' : c;
        snapshot(capture([&](engine::Canvas& canvas) { engine::DialogBox::draw_frame(canvas, 12, *entry.style); }),
                 name);
      }
    }
  }
}

// Ogni testo del copione, detto da ogni voce o da nessuno: mai il rettangolo bianco.
void test_no_story_line_falls_back_to_the_plain_frame() {
  std::vector<engine::ScriptSpeaker> speakers(1, engine::ScriptSpeaker{});
  for (std::size_t i = 0; i < gen::story::kSpeakerCount; ++i) {
    const gen::story::Speaker& source = gen::story::kSpeakers[i];
    engine::ScriptSpeaker speaker = {};
    speaker.name = source.name;
    speaker.voice = source.voice < gen::story::kStringCount ? gen::story::kStrings[source.voice] : nullptr;
    speakers.push_back(speaker);
  }
  int narrated = 0;
  for (std::size_t i = 0; i < gen::story::kStringCount; ++i) {
    const char* text = gen::story::kStrings[i];
    if (!text) continue;
    TEST_ASSERT_TRUE_MESSAGE(game::dialogue_frame(nullptr, text) != BoxFrame::Plain, text);
    narrated += game::dialogue_frame(nullptr, text) == BoxFrame::Narrator;
    for (const auto& speaker : speakers) {
      TEST_ASSERT_TRUE_MESSAGE(game::dialogue_frame(&speaker, text) != BoxFrame::Plain, text);
    }
  }
  TEST_ASSERT_GREATER_THAN(100, narrated);
}

// Senza oggetto, la narrazione ha la penna del narratore: niente bianco sul bordo.
void test_plain_narration_uses_the_narrator_frame() {
  engine::GameState state;
  Probe room(scenes, state, synth);
  enter(room, state);
  TEST_ASSERT_TRUE(room.run("observer_registry_1"));
  for (int t = 0; t < 30 && !room.dialog().is_open(); ++t) tick();
  tick(platform::BTN_B);
  TEST_ASSERT_TRUE(room.dialog().is_open());
  TEST_ASSERT_EQUAL(static_cast<int>(BoxFrame::Narrator), static_cast<int>(room.dialog().frame()));
  TEST_ASSERT_NULL(room.dialog().style());
  const Frame pixels = capture(room);
  snapshot(pixels, "story_narrator_line");
  const int top = engine::DialogBox::box_y(room.player().y() > 200);
  const engine::DialogBox::FrameStyle narrator = engine::DialogBox::frame_style(BoxFrame::Narrator);
  int grey = 0;
  for (int y = top; y < top + engine::DialogBox::kHeight; ++y) {
    for (int x = 12; x < 468; ++x) {
      const uint16_t c = static_cast<uint16_t>((pixels[y * 480 + x] >> 8) | (pixels[y * 480 + x] << 8));
      const bool ring = x < 16 || x >= 464 || y < top + 4 || y >= top + engine::DialogBox::kHeight - 4;
      if (ring) TEST_ASSERT_NOT_EQUAL_HEX16(0xFFFF, c);
      grey += c == narrator.color;
    }
  }
  TEST_ASSERT_GREATER_THAN(200, grey);
}

// Chiude le battute fino alla prossima scelta.
void until_choice(Probe& room) {
  for (int t = 0; t < 30 * 60 && !room.choice_menu().is_open(); ++t) {
    tick(room.dialog().is_open() ? (room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B) : 0);
  }
  TEST_ASSERT_TRUE(room.choice_menu().is_open());
}

// Risponde e chiude lo script, senza seguire dove porta la risposta.
void stop(Probe& room) {
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.run("observer_done"));
  for (int t = 0; t < 600 && (room.script_running() || room.dialog().is_open()); ++t) {
    tick(room.dialog().is_open() ? platform::BTN_A : 0);
  }
  TEST_ASSERT_FALSE(room.choice_menu().is_open());
}

void assert_choice_look(const Probe& room, BoxFrame frame, const game::FrameStyle* style, const char* name) {
  TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(frame), static_cast<int>(room.choice_menu().frame()), name);
  TEST_ASSERT_EQUAL_PTR_MESSAGE(style, room.choice_menu().style(), name);
}

// La scelta veste la cornice di chi ha appena parlato.
void test_choices_take_the_frame_of_the_line_before() {
  engine::GameState state;
  Probe room(scenes, state, synth);
  enter(room, state);

  TEST_ASSERT_TRUE(room.run("bia_clip"));
  until_choice(room);
  assert_choice_look(room, BoxFrame::Cat, nullptr, "dopo il gatto");
  snapshot(room, "story_choice_after_cat");
  tick(platform::BTN_RIGHT);
  tick(platform::BTN_A);

  TEST_ASSERT_TRUE(room.run("observer_registry_1"));
  until_choice(room);
  assert_choice_look(room, BoxFrame::Narrator, nullptr, "dopo la narrazione");
  snapshot(room, "story_choice_after_narration");
  stop(room);

  // Il sottomenu BIA del companion arriva senza battute nuove: resta quello degli occhi.
  TEST_ASSERT_TRUE(room.run("companion_menu"));
  until_choice(room);
  assert_choice_look(room, BoxFrame::Cat, nullptr, "menu del companion");
  tick(platform::BTN_DOWN);
  tick(platform::BTN_A);
  until_choice(room);
  assert_choice_look(room, BoxFrame::Cat, nullptr, "sottomenu BIA");
  stop(room);

  // Il registro dell'osservatore: prima parla lui, poi la narrazione del monitor con la sua cornice.
  set(state, "observer_mana");
  room.on_script("observer_monitors");
  until_choice(room);
  assert_choice_look(room, BoxFrame::Observer, nullptr, "dopo l'osservatore");
  tick(platform::BTN_A);
  until_choice(room);
  assert_choice_look(room, BoxFrame::Narrator, game::object_frame("observer_monitors"), "narrazione del monitor");
  snapshot(room, "story_choice_after_object");
}

// Il menu di un personaggio ha la sua cornice, che prima ci sia una battuta o no.
void test_character_menus_keep_their_frame_every_visit() {
  engine::GameState state;
  Probe room(scenes, state, synth);
  enter(room, state);
  set(state, "bia_met");
  set(state, "bia_following");

  room.on_script("bia_hub");
  until_choice(room);
  assert_choice_look(room, BoxFrame::Bia, nullptr, "Bia senza battute");
  stop(room);

  // Restituire la molletta fa parlare prima anche il gatto.
  set(state, "bia_clip_found");
  room.on_script("bia_hub");
  until_choice(room);
  TEST_ASSERT_EQUAL(1, flag(state, "bia_clip_returned"));
  assert_choice_look(room, BoxFrame::Bia, nullptr, "Bia dopo la molletta");
  stop(room);

  // Lo stesso script avviato a mano, non parlando con lei, resta della narrazione.
  TEST_ASSERT_TRUE(room.run("bia_hub"));
  until_choice(room);
  assert_choice_look(room, BoxFrame::Narrator, nullptr, "senza personaggio");
  stop(room);

  TEST_ASSERT_TRUE(room.start_in("OBSERVER", "from_hub"));
  tick();
  room.on_script("observer_npc");
  until_choice(room);
  assert_choice_look(room, BoxFrame::Observer, nullptr, "osservatore");
  snapshot(room, "story_choice_observer_menu");
  stop(room);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_lookup_matches_exact_names_and_prefixes);
  RUN_TEST(test_object_narration_uses_the_object_frame_and_characters_keep_theirs);
  RUN_TEST(test_object_frame_beats_rain_keyword_and_ends_with_the_script);
  RUN_TEST(test_every_object_frame_stays_on_the_perimeter);
  RUN_TEST(test_no_story_line_falls_back_to_the_plain_frame);
  RUN_TEST(test_plain_narration_uses_the_narrator_frame);
  RUN_TEST(test_choices_take_the_frame_of_the_line_before);
  RUN_TEST(test_character_menus_keep_their_frame_every_visit);
  return UNITY_END();
}
