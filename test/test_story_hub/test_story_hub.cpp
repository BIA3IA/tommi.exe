#include <unity.h>

#include <initializer_list>
#include <string>
#include <vector>

#include "../support/story_harness.h"

using namespace harness;

namespace {

// Tiene le battute invece di mostrarle nel box: così si vede quale variante è partita.
class Transcript : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  std::string said;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override {
    said += text;
    said += '\n';
  }
};

void set_all(engine::GameState& state, std::initializer_list<const char*> names) {
  for (const char* name : names) set(state, name);
}

void expect(const std::string& said, const char* text) {
  if (said.find(text) == std::string::npos) {
    std::string message = "manca \"" + std::string(text) + "\" in:\n" + said;
    TEST_FAIL_MESSAGE(message.c_str());
  }
}

void expect_not(const std::string& said, const char* text) {
  if (said.find(text) != std::string::npos) {
    std::string message = "non doveva esserci \"" + std::string(text) + "\" in:\n" + said;
    TEST_FAIL_MESSAGE(message.c_str());
  }
}

void enter(Transcript& room, const char* spawn) {
  TEST_ASSERT_TRUE(room.start_in("HUB", spawn));
  scenes.start(&room);
}

// Gioca lo script fino in fondo; restituisce le battute dall'ultimo said.clear().
std::string finish(Transcript& room, std::initializer_list<int> answers) {
  std::vector<int> picks(answers);
  TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(0, play(room, picks.data(), static_cast<int>(picks.size())),
                                       "lo script non è finito: una scelta gira in tondo?");
  return room.said;
}

std::string talk(Transcript& room, const char* label, std::initializer_list<int> answers = {}) {
  room.said.clear();
  TEST_ASSERT_TRUE(room.run(label));
  return finish(room, answers);
}

// Lascia camminare la stanza senza tasti finché un trigger non avvia uno script.
bool trigger_fires(Transcript& room) {
  room.said.clear();
  for (int t = 0; t < 30; ++t) {
    tick();
    if (room.script_running() || !room.said.empty()) return true;
  }
  return false;
}

std::string press_a(Transcript& room, int x, int y, engine::Facing facing, std::initializer_list<int> answers = {}) {
  room.player().place(x, y);
  room.player().face(facing);
  room.said.clear();
  tick(platform::BTN_A);
  return finish(room, answers);
}

}  // namespace

void setUp() { input = engine::Input(); }
void tearDown() {}

void test_arrival_plays_once() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  TEST_ASSERT_TRUE_MESSAGE(trigger_fires(room), "il trigger d'arrivo non è scattato");
  expect(finish(room, {}), "Benvenuto nella Stanza di Mezzo.");
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_arrival"));

  TEST_ASSERT_EQUAL_STRING("", talk(room, "hub_arrival").c_str());

  Transcript again(scenes, state, synth);
  enter(again, "start");
  TEST_ASSERT_FALSE(trigger_fires(again));
}

void test_bia_first_kiss_accepted() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  const std::string said = talk(room, "bia_hub", {0});
  expect(said, "Ciao amore. Vuoi un bacino?");
  expect(said, "Mwah.");
  expect_not(said, "detective");
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_1"));
}

void test_bia_postponed_kiss_is_offered_again_from_the_menu() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  expect(talk(room, "bia_hub", {1}), "Va bene. Te lo tengo da parte.");
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_1"));

  std::string said = talk(room, "bia_hub", {0, 1});  // BACINO? → NON ORA
  expect(said, "Quello di prima? Te l'avevo tenuto da parte.");
  expect(said, "Va bene. Tanto ti seguo.");
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_1"));

  expect(talk(room, "bia_hub", {0, 0}), "Mwah.");
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_1"));

  // senza bacini in sospeso il primo argomento torna COSA SUCCEDE?; il menu resta aperto fino a CIAO
  said = talk(room, "bia_hub", {0, 2});
  expect(said, "Lo sa.");
  expect(said, "Non ti perdo. Forse.");
  expect_not(said, "tenuto da parte");
}

void test_bia_menu_follows_the_seals() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");
  set_all(state, {"bia_met", "kiss_1", "memory_1"});

  std::string said = talk(room, "bia_hub", {1, 0, 2});
  expect(said, "Ok, supervisore.");
  expect(said, "Io NON sono melodrammatico.");

  set(state, "memory_2");
  said = talk(room, "bia_hub", {0, 0});  // il bacino del disegnino
  expect(said, "Quello del disegnino. Non scade.");
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_2"));

  said = talk(room, "bia_hub", {0, 1, 2});
  expect(said, "Però tu l'hai tenuto.");
  expect(said, "Soprattutto le orecchie.");
}

