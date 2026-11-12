#include <unity.h>

#include <cstring>

#include "engine/save.h"
#include "../support/story_harness.h"

using namespace harness;

namespace {

int id_of(const gen::story::StateName* names, size_t count, const char* name) {
  for (size_t i = 0; i < count; ++i) {
    if (std::strcmp(names[i].name, name) == 0) return names[i].id;
  }
  TEST_FAIL_MESSAGE(name);
  return -1;
}

int flag_id(const char* name) { return id_of(gen::story::kFlagNames, gen::story::kFlagCount, name); }
int counter_id(const char* name) { return id_of(gen::story::kCounterNames, gen::story::kCounterCount, name); }

uint32_t crc32(const uint8_t* data, size_t size) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < size; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

}  // namespace

void setUp() { fake::clear_save(); }
void tearDown() {}

void test_round_trip_keeps_flags_counters_name_and_place() {
  engine::GameState state;
  state.flags[flag_id("memory_1")] = true;
  state.flags[flag_id("kiss_2")] = true;
  state.counters[counter_id("cat_pets")] = 7;
  std::strcpy(state.cat_name, "Pixel");
  engine::SavePoint where;
  std::strcpy(where.room, "LIBRARY");
  std::strcpy(where.spawn, "from_hub");
  TEST_ASSERT_TRUE(engine::save_game(state, where));

  engine::GameState loaded;
  engine::SavePoint at;
  TEST_ASSERT_TRUE(engine::load_game(loaded, at));
  TEST_ASSERT_TRUE(loaded.flags[flag_id("memory_1")]);
  TEST_ASSERT_TRUE(loaded.flags[flag_id("kiss_2")]);
  TEST_ASSERT_FALSE(loaded.flags[flag_id("memory_2")]);
  TEST_ASSERT_EQUAL(7, loaded.counters[counter_id("cat_pets")]);
  TEST_ASSERT_EQUAL_STRING("Pixel", loaded.cat_name);
  TEST_ASSERT_EQUAL_STRING("LIBRARY", at.room);
  TEST_ASSERT_EQUAL_STRING("from_hub", at.spawn);
}

void test_no_save_and_damaged_save_leave_state_untouched() {
  engine::GameState state;
  state.flags[flag_id("memory_3")] = true;
  state.counters[counter_id("cat_pets")] = 4;
  std::strcpy(state.cat_name, "Pixel");
  engine::SavePoint where;
  std::strcpy(where.room, "AULA");
  std::strcpy(where.spawn, "from_hub");
  auto untouched = [&] {
    TEST_ASSERT_TRUE(state.flags[flag_id("memory_3")]);
    TEST_ASSERT_FALSE(state.flags[flag_id("memory_1")]);
    TEST_ASSERT_EQUAL(4, state.counters[counter_id("cat_pets")]);
    TEST_ASSERT_EQUAL_STRING("Pixel", state.cat_name);
    TEST_ASSERT_EQUAL_STRING("AULA", where.room);
    TEST_ASSERT_EQUAL_STRING("from_hub", where.spawn);
  };
  TEST_ASSERT_FALSE(engine::load_game(state, where));
  untouched();

  engine::GameState saved;
  saved.flags[flag_id("memory_1")] = true;
  engine::SavePoint hub;
  std::strcpy(hub.room, "HUB");
  std::strcpy(hub.spawn, "start");
  TEST_ASSERT_TRUE(engine::save_game(saved, hub));
  size_t size;
  uint8_t* bytes = fake::save_bytes(size);
  bytes[6] ^= 0x40;  // un bit cambiato a metà: il CRC non torna più
  TEST_ASSERT_FALSE(engine::load_game(state, where));
  untouched();
}

void test_unknown_names_from_an_older_story_are_ignored() {
  // Salvataggio scritto a mano con un flag che la storia attuale non ha più.
  uint8_t buf[128];
  size_t n = 0;
  auto put = [&](uint8_t b) { buf[n++] = b; };
  auto text = [&](const char* s) {
    put(static_cast<uint8_t>(std::strlen(s)));
    for (const char* c = s; *c; ++c) put(static_cast<uint8_t>(*c));
  };
  for (char c : {'T', 'M', 'S', '1'}) put(static_cast<uint8_t>(c));
  text("HUB");
  text("start");
  text("");
  put(2);
  text("flag_che_non_esiste_piu");
  text("memory_1");
  put(1);
  text("contatore_vecchio");
  put(3);
  const uint32_t crc = crc32(buf, n);
  for (int i = 0; i < 4; ++i) put(static_cast<uint8_t>(crc >> (8 * i)));
  TEST_ASSERT_TRUE(platform::save_write(buf, n));

  engine::GameState state;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(state, where));
  TEST_ASSERT_TRUE(state.flags[flag_id("memory_1")]);
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);
}

void test_entering_a_room_saves_but_the_prologue_dark_does_not() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  engine::SavePoint where;
  TEST_ASSERT_FALSE(engine::load_game(state, where));

  room.start_in("HUB", "start");
  engine::GameState loaded;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);
  TEST_ASSERT_EQUAL_STRING("start", where.spawn);
}

void test_state_at_room_change_survives_a_restart() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  state.flags[flag_id("kiss_1")] = true;
  state.counters[counter_id("library_errors")] = 3;
  room.start_in("LIBRARY", "from_hub");

  engine::GameState restarted;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restarted, where));
  TEST_ASSERT_TRUE(restarted.flags[flag_id("kiss_1")]);
  TEST_ASSERT_EQUAL(3, restarted.counters[counter_id("library_errors")]);
  TEST_ASSERT_EQUAL_STRING("LIBRARY", where.room);
}

void test_all_optional_progress_fits_and_survives_a_save() {
  engine::GameState state;
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) state.flags[gen::story::kFlagNames[i].id] = true;
  for (std::size_t i = 0; i < gen::story::kCounterCount; ++i) {
    const auto& count = gen::story::kCounterNames[i];
    state.counters[count.id] = count.id % 254 + 1;
  }
  std::strcpy(state.cat_name, "MicioNero9");
  engine::SavePoint where;
  std::strcpy(where.room, "OBSERVER");
  std::strcpy(where.spawn, "from_hub");
  TEST_ASSERT_TRUE(engine::save_game(state, where));

  engine::GameState loaded;
  engine::SavePoint at;
  TEST_ASSERT_TRUE(engine::load_game(loaded, at));
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    const auto& flag = gen::story::kFlagNames[i];
    TEST_ASSERT_TRUE_MESSAGE(loaded.flags[flag.id], flag.name);
  }
  for (std::size_t i = 0; i < gen::story::kCounterCount; ++i) {
    const auto& count = gen::story::kCounterNames[i];
    TEST_ASSERT_EQUAL_MESSAGE(state.counters[count.id], loaded.counters[count.id], count.name);
  }
  TEST_ASSERT_EQUAL_STRING(state.cat_name, loaded.cat_name);
  TEST_ASSERT_EQUAL_STRING(where.room, at.room);
  TEST_ASSERT_EQUAL_STRING(where.spawn, at.spawn);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_round_trip_keeps_flags_counters_name_and_place);
  RUN_TEST(test_no_save_and_damaged_save_leave_state_untouched);
  RUN_TEST(test_unknown_names_from_an_older_story_are_ignored);
  RUN_TEST(test_entering_a_room_saves_but_the_prologue_dark_does_not);
  RUN_TEST(test_state_at_room_change_survives_a_restart);
  RUN_TEST(test_all_optional_progress_fits_and_survives_a_save);
  return UNITY_END();
}
