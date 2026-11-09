#include "script_vm.h"

#include <cstring>

namespace engine {

namespace {

int16_t signed_word(uint16_t word) {
  return static_cast<int16_t>(static_cast<int32_t>(word) - ((word & 0x8000) ? 65536 : 0));
}

bool compare(uint8_t left, uint16_t comparison, uint16_t right) {
  switch (comparison) {
    case 0: return left == right;
    case 1: return left != right;
    case 2: return left < right;
    case 3: return left <= right;
    case 4: return left > right;
    case 5: return left >= right;
  }
  return false;
}

}  // namespace

ScriptProgram ScriptProgram::generated() {
  using namespace gen::story;
  return {kCode, kCodeSize, kStrings, kStringCount, kLabels, kLabelCount,
          kSpeakers, kSpeakerCount, kItems, kItemCount, kFlagCount, kCounterCount};
}

ScriptVM::ScriptVM(const ScriptProgram& program, GameState& state, ScriptHost& host)
    : program_(program), state_(state), host_(host) {}

void ScriptVM::stop() {
  running_ = false;
  pending_ = Pending::None;
  depth_ = 0;
}

bool ScriptVM::fail(const char* message) {
  stop();
  host_.error(message, instruction_);
  return false;
}

bool ScriptVM::start(int offset) {
  stop();
  instruction_ = static_cast<uint16_t>(offset);
  if (offset < 0 || offset > 65535) return fail("Offset fuori intervallo");
  if (program_.code_size > 65535 || (program_.code_size && !program_.code) ||
      program_.flag_count > GameState::kFlagCapacity ||
      program_.counter_count > GameState::kCounterCapacity) {
    return fail("Programma non valido");
  }
  if (!target(static_cast<uint16_t>(offset))) return false;
  pc_ = static_cast<std::size_t>(offset);
  running_ = pc_ < program_.code_size;
  return true;
}

bool ScriptVM::start(const char* label_name) {
  stop();
  instruction_ = 0;
  if (label_name && program_.labels) {
    for (std::size_t i = 0; i < program_.label_count; ++i) {
      const auto& label = program_.labels[i];
      if (label.name && std::strcmp(label.name, label_name) == 0) return start(label.offset);
    }
  }
  return fail("Etichetta sconosciuta");
}

bool ScriptVM::require(std::size_t words) {
  return (pc_ <= program_.code_size && words <= program_.code_size - pc_) ||
         fail("Istruzione troncata");
}

bool ScriptVM::target(uint16_t offset) {
  return offset <= program_.code_size || fail("Salto fuori programma");
}

bool ScriptVM::flag(uint16_t id) {
  return id < program_.flag_count || fail("Flag fuori intervallo");
}

bool ScriptVM::counter(uint16_t id) {
  return id < program_.counter_count || fail("Contatore fuori intervallo");
}

bool ScriptVM::string(uint16_t id, const char*& value) {
  value = nullptr;
  if (id == gen::story::kNone) return true;
  if (!program_.strings || id >= program_.string_count || !program_.strings[id]) {
    return fail("Stringa fuori intervallo");
  }
  value = program_.strings[id];
  return true;
}

void ScriptVM::open_choice() {
  if (!require(1)) return;
  const uint16_t count = program_.code[pc_++];
  if (count < 2 || count > kMaxChoices) {
    fail("Numero di scelte non valido");
    return;
  }
  if (!require(4 * count)) return;
  choice_count_ = 0;
  for (uint16_t i = 0; i < count; ++i) {
    const uint16_t* args = program_.code + pc_;
    pc_ += 4;
    const char* text;
    if (!string(args[0], text) || !target(args[1])) return;
    if (args[2] > 2 || (args[2] == 0 && args[3] != gen::story::kNone)) {
      fail("Condizione di scelta non valida");
      return;
    }
    if (args[2] && !flag(args[3])) return;
    const bool enabled = args[2] == 0 || state_.flags[args[3]] == (args[2] == 1);
    if (enabled) {
      choices_[choice_count_] = {text, i};
      choice_targets_[choice_count_++] = args[1];
    }
  }
  if (choice_count_ == 0) {
    fail("Nessuna scelta abilitata");
    return;
  }
  pending_ = Pending::Choice;
  host_.choice(choices_, choice_count_);
}

void ScriptVM::tick() {
  if (!running_) return;
  if (pending_ != Pending::None) {
    if (!host_.action_done()) return;
    if (pending_ == Pending::Choice) {
      const uint16_t result = host_.choice_result();
      uint16_t i = 0;
      while (i < choice_count_ && choices_[i].original_index != result) ++i;
      if (i == choice_count_) {
        fail("Risultato di scelta non valido");
        return;
      }
      pc_ = choice_targets_[i];
    }
    pending_ = Pending::None;
  }

  for (std::size_t executed = 0; executed < kInstructionsPerTick; ++executed) {
    if (pc_ == program_.code_size) {
      stop();
      return;
    }
    instruction_ = static_cast<uint16_t>(pc_);
    if (!require(1)) return;
    const uint16_t opcode = program_.code[pc_++];
    // Operandi di ogni opcode, nell'ordine di gen::story::Op (CHOICE li legge da sé).
    static constexpr uint8_t kOperands[] = {
        0, 3, 0, 1, 1, 1, 1, 3, 4, 1, 1, 0, 0, 1, 1,
        2, 2, 3, 2, 1, 1, 3, 0, 1, 1, 3, 1, 0, 1, 2};
    static_assert(sizeof(kOperands) == static_cast<std::size_t>(gen::story::Op::WALK_TO) + 1,
                  "un opcode nuovo in storyc.py va aggiunto anche qui");
    if (opcode == 0 || opcode >= sizeof(kOperands)) {
      fail("Opcode sconosciuto");
      return;
    }
    if (!require(kOperands[opcode])) return;
    const uint16_t* args = program_.code + pc_;
    pc_ += kOperands[opcode];
    const char* first = nullptr;
    const char* second = nullptr;
    using gen::story::Op;
    switch (static_cast<Op>(opcode)) {
      case Op::DIALOGUE: {
        const ScriptSpeaker* speaker = nullptr;
        if (args[0] != gen::story::kNone) {
          if (!program_.speakers || args[0] >= program_.speaker_count) {
            fail("Speaker fuori intervallo");
            return;
          }
          const auto& source = program_.speakers[args[0]];
          speaker_.name = source.name;
          if (!string(source.portrait, speaker_.portrait) || !string(source.voice, speaker_.voice)) return;
          speaker_.speed = source.speed;
          speaker_.asterisk = source.asterisk;
          speaker_.show_name = source.show_name;
          speaker_.led = source.led;
          speaker = &speaker_;
        }
        if (!string(args[1], first) || !string(args[2], second)) return;
        pending_ = Pending::Action;
        host_.dialogue(speaker, first, second);
        break;
      }
      case Op::CHOICE:
        open_choice();
        return;
      case Op::SET:
      case Op::CLEAR:
        if (!flag(args[0])) return;
        state_.flags[args[0]] = static_cast<Op>(opcode) == Op::SET;
        break;
      case Op::INC:
      case Op::RESET:
        if (!counter(args[0])) return;
        if (static_cast<Op>(opcode) == Op::RESET) state_.counters[args[0]] = 0;
        else if (state_.counters[args[0]] < 255) ++state_.counters[args[0]];
        break;
      case Op::IF_FLAG:
        if (!flag(args[0]) || !target(args[2])) return;
        if (args[1] > 1) { fail("Valore booleano non valido"); return; }
        if (state_.flags[args[0]] == (args[1] != 0)) pc_ = args[2];
        break;
      case Op::IF_COUNTER:
        if (!counter(args[0]) || !target(args[3])) return;
        if (args[1] > 5 || args[2] > 255) { fail("Confronto non valido"); return; }
        if (compare(state_.counters[args[0]], args[1], args[2])) pc_ = args[3];
        break;
      case Op::GOTO:
      case Op::CALL:
        if (!target(args[0])) return;
        if (static_cast<Op>(opcode) == Op::CALL) {
          if (depth_ == kStackDepth) { fail("Stack chiamate esaurito"); return; }
          stack_[depth_++] = static_cast<uint16_t>(pc_);
        }
        pc_ = args[0];
        break;
      case Op::RETURN:
        if (depth_) pc_ = stack_[--depth_];
        else stop();
        break;
      case Op::END:
        stop();
        break;
      case Op::WAIT:
        pending_ = Pending::Action;
        host_.wait(args[0]);
        break;
      case Op::FADE:
        if (args[0] > 1) { fail("Dissolvenza non valida"); return; }
        pending_ = Pending::Action;
        host_.fade(args[0] != 0);
        break;
      case Op::ROOM:
      case Op::MOVE_TO:
      case Op::WALK_TO:
        if (!string(args[0], first) || !string(args[1], second)) return;
        pending_ = Pending::Action;
        if (static_cast<Op>(opcode) == Op::ROOM) host_.room(first, second);
        else if (static_cast<Op>(opcode) == Op::MOVE_TO) host_.move_to(first, second);
        else host_.walk_to(first, second);
        break;
      case Op::MOVE_BY:
        if (!string(args[0], first)) return;
        pending_ = Pending::Action;
        host_.move_by(first, signed_word(args[1]), signed_word(args[2]));
        break;
      case Op::FACE:
        if (!string(args[0], first)) return;
        if (args[1] > 3) { fail("Direzione non valida"); return; }
        host_.face(first, args[1]);
        break;
      case Op::SHOW_ACTOR:
      case Op::HIDE_ACTOR:
        if (!string(args[0], first)) return;
        if (static_cast<Op>(opcode) == Op::SHOW_ACTOR) host_.show_actor(first);
        else host_.hide_actor(first);
        break;
      case Op::SHOW_IMAGE:
        if (!string(args[0], first)) return;
        host_.show_image(first, signed_word(args[1]), signed_word(args[2]));
        break;
      case Op::HIDE_IMAGE:
        host_.hide_image();
        break;
      case Op::MUSIC:
      case Op::SFX:
        if (!string(args[0], first)) return;
        if (static_cast<Op>(opcode) == Op::MUSIC) host_.music(first);
        else host_.sfx(first);
        break;
      case Op::LED:
        if (args[0] > 255 || args[1] > 255 || args[2] > 255) {
          fail("Colore LED non valido");
          return;
        }
        host_.led(args[0], args[1], args[2]);
        break;
      case Op::GIVE: {
        if (!program_.items || args[0] >= program_.item_count) {
          fail("Oggetto fuori intervallo");
          return;
        }
        const auto& item = program_.items[args[0]];
        if (!flag(item.flag) || !string(item.image, first) || !string(item.display_name, second)) return;
        state_.flags[item.flag] = true;
        host_.give(item.name, first, second);
        break;
      }
      case Op::CHECKPOINT:
        host_.checkpoint();
        break;
      case Op::SPECIAL:
        if (!string(args[0], first)) return;
        pending_ = Pending::Action;
        host_.special(first);
        break;
    }
    if (!running_ || pending_ != Pending::None) return;
  }
}

}  // namespace engine