void test_bia_after_memory_3_offers_the_last_kiss() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");
  set_all(state, {"bia_met", "kiss_1", "kiss_2", "memory_1", "memory_2", "memory_3"});

  // La prima volta dopo le tre memorie Bia dice le battute della porta, anche parlandole direttamente.
  std::string said = talk(room, "bia_hub", {1});
  expect(said, "E comunque... buon compleanno.");
  expect(said, "Era in frigo.");
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_3"));

  said = talk(room, "bia_hub", {1});
  expect(said, "Io direi di aprire quella porta.");
  expect_not(said, "quasi-compleanno");

  said = talk(room, "hub_door", {1, 0});  // PARLA CON BIA → SÌ
  expect(said, "E comunque... buon compleanno.");
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_3"));

  expect_not(talk(room, "bia_hub"), "frigo");
}

void test_talking_to_bia_at_the_door_first_plays_the_first_meeting() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");
  set_all(state, {"memory_1", "memory_2", "memory_3"});

  std::string said = talk(room, "hub_door", {1, 0});  // PARLA CON BIA → SÌ
  expect(said, "Oh, eccoti.");
  expect_not(said, "Quello di prima?");
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_1"));

  said = talk(room, "hub_door", {1});
  expect(said, "E comunque... buon compleanno.");
}

void test_door_text_follows_the_seals() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  expect(talk(room, "hub_door"), "0/4 MEMORIE RIPRISTINATE.");
  set(state, "memory_1");
  expect(talk(room, "hub_door"), "1/4 MEMORIE RIPRISTINATE.");
  set(state, "memory_2");
  expect(talk(room, "hub_door"), "2/4 MEMORIE RIPRISTINATE.");
  set(state, "memory_aula");
  expect(talk(room, "hub_door"), "3/4 MEMORIE RIPRISTINATE.");
  set(state, "memory_3");
  const std::string said = talk(room, "hub_door", {0});  // APRI LA PORTA → special finale
  expect(said, "4/4 MEMORIE RIPRISTINATE.");
  expect(said, "Tutte e quattro.");
  expect_not(said, "TRE MEMORIE RIPRISTINATE.");
  expect(said, "ACCESSO CONSENTITO.");
  expect_not(said, "quasi-compleanno");
}

// Prima riga di ogni battuta cat_pet_line_N di hub.story.
const char* const kPetLines[] = {
    "...Accettabile.", "Sta diventando un'abitudine.", "Va bene. VA BENE. Puoi continuare.",
    "Dietro le orecchie.", "È il frigorifero.", "Hai le mani fredde.", "non cambia niente fra di noi",
    "Ancora una. Poi mi offendo.", "nego tutto", "Come carezza è", "Chiudo gli occhi per concentrarmi.",
    "Bia lo fa meglio.", "Ho un'immagine da mantenere", "Lato sinistro.", "altri cinque secondi",
    "abuso di potere"};
constexpr int kPetLineCount = sizeof(kPetLines) / sizeof(kPetLines[0]);

int pet_line(const std::string& said) {
  int found = -1;
  for (int i = 0; i < kPetLineCount; ++i) {
    if (said.find(kPetLines[i]) != std::string::npos) {
      TEST_ASSERT_EQUAL_MESSAGE(-1, found, said.c_str());
      found = i;
    }
  }
  if (said.find("fusa e sarà colpa TUA") != std::string::npos) {
    TEST_ASSERT_EQUAL_MESSAGE(-1, found, said.c_str());
    found = kPetLineCount;
  }
  TEST_ASSERT_NOT_EQUAL_MESSAGE(-1, found, said.c_str());
  return found;
}

void test_cat_pets_say_varied_lines_and_purr_from_the_tenth() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  bool seen[kPetLineCount + 1] = {};
  int last = -1;
  for (int pet = 1; pet <= 9; ++pet) {
    const int line = pet_line(talk(room, "cat_interact", {1}));
    TEST_ASSERT_LESS_THAN(kPetLineCount, line);
    TEST_ASSERT_FALSE_MESSAGE(seen[line], kPetLines[line]);  // nessuna ripetizione nel mazzo
    seen[line] = true;
    last = line;
    TEST_ASSERT_EQUAL(pet, counter(state, "cat_pets"));
  }
  last = pet_line(talk(room, "cat_interact", {1}));
  TEST_ASSERT_EQUAL(kPetLineCount, last);  // la decima sono sempre le fusa

  for (int pet = 11; pet <= 40; ++pet) {
    const int line = pet_line(talk(room, "cat_interact", {1}));
    TEST_ASSERT_NOT_EQUAL(last, line);
    seen[line] = true;
    last = line;
  }
  for (int i = 0; i <= kPetLineCount; ++i) TEST_ASSERT_TRUE_MESSAGE(seen[i], i < kPetLineCount ? kPetLines[i] : "fusa");
  TEST_ASSERT_EQUAL(40, counter(state, "cat_pets"));
}

