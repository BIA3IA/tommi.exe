# Touch e post-it

Il touch deve bastare per giocare, senza togliere i tasti. Un tocco breve conferma o interagisce; trascinare o tenere il dito appoggiato fa camminare Tommi verso il punto, rispettando le collisioni. Rilasciare ferma il movimento. Un trascinamento non deve diventare anche un'interazione.

Le scelte si toccano direttamente. Le liste lunghe hanno frecce per scorrere. MENU e indietro restano raggiungibili sullo schermo; titolo, dialoghi e scena finale accettano il tocco. Tastiera del nome e carezze del companion conservano i propri gesti.

## Disegni

Dalla pausa e dal menu del companion si apre DISEGNI. L'album contiene otto post-it, ciascuno con un disegno monocromatico di 96×96 pixel mostrato ingrandito. Carta rosa, tratto nero, gomma, pulizia con conferma. Un foglio vuoto non si salva. Uscire con modifiche chiede conferma. Quando l'album è pieno bisogna eliminare un disegno: niente sostituzioni automatiche.

La galleria permette di sfogliare, aprire ed eliminare i disegni. I salvataggi avvengono solo con SALVA, non durante ogni tratto. Errori di lettura o scrittura rimangono visibili e non vengono presentati come successo. Un record danneggiato non è uno spazio libero.

Una quest facoltativa si aggiunge ai dialoghi di Bia nell'HUB: disegnare un gatto su un post-it e poi regalarle il foglio. Non giudica il disegno e non blocca gli enigmi. Si può rimandare e riprendere. L'editor resta disponibile liberamente nel companion.

## Salvataggi e limiti

L'album usa record separati dal checkpoint, con firma, lunghezza fissa e checksum. PC: file locali scritti tramite temporaneo e rinomina. ESP32: chiavi NVS separate nello spazio già usato dal gioco. La bitmap richiede 1152 byte per foglio; il limite di otto evita di cambiare partizioni o riservare un framebuffer a colori. I vecchi salvataggi della storia restano leggibili. RIGIOCA conserva l'album.

La lettura del contatto fisico serve a separare i tratti; il debounce del touch continua a evitare tocchi duplicati. Il rendering usa Canvas e le fasce esistenti. Nessuna nuova dipendenza.

## Sequenza e verifiche

1. Distinguere click e trascinamento nell'Input. Testare rimbalzi, rilascio, tocchi tra due tick e assenza di click dopo un trascinamento.
2. Collegare movimento, dialoghi e scelte. Testare collisioni, stop al rilascio, hitbox, scorrimento e comandi della pausa.
3. Aggiungere bitmap e archivio. Testare linee, limiti, round trip, record corrotti, cancellazione, album pieno ed errori di scrittura.
4. Aggiungere editor e galleria, poi quest e menu. Testare il percorso disegna/salva/regala, annullamento e conservazione dell'album.
5. Eseguire test Python/C++, build PC ed ESP32 e controllo del diff. La precisione del pennino resistivo e la scrittura NVS con spegnimento richiedono prove fisiche.

La ricerca su altre attività del companion resta separata. Non autorizza nuove funzioni prima della lettura del documento da parte del proprietario.

Verifica dell'implementazione: 223 test Python e 505 test C++ passati, con tre export opzionali saltati. Build PC ed ESP32 riuscite. Restano le prove del touch e della persistenza sulla console fisica.
