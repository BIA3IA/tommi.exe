// SDL vuole il thread principale, quindi setup()/loop() girano in un thread a parte.

#include <LovyanGFX.hpp>

void setup();
void loop();

namespace platform {
int g_argc = 0;
char** g_argv = nullptr;
}  // namespace platform

namespace {

int run_game(bool* running) {
  setup();
  while (*running) loop();
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  platform::g_argc = argc;
  platform::g_argv = argv;
  return lgfx::Panel_sdl::main(run_game);
}