// Prima riga di ogni battuta cat_talk_line_N di hub.story.
const char* const kTalkLines[] = {
    "Ho contato le piastrelle.", "Lo specchio mi guarda male.", "La ciotola è vuota.", "Ho fatto un pisolino.",
    "Bia dice che parlo troppo.", "Non sto fissando il vuoto.", "Se stanotte senti correre",
    "stare fermo sei ore", "Il compressore mi guarda.", "Le memorie sono come i calzini.", "Ho fame.",
    "Hai la faccia di uno", "Il mio lavoro qui è fondamentale.", "quella pianta placeholder",
    "quando le porte si aprono"};
constexpr int kTalkLineCount = sizeof(kTalkLines) / sizeof(kTalkLines[0]);

int talk_line(const std::string& said) {
  int found = -1;
  for (int i = 0; i < kTalkLineCount; ++i) {
    if (said.find(kTalkLines[i]) == std::string::npos) continue;
    TEST_ASSERT_EQUAL_MESSAGE(-1, found, said.c_str());
    found = i;
  }
  return found;
}

// La battuta di ogni sigillo esce una volta sola; poi il gatto chiacchiera a caso.
void test_cat_talk_follows_the_seals() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  expect(talk(room, "cat_interact", {0}), "Qui il silenzio mi piace.");
  std::string again = talk(room, "cat_interact", {0});
  expect_not(again, "Qui il silenzio mi piace.");
  TEST_ASSERT_NOT_EQUAL_MESSAGE(-1, talk_line(again), again.c_str());
  set(state, "memory_1");
  expect(talk(room, "cat_interact", {0}), "kind of un complimento");
  again = talk(room, "cat_interact", {0});
  expect_not(again, "kind of un complimento");
  TEST_ASSERT_NOT_EQUAL_MESSAGE(-1, talk_line(again), again.c_str());
  set(state, "memory_2");
  expect(talk(room, "cat_interact", {0}), "scientifico, cartaceo");
  again = talk(room, "cat_interact", {0});
  expect_not(again, "quel disegno");
  TEST_ASSERT_NOT_EQUAL_MESSAGE(-1, talk_line(again), again.c_str());
  set(state, "memory_3");
  expect(talk(room, "cat_interact", {0}), "apri la porta quando sei pronto");
  TEST_ASSERT_EQUAL(0, counter(state, "cat_pets"));
}

// Le chiacchiere a caso escono tutte prima di ripetersi, e mai due volte di fila.
void test_cat_chatter_goes_through_the_whole_deck() {
  engine::GameState state;
  set(state, "heard_cat_talk_0");
  Transcript room(scenes, state, synth);
  enter(room, "start");

  bool seen[kTalkLineCount] = {};
  int last = -1;
  for (int i = 0; i < kTalkLineCount; ++i) {
    const std::string said = talk(room, "cat_interact", {0});
    const int line = talk_line(said);
    TEST_ASSERT_NOT_EQUAL_MESSAGE(-1, line, said.c_str());
    TEST_ASSERT_FALSE_MESSAGE(seen[line], kTalkLines[line]);
    seen[line] = true;
    last = line;
  }
  for (int i = 0; i < 20; ++i) {
    const int line = talk_line(talk(room, "cat_interact", {0}));
    TEST_ASSERT_NOT_EQUAL(-1, line);
    TEST_ASSERT_NOT_EQUAL(last, line);
    last = line;
  }
}

void test_objects_have_a_second_reading() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  expect(talk(room, "hub_cushion"), "È ancora caldo.");
  TEST_ASSERT_EQUAL(1, flag(state, "ex_hub_cushion"));
  expect(talk(room, "hub_cushion"), "della misura di un gatto");
  expect(talk(room, "hub_cushion"), "della misura di un gatto");

  expect(talk(room, "hub_plant"), "PLACEHOLDER_PLANT_02");
  expect(talk(room, "hub_plant"), "Finita come placeholder.");
  TEST_ASSERT_EQUAL(1, flag(state, "ex_hub_plant"));

}

