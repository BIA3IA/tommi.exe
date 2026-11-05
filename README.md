<img src="assets/icon.svg" width="64" height="64" alt="">

# TOMMI.exe

Mini console ESP32 con un'avventura pixel art. Piano: [`docs/PIANO.md`](docs/PIANO.md) · Storia: [`docs/STORIA.md`](docs/STORIA.md)

## Avvio

```sh
pio run -e native -t exec     # simulatore PC (serve SDL2)
pio run -e esp32 -t upload    # scheda ESP32-32E 4" via USB
pio device monitor -e esp32   # log seriale della scheda
```

Tasti nel simulatore: frecce = D-pad, Z/Spazio = A, X/Backspace = B, Invio/Esc = MENU, Ctrl+1…6 = zoom della finestra.
