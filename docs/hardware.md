# Hardware e firmware

La console usa una scheda E32R40T con ESP32-WROOM-32E, display ST7796 da 4"
a 480×320, touch resistivo XPT2046, speaker e sette tasti. Il firmware è
configurato per 4 MB di flash senza PSRAM e partizione applicativa
`huge_app.csv`.

Scocca, minuteria, connettori e montaggio sono descritti nel
[README della scocca](../hardware/case/README.md). I pin qui sotto corrispondono
all'implementazione in
[`platform_esp32.cpp`](../src/platform/esp32/platform_esp32.cpp).

## Tasti

Ogni switch chiude il GPIO verso GND: premuto significa livello basso.
I primi sei ingressi usano il pull-up interno. MENU su IO35 richiede una
resistenza esterna da 10 kΩ verso 3,3 V, anche per il risveglio dal deep sleep.

| Tasto | GPIO | Presa sulla scheda |
|---|---|---|
| SU | 25 | I2C, SCL |
| GIÙ | 32 | I2C, SDA |
| SINISTRA | 23 | SPI, MOSI |
| DESTRA | 19 | SPI, MISO |
| A | 18 | SPI, SCK |
| B | 21 | SPI, CS |
| MENU | 35 | IO35/IO39 |

La microSD non viene usata, perché condivide i pin dei tasti. Le risorse del
gioco sono compilate nella flash. Schema dei collegamenti e disposizione dei
connettori sono nella sezione
[Cablaggio](../hardware/case/README.md#cablaggio).

## Periferiche integrate

| Funzione | GPIO nel firmware |
|---|---|
| SPI display e touch | SCLK 14, MOSI 13, MISO 12 |
| Display | CS 15, DC 2, retroilluminazione 27 |
| Touch | CS 33, IRQ 36 |
| Audio | DAC 26, amplificatore abilitato da IO4 basso |
| LED RGB | 22, 16, 17, mantenuti alti per lasciarlo spento |
| Lettura batteria | 34 |

Il display usa `setRotation(1)`. Il touch condivide il bus SPI e il firmware
specchia la coordinata X rispetto al display. I limiti grezzi sono 0–4095:
la calibrazione va verificata sulla scheda utilizzata.

L'audio è mono a 11025 Hz tramite DAC e I2S. L'amplificatore viene abilitato
quando c'è suono e spento dopo lo svuotamento dei buffer silenziosi.
Il LED posteriore resta spento; l'indicatore dei dialoghi è visibile soltanto
nel simulatore.

## Caricare il firmware

Collegare la scheda al PC con un cavo USB dati e individuare la porta:

```sh
pio device list
```

Dalla radice del progetto, sostituendo `/dev/ttyUSB0` con la porta rilevata:

```sh
pio run -e esp32 -t upload --upload-port /dev/ttyUSB0
pio device monitor -e esp32 --port /dev/ttyUSB0
```

La seriale usa 115200 baud. Il profilo `esp32` legge i tasti cablati.
Il salvataggio risiede in NVS, nel namespace `tommi`, chiave `save`.

### Comandi USB senza tasti cablati

Il profilo `esp32_usb` esclude la lettura dei GPIO dei tasti e riceve i comandi
via seriale. Il gioco continua a girare sul display della scheda.

```sh
pio run -e esp32_usb -t upload --upload-port /dev/ttyUSB0
python3 tools/usb_controls.py /dev/ttyUSB0
```

Lo strumento è per Linux, usa Python con Tkinter e permette anche di cliccare
i pulsanti della finestra. Con una sola porta USB seriale l'argomento si può
omettere. Frecce o WASD muovono, Z/Spazio vale A, X/Backspace vale B,
Invio/Esc vale MENU e Ctrl+Q chiude la finestra.

Chiudere la finestra dei comandi prima di aprire il monitor seriale o caricare
un firmware: usa la porta in esclusiva. Perdendo la connessione, il firmware
rilascia i tasti entro 250 ms; la finestra tenta di riconnettersi sulla stessa
porta. Per tornare ai tasti fisici, caricare il profilo `esp32`.

## Sonno e caricatore

Il sonno automatico del companion abbassa la retroilluminazione dopo dieci
minuti senza interazioni e si interrompe con un tasto o un tocco. Se il firmware
rileva il caricatore, il companion resta sveglio.

La rilevazione del caricatore è stimata dalla tensione della batteria su IO34,
assumendo un partitore 1:2. Considera la batteria in carica a partire da
4150 mV o con un aumento di almeno 60 mV rispetto al minimo degli ultimi
campioni. Rapporto del partitore e soglie richiedono verifica sull'hardware;
non è una lettura diretta dello stato del caricabatterie.

`DEEP SLEEP` nei menu, dopo conferma, spegne schermo e audio e addormenta
l'ESP32. Per il risveglio occorre tenere premuto il MENU fisico su IO35 per
tre secondi. Anche con il profilo `esp32_usb` il risveglio usa questo pin:
i comandi seriali non svegliano la scheda. Dopo il risveglio il gioco riparte
dall'ultimo checkpoint.