void test_cat_clues_count_once_per_object() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  expect(talk(room, "hub_bowl"), "spazio per un nome");
  expect(talk(room, "hub_bowl"), "qualcuno l'ha lucidata");
  talk(room, "hub_bowl");
  TEST_ASSERT_EQUAL(1, counter(state, "cat_clues"));

  expect(talk(room, "hub_tally"), "Una sembra recente.");
  expect(talk(room, "hub_tally"), "Perdi il conto.");
  TEST_ASSERT_EQUAL(2, counter(state, "cat_clues"));

  talk(room, "hub_cushion");
  TEST_ASSERT_EQUAL(2, counter(state, "cat_clues"));

  set(state, "memory_3");
  expect(talk(room, "hub_tally"), "Nessuna tacca nuova.");
  TEST_ASSERT_EQUAL(2, counter(state, "cat_clues"));
}

void test_tally_read_first_after_memory_3_still_counts() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");
  set(state, "memory_3");

  expect(talk(room, "hub_tally"), "Ho smesso di aggiungerle");
  talk(room, "hub_tally");
  TEST_ASSERT_EQUAL(1, counter(state, "cat_clues"));
}

void test_mirror_and_terminal_follow_the_seals() {
  engine::GameState state;
  Transcript room(scenes, state, synth);
  enter(room, "start");

  expect(talk(room, "hub_mirror"), "STATO: RICONOSCIUTO");
  expect(talk(room, "hub_terminal"), "TROVATO: HOME_PROTOCOL.BAK");
  TEST_ASSERT_EQUAL(0, flag(state, "ex_hub_terminal"));

  set(state, "memory_1");
  expect(talk(room, "hub_mirror"), "orecchie a punta");
  expect(talk(room, "hub_terminal"), "GPU RILEVATE: 1... 2... 3... 4...");
  TEST_ASSERT_EQUAL(1, flag(state, "ex_hub_terminal"));
  expect(talk(room, "hub_terminal"), "CORREZIONE. ERA IL GATTO.");

  set(state, "memory_2");
  expect(talk(room, "hub_mirror"), "31 OTTOBRE");
  expect(talk(room, "hub_mirror"), "FA IL MUSO.");
  set(state, "memory_3");
  expect(talk(room, "hub_mirror"), "ENTITÀ SENZA NOME");
  expect(talk(room, "hub_terminal"), "IN ATTESA: PORTA.");
}

void test_return_1_needs_memory_1_and_plays_once() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  {
    Transcript room(scenes, state, synth);
    enter(room, "from_library");
    TEST_ASSERT_FALSE(trigger_fires(room));
  }

  set(state, "memory_1");
  Transcript room(scenes, state, synth);
  enter(room, "from_library");
  TEST_ASSERT_TRUE(trigger_fires(room));
  const std::string said = finish(room, {3});  // I GUESS
  expect(said, "Te ne accorgeresti lo stesso?");
  expect(said, "Siete contagiosi, voi due.");
  expect(said, "Il terminale sta facendo qualcosa.");
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_return_1"));

  Transcript again(scenes, state, synth);
  enter(again, "from_library");
  trigger_fires(again);
  TEST_ASSERT_EQUAL_STRING("", finish(again, {}).c_str());
}

void test_return_2_shows_the_drawing_once() {
  engine::GameState state;
  set_all(state, {"seen_hub_arrival", "memory_1", "memory_2", "cat_drawing"});
  Transcript room(scenes, state, synth);
  enter(room, "from_station");
  TEST_ASSERT_TRUE(trigger_fires(room));
  const std::string said = finish(room, {0});  // MOSTRALO
  expect(said, "Mi piacciono le orecchie.");
  expect(said, "Nel prologo.");
  TEST_ASSERT_EQUAL(1, flag(state, "showed_drawing"));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_return_2"));
  TEST_ASSERT_EQUAL_STRING("", talk(room, "hub_return_2").c_str());

  engine::GameState later;
  set_all(later, {"memory_1", "memory_2"});
  Transcript other(scenes, later, synth);
  enter(other, "start");
  expect(talk(other, "hub_return_2", {1}), "Come un gatto normale.");
  TEST_ASSERT_EQUAL(0, flag(later, "showed_drawing"));
}

