#pragma once

#include <cstddef>

#include "game_state.h"

namespace engine {

struct SavePoint {
  char room[24] = {};
  char spawn[24] = {};
};

// Flag e contatori sono salvati per nome: aggiungerne o toglierne nella storia non rovina
// i salvataggi vecchi (i nomi sconosciuti si ignorano, quelli nuovi partono da zero).
bool save_game(const GameState& state, const SavePoint& where);
// false se non c'è un salvataggio o se è rovinato; in quel caso state non viene toccato.
bool load_game(GameState& state, SavePoint& where);

}  // namespace engine
