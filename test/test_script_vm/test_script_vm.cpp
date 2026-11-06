#include <unity.h>

#include <cstring>
#include <type_traits>

#include "engine/script_vm.h"

using engine::GameState;
using engine::ScriptProgram;
using engine::ScriptVM;
using gen::story::Op;

namespace {

constexpr uint16_t op(Op value) { return static_cast<uint16_t>(value); }
constexpr uint16_t none = gen::story::kNone;
const char* const strings[] = {"ciao", "smile", "cat", "voice", "HUB", "entry", "drawing", "SMALL CAT"};

struct Call {
  Op opcode;
  const char* first = nullptr;
  const char* second = nullptr;
  const char* third = nullptr;
  int x = 0;
  int y = 0;
  int z = 0;
};

class FakeHost : public engine::ScriptHost {
 public:
  Call calls[64] = {};
  unsigned count = 0;
  bool done = false;
  mutable unsigned polls = 0;
  uint16_t selected = 0;
  unsigned errors = 0;
  uint16_t error_offset = 0;
  const char* message = nullptr;
  engine::ScriptChoice options[4] = {};
  uint16_t option_count = 0;
  engine::ScriptSpeaker speaker = {};
  bool narration = false;

  void record(Call call, bool blocking = false) {
    TEST_ASSERT_LESS_THAN_UINT32(64, count);
    calls[count++] = call;
    if (blocking) done = false;
  }

