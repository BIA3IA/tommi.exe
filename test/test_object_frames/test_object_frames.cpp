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
  TEST_ASSERT_TRUE(saw(seen, tree, BoxFrame::Plain));
  TEST_ASSERT_TRUE(saw(seen, nullptr, BoxFrame::Cat));
  TEST_ASSERT_TRUE(saw(seen, nullptr, BoxFrame::Bia));
  for (const Seen& s : seen) {
    if (s.style) TEST_ASSERT_EQUAL(static_cast<int>(BoxFrame::Plain), static_cast<int>(s.frame));
  }

  // Lo stesso script avviato da altro, non dall'oggetto: narrazione come prima.
  TEST_ASSERT_TRUE(room.run("hub_tree_again"));
  const auto again = watch(room);
  TEST_ASSERT_TRUE(saw(again, nullptr, BoxFrame::Plain));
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

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_lookup_matches_exact_names_and_prefixes);
  RUN_TEST(test_object_narration_uses_the_object_frame_and_characters_keep_theirs);
  RUN_TEST(test_object_frame_beats_rain_keyword_and_ends_with_the_script);
  RUN_TEST(test_every_object_frame_stays_on_the_perimeter);
  return UNITY_END();
}