// L'Osservatore è l'ultima memoria: si apre dopo l'aula, non dopo la Stazione.
void test_observer_threshold_needs_the_aula_and_plays_once() {
  engine::GameState state;
  set_all(state, {"seen_hub_arrival", "memory_1", "memory_2"});
  Transcript room(scenes, state, synth);
  enter(room, "start");
  expect(press_a(room, 240, 286, engine::Facing::Down), "Il passaggio in basso è chiuso.");
  TEST_ASSERT_EQUAL(0, flag(state, "seen_observer_threshold"));

  set(state, "memory_aula");
  Transcript open(scenes, state, synth);
  enter(open, "from_observer");
  TEST_ASSERT_TRUE(trigger_fires(open));
  expect(finish(open, {2}), "Sembrava quasi un sì.");
  TEST_ASSERT_EQUAL(1, flag(state, "seen_observer_threshold"));
  TEST_ASSERT_EQUAL_STRING("", talk(open, "observer_threshold").c_str());
}

// Ogni oggetto della mappa risponde da una casella libera, guardandolo come farebbe il giocatore.
void test_map_objects_answer_where_the_player_faces_them() {
  using engine::Facing;
  engine::GameState state;
  set(state, "seen_hub_arrival");
  Transcript room(scenes, state, synth);
  enter(room, "start");
  snapshot(room, "hub_room");

  expect(press_a(room, 240, 80, Facing::Up), "0/4 MEMORIE");
  expect(press_a(room, 400, 80, Facing::Up), "STATO: RICONOSCIUTO");
  expect(press_a(room, 336, 80, Facing::Up), "README.TXT");
  const std::string aula = press_a(room, 176, 88, Facing::Up);
  expect(aula, "Una porta con una targhetta: 21.0.1.");
  expect(aula, "LEZIONE IN CORSO — ELECTRIC SYSTEMS FOR TRANSPORTATION.");
  expect(aula, "Non che la cosa vi abbia mai fermati.");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  const auto* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  expect(press_a(room, bia->x(), bia->y() + 24, Facing::Up, {1}), "Oh, eccoti.");
  expect(press_a(room, 112, 110, Facing::Up), "cuscino rotondo");
  expect(press_a(room, 144, 110, Facing::Up), "Una ciotola vuota.");
  expect(press_a(room, 44, 150, Facing::Left), "Tacche incise nel muro.");
  TEST_ASSERT_EQUAL_STRING("", press_a(room, 436, 115, Facing::Right).c_str());
  expect(press_a(room, 400, 275, Facing::Right), "Una pianta in vaso.");
  expect(press_a(room, 436, 200, Facing::Right), "Il secondo passaggio è chiuso.");
  expect(press_a(room, 270, 250, Facing::Right, {0}), "Qui il silenzio mi piace.");

  // dopo memory_3 il gatto aspetta accanto alla porta e non sta più dove era prima
  set_all(state, {"memory_1", "memory_2", "memory_3"});
  TEST_ASSERT_EQUAL_STRING("", press_a(room, 270, 250, Facing::Right).c_str());
  expect(press_a(room, 280, 120, Facing::Up, {0}), "apri la porta quando sei pronto");
  expect(press_a(room, 240, 80, Facing::Up, {1, 1}), "4/4 MEMORIE RIPRISTINATE.");
  snapshot(room, "hub_room_memory_3");
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_arrival_plays_once);
  RUN_TEST(test_bia_first_kiss_accepted);
  RUN_TEST(test_bia_postponed_kiss_is_offered_again_from_the_menu);
  RUN_TEST(test_bia_menu_follows_the_seals);
  RUN_TEST(test_bia_after_memory_3_offers_the_last_kiss);
  RUN_TEST(test_talking_to_bia_at_the_door_first_plays_the_first_meeting);
  RUN_TEST(test_door_text_follows_the_seals);
  RUN_TEST(test_cat_pets_say_varied_lines_and_purr_from_the_tenth);
  RUN_TEST(test_cat_talk_follows_the_seals);
  RUN_TEST(test_cat_chatter_goes_through_the_whole_deck);
  RUN_TEST(test_objects_have_a_second_reading);
  RUN_TEST(test_cat_clues_count_once_per_object);
  RUN_TEST(test_tally_read_first_after_memory_3_still_counts);
  RUN_TEST(test_mirror_and_terminal_follow_the_seals);
  RUN_TEST(test_return_1_needs_memory_1_and_plays_once);
  RUN_TEST(test_return_2_shows_the_drawing_once);
  RUN_TEST(test_observer_threshold_needs_the_aula_and_plays_once);
  RUN_TEST(test_map_objects_answer_where_the_player_faces_them);
  return UNITY_END();
}