  void dialogue(const engine::ScriptSpeaker* who, const char* expression, const char* text) override {
    narration = who == nullptr;
    if (who) speaker = *who;
    record({Op::DIALOGUE, expression, text}, true);
  }
  void choice(const engine::ScriptChoice* choices, uint16_t size) override {
    option_count = size;
    for (uint16_t i = 0; i < size; ++i) options[i] = choices[i];
    record({Op::CHOICE}, true);
  }
  void wait(uint16_t ms) override { record({Op::WAIT, nullptr, nullptr, nullptr, ms}, true); }
  void fade(bool fade_in) override { record({Op::FADE, nullptr, nullptr, nullptr, fade_in}, true); }
  void room(const char* room, const char* spawn) override { record({Op::ROOM, room, spawn}, true); }
  void move_to(const char* actor, const char* spawn) override { record({Op::MOVE_TO, actor, spawn}, true); }
  void walk_to(const char* actor, const char* spawn) override { record({Op::WALK_TO, actor, spawn}, true); }
  void move_by(const char* actor, int16_t dx, int16_t dy) override {
    record({Op::MOVE_BY, actor, nullptr, nullptr, dx, dy}, true);
  }
  void face(const char* actor, uint16_t direction) override {
    record({Op::FACE, actor, nullptr, nullptr, direction});
  }
  void show_actor(const char* actor) override { record({Op::SHOW_ACTOR, actor}); }
  void hide_actor(const char* actor) override { record({Op::HIDE_ACTOR, actor}); }
  void show_image(const char* image, int16_t x, int16_t y) override {
    record({Op::SHOW_IMAGE, image, nullptr, nullptr, x, y});
  }
  void hide_image() override { record({Op::HIDE_IMAGE}); }
  void music(const char* music) override { record({Op::MUSIC, music}); }
  void sfx(const char* sound) override { record({Op::SFX, sound}); }
  void led(uint8_t r, uint8_t g, uint8_t b) override { record({Op::LED, nullptr, nullptr, nullptr, r, g, b}); }
  void give(const char* item, const char* image, const char* name) override {
    record({Op::GIVE, item, image, name});
  }
  void checkpoint() override { record({Op::CHECKPOINT}); }
  void special(const char* scene) override { record({Op::SPECIAL, scene}, true); }
  bool action_done() const override { ++polls; return done; }
  uint16_t choice_result() const override { return selected; }
  void error(const char* text, uint16_t offset) override {
    ++errors;
    message = text;
    error_offset = offset;
  }
};

GameState state;
FakeHost host;

template <std::size_t N>
ScriptProgram program(const uint16_t (&code)[N]) {
  ScriptProgram result;
  result.code = code;
  result.code_size = N;
  result.strings = strings;
  result.string_count = sizeof(strings) / sizeof(strings[0]);
  result.flag_count = 1;
  result.counter_count = 1;
  return result;
}

void start(ScriptVM& vm) { TEST_ASSERT_TRUE(vm.start(0)); }

void assert_error(const uint16_t* code, std::size_t size) {
  ScriptProgram input;
  input.code = code;
  input.code_size = size;
  input.flag_count = 1;
  input.counter_count = 1;
  ScriptVM vm(input, state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(1, host.errors);
  TEST_ASSERT_NOT_NULL(host.message);
  vm.tick();
  TEST_ASSERT_EQUAL_UINT32(1, host.errors);
}

}  // namespace

void setUp() { state = GameState{}; host = FakeHost{}; }
void tearDown() {}

void test_state_is_zero_initialized_and_copyable() {
  static_assert(std::is_trivially_copyable<GameState>::value, "GameState deve essere copiabile");
  TEST_ASSERT_FALSE(state.flags[0]);
  TEST_ASSERT_EQUAL_UINT8(0, state.counters[0]);
  TEST_ASSERT_EQUAL_STRING("", state.cat_name);
  TEST_ASSERT_EQUAL_UINT32(11, sizeof(state.cat_name));
  std::strcpy(state.cat_name, "Tommi");
  GameState copy = state;
  TEST_ASSERT_EQUAL_STRING("Tommi", copy.cat_name);
}

void test_dialogue_blocks_and_is_emitted_once() {
  const uint16_t code[] = {op(Op::DIALOGUE), none, none, 0, op(Op::SET), 0, op(Op::END)};
  ScriptVM vm(program(code), state, host);
  start(vm);
  TEST_ASSERT_TRUE(vm.running());
  vm.tick();
  TEST_ASSERT_TRUE(host.narration);
  TEST_ASSERT_NULL(host.calls[0].first);
  TEST_ASSERT_EQUAL_STRING("ciao", host.calls[0].second);
  TEST_ASSERT_EQUAL_UINT32(0, host.polls);
  for (int i = 0; i < 3; ++i) vm.tick();
  TEST_ASSERT_EQUAL_UINT32(1, host.count);
  TEST_ASSERT_FALSE(state.flags[0]);
  TEST_ASSERT_TRUE(vm.running());
  host.done = true;
  vm.tick();
  TEST_ASSERT_TRUE(state.flags[0]);
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(0, host.errors);
}

void test_dialogue_resolves_speaker_assets_and_settings() {
  const uint16_t code[] = {op(Op::DIALOGUE), 0, 1, 0, op(Op::END)};
  const gen::story::Speaker speakers[] = {{"CAT", 2, 3, 1, 3, true, true, 0x123456}};
  auto input = program(code);
  input.speakers = speakers;
  input.speaker_count = 1;
  ScriptVM vm(input, state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_FALSE(host.narration);
  TEST_ASSERT_EQUAL_STRING("CAT", host.speaker.name);
  TEST_ASSERT_EQUAL_STRING("cat", host.speaker.portrait);
  TEST_ASSERT_EQUAL_STRING("voice", host.speaker.voice);
  TEST_ASSERT_EQUAL_STRING("smile", host.calls[0].first);
  TEST_ASSERT_EQUAL_UINT16(3, host.speaker.speed);
  TEST_ASSERT_TRUE(host.speaker.asterisk);
  TEST_ASSERT_TRUE(host.speaker.show_name);
  TEST_ASSERT_EQUAL_INT32(0x123456, host.speaker.led);
}

void test_choice_filters_both_conditions_and_jumps_by_original_index() {
  const uint16_t code[] = {
      op(Op::CHOICE), 3, 0, 14, 1, 0, 1, 17, 2, 0, 2, 20, 0, none,
      op(Op::SET), 0, op(Op::END), op(Op::CLEAR), 0, op(Op::END), op(Op::INC), 0, op(Op::END)};
  for (int flag = 0; flag < 2; ++flag) {
    for (int last = 0; last < 2; ++last) {
      state = GameState{};
      host = FakeHost{};
      state.flags[0] = flag;
      ScriptVM vm(program(code), state, host);
      start(vm);
      vm.tick();
      TEST_ASSERT_EQUAL_UINT16(2, host.option_count);
      TEST_ASSERT_EQUAL_UINT16(flag ? 0 : 1, host.options[0].original_index);
      TEST_ASSERT_EQUAL_UINT16(2, host.options[1].original_index);
      TEST_ASSERT_EQUAL_STRING(flag ? "ciao" : "smile", host.options[0].text);
      vm.tick();
      TEST_ASSERT_EQUAL_UINT32(1, host.count);
      host.selected = last ? 2 : host.options[0].original_index;
      host.done = true;
      vm.tick();
      TEST_ASSERT_FALSE(vm.running());
      TEST_ASSERT_EQUAL_UINT8(last, state.counters[0]);
      TEST_ASSERT_EQUAL_INT(flag, state.flags[0]);
      TEST_ASSERT_EQUAL_UINT32(0, host.errors);
    }
  }
}

void test_choice_conditions_are_snapshotted_when_opened() {
  const uint16_t code[] = {op(Op::CHOICE), 2, 0, 10, 1, 0, 1, 11, 2, 0, op(Op::END), op(Op::END)};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  state.flags[0] = true;
  host.selected = 1;
  host.done = true;
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(0, host.errors);
}

void test_choice_without_enabled_options_errors() {
  const uint16_t code[] = {op(Op::CHOICE), 2, none, 10, 1, 0, none, 10, 1, 0, op(Op::END)};
  assert_error(code, sizeof(code) / sizeof(code[0]));
  TEST_ASSERT_EQUAL_UINT32(0, host.count);
}

void test_choice_rejects_disabled_and_out_of_range_results() {
  const uint16_t code[] = {op(Op::CHOICE), 2, 0, 10, 1, 0, 1, 10, 2, 0, op(Op::END)};
  const uint16_t results[] = {0, 2, none};
  for (uint16_t result : results) {
    host = FakeHost{};
    ScriptVM vm(program(code), state, host);
    start(vm);
    vm.tick();
    host.selected = result;
    host.done = true;
    vm.tick();
    TEST_ASSERT_FALSE(vm.running());
    TEST_ASSERT_EQUAL_UINT32(1, host.errors);
  }
}

void test_set_clear_increment_saturate_and_reset() {
  const uint16_t code[] = {op(Op::SET), 0, op(Op::INC), 0, op(Op::WAIT), 0,
                           op(Op::CLEAR), 0, op(Op::INC), 0, op(Op::WAIT), 0,
                           op(Op::RESET), 0, op(Op::END)};
  state.counters[0] = 254;
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_TRUE(state.flags[0]);
  TEST_ASSERT_EQUAL_UINT8(255, state.counters[0]);
  host.done = true;
  vm.tick();
  TEST_ASSERT_FALSE(state.flags[0]);
  TEST_ASSERT_EQUAL_UINT8(255, state.counters[0]);
  host.done = true;
  vm.tick();
  TEST_ASSERT_EQUAL_UINT8(0, state.counters[0]);
  TEST_ASSERT_FALSE(vm.running());
}

void test_if_flag_expected_true_and_false() {
  for (uint16_t expected = 0; expected < 2; ++expected) {
    for (int actual = 0; actual < 2; ++actual) {
      const uint16_t code[] = {op(Op::IF_FLAG), 0, expected, 5, op(Op::END), op(Op::INC), 0, op(Op::END)};
      state = GameState{};
      state.flags[0] = actual;
      ScriptVM vm(program(code), state, host);
      start(vm);
      vm.tick();
      TEST_ASSERT_EQUAL_UINT8(actual == expected, state.counters[0]);
      TEST_ASSERT_FALSE(vm.running());
    }
  }
}

void test_every_counter_comparison_with_less_equal_and_greater_values() {
  const bool expected[6][3] = {{false, true, false}, {true, false, true}, {true, false, false},
                              {true, true, false}, {false, false, true}, {false, true, true}};
  for (uint16_t comparison = 0; comparison < 6; ++comparison) {
    for (uint8_t i = 0; i < 3; ++i) {
      const uint16_t code[] = {op(Op::IF_COUNTER), 0, comparison, 128, 6,
                               op(Op::END), op(Op::SET), 0, op(Op::END)};
      state = GameState{};
      state.counters[0] = 127 + i;
      ScriptVM vm(program(code), state, host);
      start(vm);
      vm.tick();
      TEST_ASSERT_EQUAL_INT(expected[comparison][i], state.flags[0]);
      TEST_ASSERT_FALSE(vm.running());
    }
  }
}

void test_goto_and_nested_call_return_resume_after_call() {
  const uint16_t code[] = {op(Op::GOTO), 4, op(Op::RESET), 0, op(Op::CALL), 9, op(Op::INC), 0,
                           op(Op::END), op(Op::CALL), 14, op(Op::INC), 0, op(Op::RETURN),
                           op(Op::INC), 0, op(Op::RETURN)};
  state.counters[0] = 10;
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_EQUAL_UINT8(13, state.counters[0]);
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(0, host.errors);
}

void test_return_without_caller_ends() {
  const uint16_t code[] = {op(Op::RETURN), op(Op::SET), 0};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_FALSE(state.flags[0]);
}

void test_call_stack_overflow_reports_error() {
  const uint16_t code[] = {op(Op::CALL), 0};
  assert_error(code, 2);
}

void test_end_stops_and_restart_discards_the_call_stack() {
  const uint16_t code[] = {op(Op::CALL), 4, op(Op::SET), 0, op(Op::END), op(Op::RETURN)};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_FALSE(state.flags[0]);
  TEST_ASSERT_TRUE(vm.start(uint16_t{5}));
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_FALSE(state.flags[0]);
}

void test_wait_fade_room_and_special_wait_for_host_completion() {
  const uint16_t code[] = {op(Op::WAIT), 65535, op(Op::FADE), 0, op(Op::FADE), 1,
                           op(Op::ROOM), 4, 5, op(Op::SPECIAL), 2, op(Op::END)};
  const Op expected[] = {Op::WAIT, Op::FADE, Op::FADE, Op::ROOM, Op::SPECIAL};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  for (unsigned i = 0; i < 5; ++i) {
    TEST_ASSERT_EQUAL_UINT32(i + 1, host.count);
    TEST_ASSERT_EQUAL_UINT16(op(expected[i]), op(host.calls[i].opcode));
    for (int j = 0; j < 3; ++j) vm.tick();
    TEST_ASSERT_EQUAL_UINT32(i + 1, host.count);
    TEST_ASSERT_TRUE(vm.running());
    host.done = true;
    vm.tick();
  }
  TEST_ASSERT_EQUAL_INT(65535, host.calls[0].x);
  TEST_ASSERT_EQUAL_INT(0, host.calls[1].x);
  TEST_ASSERT_EQUAL_INT(1, host.calls[2].x);
  TEST_ASSERT_EQUAL_STRING("HUB", host.calls[3].first);
  TEST_ASSERT_EQUAL_STRING("entry", host.calls[3].second);
  TEST_ASSERT_EQUAL_STRING("cat", host.calls[4].first);
  TEST_ASSERT_FALSE(vm.running());
}

void test_moves_block_and_decode_signed_offsets() {
  const uint16_t code[] = {op(Op::MOVE_TO), 2, 5, op(Op::MOVE_BY), 2, 0x8000, 0x7FFF, op(Op::END)};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  vm.tick();
  TEST_ASSERT_EQUAL_UINT32(1, host.count);
  TEST_ASSERT_EQUAL_STRING("cat", host.calls[0].first);
  TEST_ASSERT_EQUAL_STRING("entry", host.calls[0].second);
  host.done = true;
  vm.tick();
  vm.tick();
  TEST_ASSERT_EQUAL_UINT32(2, host.count);
  TEST_ASSERT_EQUAL_INT(-32768, host.calls[1].x);
  TEST_ASSERT_EQUAL_INT(32767, host.calls[1].y);
  TEST_ASSERT_TRUE(vm.running());
  host.done = true;
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
}

void test_walk_waits_for_the_host() {
  const uint16_t code[] = {op(Op::WALK_TO), 2, 5, op(Op::END)};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  vm.tick();
  TEST_ASSERT_EQUAL_UINT32(1, host.count);
  TEST_ASSERT_EQUAL(static_cast<int>(Op::WALK_TO), static_cast<int>(host.calls[0].opcode));
  TEST_ASSERT_EQUAL_STRING("cat", host.calls[0].first);
  TEST_ASSERT_EQUAL_STRING("entry", host.calls[0].second);
  TEST_ASSERT_TRUE(vm.running());
  host.done = true;
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
}

void test_immediate_host_effects_resolve_assets_and_give_sets_item_flag() {
  const uint16_t code[] = {
      op(Op::FACE), 2, 3, op(Op::SHOW_ACTOR), 2, op(Op::HIDE_ACTOR), 2,
      op(Op::SHOW_IMAGE), 6, 0xFFFE, 42, op(Op::HIDE_IMAGE),
      op(Op::MUSIC), 3, op(Op::MUSIC), none, op(Op::SFX), 3,
      op(Op::LED), 0, 128, 255, op(Op::GIVE), 0, op(Op::CHECKPOINT), op(Op::END)};
  const gen::story::Item items[] = {{"cat_drawing", 6, 7, 0}};
  auto input = program(code);
  input.items = items;
  input.item_count = 1;
  ScriptVM vm(input, state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  const Op expected[] = {Op::FACE, Op::SHOW_ACTOR, Op::HIDE_ACTOR, Op::SHOW_IMAGE, Op::HIDE_IMAGE,
                         Op::MUSIC, Op::MUSIC, Op::SFX, Op::LED, Op::GIVE, Op::CHECKPOINT};
  TEST_ASSERT_EQUAL_UINT32(11, host.count);
  for (unsigned i = 0; i < host.count; ++i) TEST_ASSERT_EQUAL_UINT16(op(expected[i]), op(host.calls[i].opcode));
  TEST_ASSERT_EQUAL_STRING("cat", host.calls[0].first);
  TEST_ASSERT_EQUAL_INT(3, host.calls[0].x);
  TEST_ASSERT_EQUAL_STRING("drawing", host.calls[3].first);
  TEST_ASSERT_EQUAL_INT(-2, host.calls[3].x);
  TEST_ASSERT_EQUAL_INT(42, host.calls[3].y);
  TEST_ASSERT_EQUAL_STRING("voice", host.calls[5].first);
  TEST_ASSERT_NULL(host.calls[6].first);
  TEST_ASSERT_EQUAL_STRING("voice", host.calls[7].first);
  TEST_ASSERT_EQUAL_INT(0, host.calls[8].x);
  TEST_ASSERT_EQUAL_INT(128, host.calls[8].y);
  TEST_ASSERT_EQUAL_INT(255, host.calls[8].z);
  TEST_ASSERT_EQUAL_STRING("cat_drawing", host.calls[9].first);
  TEST_ASSERT_EQUAL_STRING("drawing", host.calls[9].second);
  TEST_ASSERT_EQUAL_STRING("SMALL CAT", host.calls[9].third);
  TEST_ASSERT_TRUE(state.flags[0]);
  TEST_ASSERT_EQUAL_UINT32(0, host.errors);
}

void test_start_by_label_and_missing_label_error() {
  const uint16_t code[] = {op(Op::END), op(Op::SET), 0, op(Op::END)};
  const gen::story::LabelEntry labels[] = {{"boot", 1}, {"tail", 4}};
  auto input = program(code);
  input.labels = labels;
  input.label_count = 2;
  ScriptVM vm(input, state, host);
  TEST_ASSERT_TRUE(vm.start("boot"));
  vm.tick();
  TEST_ASSERT_TRUE(state.flags[0]);
  TEST_ASSERT_TRUE(vm.start("tail"));
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_FALSE(vm.start("missing"));
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(1, host.errors);
}

void test_empty_generated_program_and_program_end_are_valid() {
  ScriptVM generated(ScriptProgram::generated(), state, host);
  if (gen::story::kCodeSize == 0) {
    start(generated);
    TEST_ASSERT_FALSE(generated.running());
    generated.tick();
    TEST_ASSERT_EQUAL_UINT32(0, host.errors);
  }
  const uint16_t code[] = {op(Op::GOTO), 2};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(0, host.errors);
}

void test_immediate_loop_yields_at_instruction_budget() {
  const uint16_t code[] = {op(Op::INC), 0, op(Op::GOTO), 0};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_TRUE(vm.running());
  TEST_ASSERT_EQUAL_UINT8(ScriptVM::kInstructionsPerTick / 2, state.counters[0]);
  vm.tick();
  TEST_ASSERT_EQUAL_UINT8(255, state.counters[0]);
  TEST_ASSERT_EQUAL_UINT32(0, host.errors);
}

void test_maximum_code_offset_is_an_end_position_not_none() {
  static const uint16_t code[65535] = {op(Op::GOTO), 65535};
  ScriptVM vm(program(code), state, host);
  start(vm);
  vm.tick();
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_TRUE(vm.start(uint16_t{65535}));
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(0, host.errors);
}

void test_invalid_program_storage_is_rejected_at_start() {
  const uint16_t code[] = {op(Op::END)};
  auto input = program(code);
  input.code = nullptr;
  ScriptVM missing_code(input, state, host);
  TEST_ASSERT_FALSE(missing_code.start(uint16_t{0}));
  TEST_ASSERT_FALSE(missing_code.running());
  TEST_ASSERT_EQUAL_UINT32(1, host.errors);
  input.code = code;
  input.flag_count = GameState::kFlagCapacity + 1;
  ScriptVM too_many_flags(input, state, host);
  TEST_ASSERT_FALSE(too_many_flags.start(uint16_t{0}));
  input.flag_count = 1;
  input.counter_count = GameState::kCounterCapacity + 1;
  ScriptVM too_many_counters(input, state, host);
  TEST_ASSERT_FALSE(too_many_counters.start(uint16_t{0}));
  input.counter_count = 1;
  input.code_size = 65536;
  ScriptVM too_large(input, state, host);
  TEST_ASSERT_FALSE(too_large.start(uint16_t{0}));
  TEST_ASSERT_EQUAL_UINT32(4, host.errors);
}

void test_unknown_opcode_reports_its_offset() {
  const uint16_t code[] = {op(Op::SET), 0, 65535};
  assert_error(code, 3);
  TEST_ASSERT_EQUAL_UINT16(2, host.error_offset);
}

void test_truncated_instructions_and_choices_error() {
  const uint16_t fixed[] = {op(Op::DIALOGUE), none, none};
  const uint16_t choice[] = {op(Op::CHOICE), 2, none, 0, 0, none};
  const uint16_t missing_count[] = {op(Op::CHOICE)};
  const uint16_t bad_count[] = {op(Op::CHOICE), 5};
  assert_error(fixed, 3);
  host = FakeHost{};
  assert_error(choice, 6);
  host = FakeHost{};
  assert_error(missing_count, 1);
  host = FakeHost{};
  assert_error(bad_count, 2);
}

void test_out_of_range_start_and_jump_error() {
  const uint16_t code[] = {op(Op::GOTO), 3};
  ScriptVM vm(program(code), state, host);
  TEST_ASSERT_FALSE(vm.start(uint16_t{3}));
  TEST_ASSERT_FALSE(vm.running());
  TEST_ASSERT_EQUAL_UINT32(1, host.errors);
  TEST_ASSERT_FALSE(vm.start(-1));
  TEST_ASSERT_FALSE(vm.start(65536));
  TEST_ASSERT_EQUAL_UINT32(3, host.errors);
  host = FakeHost{};
  assert_error(code, 2);
}

void test_invalid_indices_and_operands_error_before_host_effects() {
  const uint16_t cases[][5] = {
      {op(Op::SET), 1}, {op(Op::INC), 1}, {op(Op::MUSIC), 0}, {op(Op::DIALOGUE), 0, none, none},
      {op(Op::GIVE), 0}, {op(Op::IF_FLAG), 0, 2, 5}, {op(Op::IF_COUNTER), 0, 6, 0, 5},
      {op(Op::IF_COUNTER), 0, 0, 256, 5}, {op(Op::FADE), 2}, {op(Op::LED), 256, 0, 0},
      {op(Op::FACE), none, 4}, {0}};
  for (const auto& code : cases) {
    host = FakeHost{};
    assert_error(code, 5);
    TEST_ASSERT_EQUAL_UINT32(0, host.count);
  }
}

void test_choice_rejects_bad_condition_and_target() {
  const uint16_t cases[][10] = {
      {op(Op::CHOICE), 2, none, 10, 3, 0, none, 10, 0, none},
      {op(Op::CHOICE), 2, none, 10, 0, 0, none, 10, 0, none},
      {op(Op::CHOICE), 2, none, 10, 1, 1, none, 10, 0, none},
      {op(Op::CHOICE), 2, none, 11, 0, none, none, 10, 0, none}};
  for (const auto& code : cases) {
    host = FakeHost{};
    assert_error(code, 10);
    TEST_ASSERT_EQUAL_UINT32(0, host.count);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_state_is_zero_initialized_and_copyable);
  RUN_TEST(test_dialogue_blocks_and_is_emitted_once);
  RUN_TEST(test_dialogue_resolves_speaker_assets_and_settings);
  RUN_TEST(test_choice_filters_both_conditions_and_jumps_by_original_index);
  RUN_TEST(test_choice_conditions_are_snapshotted_when_opened);
  RUN_TEST(test_choice_without_enabled_options_errors);
  RUN_TEST(test_choice_rejects_disabled_and_out_of_range_results);
  RUN_TEST(test_set_clear_increment_saturate_and_reset);
  RUN_TEST(test_if_flag_expected_true_and_false);
  RUN_TEST(test_every_counter_comparison_with_less_equal_and_greater_values);
  RUN_TEST(test_goto_and_nested_call_return_resume_after_call);
  RUN_TEST(test_return_without_caller_ends);
  RUN_TEST(test_call_stack_overflow_reports_error);
  RUN_TEST(test_end_stops_and_restart_discards_the_call_stack);
  RUN_TEST(test_wait_fade_room_and_special_wait_for_host_completion);
  RUN_TEST(test_moves_block_and_decode_signed_offsets);
  RUN_TEST(test_walk_waits_for_the_host);
  RUN_TEST(test_immediate_host_effects_resolve_assets_and_give_sets_item_flag);
  RUN_TEST(test_start_by_label_and_missing_label_error);
  RUN_TEST(test_empty_generated_program_and_program_end_are_valid);
  RUN_TEST(test_immediate_loop_yields_at_instruction_budget);
  RUN_TEST(test_maximum_code_offset_is_an_end_position_not_none);
  RUN_TEST(test_invalid_program_storage_is_rejected_at_start);
  RUN_TEST(test_unknown_opcode_reports_its_offset);
  RUN_TEST(test_truncated_instructions_and_choices_error);
  RUN_TEST(test_out_of_range_start_and_jump_error);
  RUN_TEST(test_invalid_indices_and_operands_error_before_host_effects);
  RUN_TEST(test_choice_rejects_bad_condition_and_target);
  return UNITY_END();
}
