// SDL vuole il thread principale, quindi setup()/loop() girano in un thread a parte.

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
