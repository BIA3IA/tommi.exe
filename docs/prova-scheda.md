# Prova sulla scheda senza tasti

La modalità `esp32_usb` riceve i sette comandi dalla tastiera del PC via seriale.
Il gioco gira sul display della scheda; sul PC si apre soltanto una finestra di
comando. In questa modalità gli ingressi GPIO dei tasti vengono esclusi, compreso
IO35 che senza resistenza esterna resterebbe flottante.

## Collegamento e caricamento

La porta USB-C della E32R40T serve sia per l'alimentazione sia per caricare i
programmi, secondo la [documentazione del produttore](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display).
Per il collegamento al PC occorre un cavo che trasporti anche dati.

Con un cavo C → C, se la scheda resta spenta, girare di 180° il connettore sul
lato della scheda. Nello [schema pubblicato](https://www.lcdwiki.com/res/E32R40T/4.0inch_ESP32-32E_E32R40T_E32N40T_Schematic.pdf)
CC1 è lasciato aperto e solo CC2 ha la resistenza da 5,1 kΩ verso massa, quindi
l'alimentazione dipende dal verso del connettore. Succede davvero: alla prima
prova la scheda si è accesa solo dopo averlo girato.

1. Collegare la scheda direttamente a una porta USB del PC.
2. Controllare la porta seriale:

   ```sh
   pio device list
   ```

   La scheda usa un convertitore CH340 (`1a86:7523`); di solito compare come
   `/dev/ttyUSB0`, con percorso stabile `/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0`.

3. Caricare la versione senza tasti, usando la porta effettivamente rilevata:

   ```sh
   pio run -e esp32_usb -t upload --upload-port /dev/ttyUSB0
   ```

4. Terminato il caricamento, aprire i comandi dal terminale nella radice del progetto:

   ```sh
   python3 tools/usb_controls.py /dev/ttyUSB0
   ```

Se è presente una sola porta USB seriale, si può omettere l'argomento. Lo strumento
è per Linux e usa solo Python e Tkinter, senza pacchetti aggiuntivi. Anche i
pulsanti della finestra rispondono al mouse.

| Tastiera PC | Comando sulla scheda |
| --- | --- |
| Frecce o WASD | Movimento / selezione |
| Z o Spazio | A, conferma / interagisci |
| X o Backspace | B |
| Invio o Esc | MENU |
| Ctrl+Q | Chiude la finestra dei comandi |

La finestra deve avere il fuoco per leggere la tastiera. Passando a un'altra
finestra i comandi vengono rilasciati. Se il collegamento si interrompe, il
firmware azzera i tasti entro 250 ms; anche un tocco breve viene conservato per
superare il debounce durante un fotogramma lento.

Se si scollega e ricollega l'USB, la finestra attende la scheda e tenta di
riconnettersi ogni secondo sulla stessa porta. I tasti tenuti prima dello
scollegamento vengono rilasciati: dopo la riconnessione occorre premerli di nuovo.

Chiudere il programma dei comandi prima di ricaricare il firmware o aprire un
monitor seriale: la porta viene occupata in esclusiva. La versione normale per
i tasti cablati resta `pio run -e esp32 -t upload --upload-port PORTA`.

## Cosa è già stato provato sulla scheda

Prove del 9 novembre 2026, profilo `esp32_usb`:

- caricamento con verifica degli hash (chip ESP32-D0WD-V3, rev. 3.1) e avvio
  confermato dal log seriale; al primo avvio `save NOT_FOUND` è normale;
- schermata `tommi.exe / premi A`, inizio del prologo e comandi dalla finestra PC;
- altoparlante e amplificatore: tre bip sia con il DAC diretto su GPIO26 sia con
  lo stesso driver I2S del gioco (test temporaneo, non rimasto sulla scheda);
- salvataggio in NVS: dopo aver spento l'audio dal menu, la NVS contiene il
  checkpoint con `audio_muted=true` e i progressi precedenti.

Il LED RGB posteriore resta spento per scelta: i tre GPIO sono alti e non usano
PWM; le spie degli enigmi sono disegnate sullo schermo.

Ancora da verificare sulla scheda: l'audio del gioco durante la partita,
la calibrazione del touch, la leggibilità degli indizi, gli FPS e la
riconnessione dopo uno scollegamento fisico ripetuto.
