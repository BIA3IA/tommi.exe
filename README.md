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

Durante l'avventura, **MENU** apre la pausa anche mentre parli o scegli una risposta.
La storia resta ferma finché non scegli **RIPRENDI** o premi di nuovo MENU.
**OGGETTI** mostra i post-it, Kuromi, il segnalibro e il biglietto già raccolti;
A apre un oggetto, B torna indietro. **AUDIO** attiva o spegne i suoni e salva la
preferenza, condivisa con il companion e conservata anche con **RIGIOCA**.
Il prologo, il finale e le scene del nome/compleanno mantengono i propri controlli;
nel companion MENU apre il menu del gatto.

Le stanze hanno tre brevi musiche originali in loop, modificabili in
`assets/audio/music/*.mus`. Il finale mantiene il silenzio previsto dalla storia.
Il LED è viola quando parla Bia e rosso durante la rivelazione dell'Osservatore;
nel simulatore compare come un quadratino colorato in alto a destra.
