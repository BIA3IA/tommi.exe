// Punto di ingresso del simulatore: SDL gira nel thread principale,
// setup()/loop() di main.cpp girano in un secondo thread, come sulla scheda.

#include <LovyanGFX.hpp>

void setup();
void loop();

namespace {

int run_game(bool* running) {
  setup();
  while (*running) loop();
  return 0;
}

}  // namespace

int main(int, char**) { return lgfx::Panel_sdl::main(run_game); }
