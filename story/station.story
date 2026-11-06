# Memory II, la stazione sotto la pioggia: STORIA.md §5

@station_arrival
if seen_station_arrival -> station_done
: Pioggia. Una piccola stazione. Tre orologi. Nessuno che aspetta.
: La pioggia cade di traverso, come se fosse in ritardo.
CLOCKKEEPER: Arrivederci!
CLOCKKEEPER: Oh. No. Scusa. Buongiorno.
CLOCKKEEPER: Io comincio sempre dalla fine.
CAT: Questo non spiega niente.
CLOCKKEEPER: Lo spiegherà.
# qui e non alla fine: Bia (visible_if) deve già esserci quando parla dell'IdP
set seen_station_arrival
CLOCKKEEPER: L'orologio si è fermato quando è cambiato il tempo.
CAT: Il meteo non è un problema da orologi.
CLOCKKEEPER: Qui sì.
BIA: Ah, no. Ha parlato troppo poco di IdP.
CAT: Di COSA?
BIA: Autenticazione.
CAT: Ma certo.
BIA: lmao.
end

# Il treno è l'uscita (C04): finita la scena si torna nell'HUB.
@station_exit
if not memory_2 -> station_done
if seen_station_exit -> station_done
set seen_station_exit
special station_train
: Un treno vuoto entra in stazione e apre le porte.
CLOCKKEEPER: Arrivederci!
CLOCKKEEPER: Oh. Stavolta è giusto, in effetti.
CLOCKKEEPER: Finalmente.
CAT: Non sentire troppo la nostra mancanza.
CLOCKKEEPER: L'ho già sentita. Domani.
room HUB from_station
end

@station_weather_terminal
if ex_station_weather_terminal -> station_weather_terminal_again
set ex_station_weather_terminal
SYSTEM: PROTOCOLLO PIOGGIA ATTIVO.
SYSTEM: QUOTA DI DISCUSSIONI SULL'IDP: NON RAGGIUNTA.
CAT: Questa macchina sta malissimo.
end

@station_weather_terminal_again
SYSTEM: SUGGERIMENTO: DIRE "OAUTH" TRE VOLTE.
CAT: No.
CAT: L'ultima volta che qualcuno l'ha fatto, è venuta la grandine.
end

# Il Clockkeeper

@station_clockkeeper
if not seen_station_arrival -> station_arrival

@clockkeeper_menu
choice
  "ORDINA LE SCHEDE" -> station_cards [if not memory_2]
  "GLI OROLOGI?" -> clockkeeper_clocks
  "LA PIOGGIA?" -> clockkeeper_rain
  "ALTRO…" -> clockkeeper_menu_more

@clockkeeper_menu_more
choice
  "LA BIBLIOTECA?" -> clockkeeper_library
  "CIAO" -> clockkeeper_bye

@clockkeeper_clocks
if memory_2 -> clockkeeper_clocks_solved
CLOCKKEEPER: Tre orologi. Uno ricorda, uno dimentica, uno tira a indovinare.
CLOCKKEEPER: Li carico nell'ordine sbagliato.
CLOCKKEEPER: Così restano umili.
goto clockkeeper_menu

@clockkeeper_clocks_solved
CLOCKKEEPER: Grazie per domani.
CLOCKKEEPER: Cioè, per ieri.
CLOCKKEEPER: Cioè, grazie.
goto clockkeeper_menu

@clockkeeper_rain
CLOCKKEEPER: Ha cominciato a piovere dopo che aveva smesso.
CAT: La pioggia non funziona così.
CLOCKKEEPER: Non ancora.
goto clockkeeper_menu

@clockkeeper_library
CLOCKKEEPER: Una biblioteca? Una volta lì ho sentito una porta.
CLOCKKEEPER: Alle 09:12. O la sentirò.
CAT: Ah. Quindi la testimonianza sbagliata è TUA.
CLOCKKEEPER: Preferisco dire "in anticipo".
goto clockkeeper_menu

@clockkeeper_bye
CLOCKKEEPER: Buongiorno!
CLOCKKEEPER: ...Hai capito cosa intendo.
end

# C02: tre scelte di fila, un errore e si ricomincia da capo

@station_cards
clear tmp_b
CLOCKKEEPER: Tre schede. Rimettile in ordine.
: A — IL BADGE. "PRIMA DEL DISEGNO DEL GATTO."
: B — IL DISEGNO DEL GATTO. "DOPO IL BADGE, PRIMA DELLA PIOGGIA."
: C — LA PIOGGIA. "DOPO IL DISEGNO DEL GATTO."
# tmp_a: "almeno 2 errori", per far comparire l'aiuto (STORIA §12)
clear tmp_a
if clock_errors < 2 -> station_cards_first
set tmp_a

@station_cards_first
: Cosa viene prima?

@station_cards_pick_1
choice
  "IL BADGE" -> station_cards_second
  "IL DISEGNO DEL GATTO" -> station_cards_wrong
  "LA PIOGGIA" -> station_cards_wrong
  "CHIEDI AIUTO A BIA" -> station_cards_help_1 [if tmp_a]

@station_cards_help_1
call station_hint
goto station_cards_pick_1

@station_cards_second
: E poi?

@station_cards_pick_2
choice
  "IL BADGE" -> station_cards_wrong
  "IL DISEGNO DEL GATTO" -> station_cards_third
  "LA PIOGGIA" -> station_cards_wrong
  "CHIEDI AIUTO A BIA" -> station_cards_help_2 [if tmp_a]

@station_cards_help_2
call station_hint
goto station_cards_pick_2

@station_cards_third
: E per ultimo?

@station_cards_pick_3
choice
  "IL BADGE" -> station_cards_wrong
  "IL DISEGNO DEL GATTO" -> station_cards_wrong
  "LA PIOGGIA" -> station_cards_right
  "CHIEDI AIUTO A BIA" -> station_cards_help_3 [if tmp_a]

@station_cards_help_3
call station_hint
goto station_cards_pick_3

@station_cards_wrong
inc clock_errors
CLOCKKEEPER: Il tempo non è d'accordo.
CAT: Parti dall'indizio di mezzo.
end

# C02 risolto e C03, il disegnino
@station_cards_right
special station_calm
: Il temporale si attenua. Un orologio riparte.
show image pink_cat_notes 128 40
: Sul tavolino compare un piccolo disegno di gatto.
: È su un post-it rosa. Sotto ce n'è un altro, dello stesso colore.
sfx item
SYSTEM: OGGETTO TROVATO: DUE GATTINI SU POST-IT ROSA.
CAT: Oh.
CAT: ...Ne hai tenuto uno?
CAT: Qualcuno l'ha disegnato per te.
CAT: È solo un pezzo di carta.
CAT: Gli umani tengono cose strane.
BIA: Il primo gatto l'avevo fatto triste.
BIA: Poi ho detto: no dai, perché triste?
BIA: E te ne ho fatto un altro felice.
CAT: Quindi c'è stata una revisione.
BIA: Sì. Su post-it rosa.
CAT: Un formato professionale.
BIA: Poi avevo fatto anche Kuromi.
BIA: Boh, quella non la voglio. È brutta. L'ho lasciata lì.
CAT: "Lì" non è un posto.
CAT: Perché fate gli strani tutti e due per un foglio?
choice
  "TIENILO" -> station_drawing_keep
  "GUARDA MEGLIO" -> station_drawing_look

@station_drawing_look
set saw_heart
: Sul retro c'è un piccolo cuore.

@station_drawing_keep
hide image
set cat_drawing
call station_kiss
: La pioggia smette.
: Il gatto guarda il disegno un secondo più del necessario.
sfx item
set memory_2
: Hai trovato un FRAMMENTO DI MEMORIA: TEMPO.
checkpoint
end

# Bacino opzionale 2: anche dal menu di Bia, se rimandato
@station_kiss
BIA: Hai fatto tutto questo per un disegnino.
BIA: Vieni qua. Bacino?
choice
  "SÌ" -> station_kiss_yes
  "NON ORA" -> station_kiss_later

@station_kiss_yes
set kiss_2
sfx kiss
special bia_heart
BIA: Mwah. Bravo, scemo.
return

@station_kiss_later
BIA: Va bene. Te lo tengo da parte.
return

# Aiuto di Bia a due livelli: il secondo dopo il primo (tmp_b, nella stessa conversazione)
# oppure subito dopo 4 errori
@station_hint
if clock_errors >= 4 -> station_hint_second
if tmp_b -> station_hint_second
set tmp_b
BIA: Forse il disegno sta in mezzo.
BIA: Non lo so. Kind of.
return

@station_hint_second
BIA: Leggi il disegno: "dopo il badge, prima della pioggia".
return

# Bia nella vetrina

@station_bia
clear tmp_b
if bia_met_station -> station_bia_menu
set bia_met_station
CAT: Sei DENTRO la vetrina.
BIA: Sì.
CAT: Con i computer rotti.
BIA: Mi trovo bene.
CAT: Sei in VENDITA?
BIA: No. Sono in esposizione.

# tmp_a: c'è il bacino del disegnino da recuperare
@station_bia_menu
clear tmp_a
if not memory_2 -> station_bia_choice
if kiss_2 -> station_bia_choice
set tmp_a

@station_bia_choice
choice
  "AIUTO" -> station_bia_help
  "I MAC VECCHI?" -> station_bia_macs
  "BACINO?" -> station_bia_kiss [if tmp_a]
  "CIAO" -> station_bia_bye

@station_bia_help
if memory_2 -> station_bia_ticket_help
call station_hint
goto station_bia_menu

@station_bia_ticket_help
if station_ticket -> station_bia_all_done
BIA: Guarda gli orologi.
BIA: Quello che si è fermato.
goto station_bia_menu

@station_bia_all_done
BIA: Hai già fatto. Il disegno è tuo.
goto station_bia_menu

@station_bia_macs
CAT: Funzionano?
BIA: Kind of.
CAT: Si ACCENDONO?
BIA: Non chiedere.
CAT: Quindi è un no.
BIA: È un "non chiedere".
goto station_bia_menu

@station_bia_kiss
call station_kiss
end

@station_bia_bye
BIA: Mi piace la pioggia qui.
BIA: È finta, quindi non bagna.
end

# Oggetti

@station_clock_left
: Questo orologio va all'indietro. Con educazione.
CAT: Esibizionista.
end

@station_clock_middle
if memory_2 -> station_clock_middle_solved
: Questo orologio è fermo alle 17:11.
: Giorno e mese, se strizzi gli occhi.
CAT: Strizzare gli occhi è barare.
end

@station_clock_middle_solved
: Ha ripreso a ticchettare. Sembra sollevato.
: Le lancette ricordano ancora le 17:11.
end

@station_clock_right
if ex_station_clock_right -> station_clock_right_again
set ex_station_clock_right
: Questo orologio segna un'ora diversa ogni volta che lo guardi.
: Adesso segna PRESTO.
CAT: Non è un numero.
end

@station_clock_right_again
: Adesso segna QUASI.
CAT: Smettila di guardarlo. Lo stai incoraggiando.
end

@station_signs
if ex_station_signs -> station_signs_again
set ex_station_signs
: MILANO. ZÜRICH. MILANO.
: I cartelli non dicono quale viene prima. Sono molto discreti.
CAT: Qui anche i cartelli hanno dei segreti.
end

@station_signs_again
: In un angolo del cartello ZÜRICH, qualcuno ha disegnato un gattino.
CAT: Vandalismo.
CAT: {p:400}...Bel vandalismo.
end

@station_bench
if ex_station_bench -> station_bench_again
set ex_station_bench
: Una panchina bagnata.
CAT: No.
CAT: Lì non mi siedo. Ho dei principi. E il pelo.
end

# manca l'animazione del gatto che si siede e si rialza: la racconta la descrizione
@station_bench_again
: Ti siedi un attimo. Da qui la pioggia suona meglio.
CAT: ...Va bene. Un secondo.
: Il gatto si siede accanto a te. Poi si rialza di scatto.
CAT: Non è successo niente.
end

@station_puddle
if ex_station_puddle -> station_puddle_again
set ex_station_puddle
inc cat_clues
: Una pozzanghera. Dentro: tu, la stazione, la pioggia.
: Il gatto non c'è.
CAT: Luce sbagliata.
CAT: Le pozzanghere mi odiano.
end

@station_puddle_again
: Per un attimo, nell'acqua compare qualcosa di piccolo e scuro.
: Poi sparisce.
CAT: Visto? La luce.
end

@station_lost_property
if ex_station_lost_property -> station_lost_property_again
set ex_station_lost_property
inc cat_clues
: OGGETTI SMARRITI. Un ombrello. Un guanto.
: Un piccolo collare con una medaglietta senza nome.
CAT: Non è mio.
CAT: Io non indosso le cose. Sono le cose che indossano me.
end

@station_lost_property_again
: La medaglietta è ancora vuota. Sembra che stia aspettando.
CAT: Le medagliette non aspettano.
CAT: {p:400}...Rimettila a posto. Piano.
end

# TBD-02 (§15): il tasto può diventare lo snack preferito di Tommi
@station_vending
if ex_station_vending -> station_vending_again
set ex_station_vending
: Un distributore. Funziona un solo tasto: SNACK MISTERIOSO.
: Ci pensa su. Poi ti dà una goccia di pioggia, incartata da regalo.
CAT: Generoso.
end

@station_vending_again
: ESAURITO.
CAT: Le gocce. Mentre piove.
CAT: Colpa dell'inflazione.
end

@station_table
if kuromi_kept -> station_table_empty
if seen_station_exit -> station_kuromi
if cat_drawing -> station_table_empty
if ex_station_table -> station_table_again
set ex_station_table
: Un tavolino. Sopra, un foglio piegato, incollato dalla pioggia.
: Non si stacca. Non ancora.
CAT: Carta. Non mi interessa.
: Il gatto lo guarda lo stesso.
end

@station_table_again
CAT: Ho detto che non mi interessa.
CAT: Sto solo qui vicino. Normalmente.
end

@station_table_empty
: Il tavolino è vuoto.
end

# Facoltativo: il foglietto si trova tornando dopo la prima uscita col sigillo.
@station_kuromi
show image pink_kuromi_note 176 32
: Sul tavolino c'è un altro foglietto. Un disegno di Kuromi.
BIA: Ah. Questa.
BIA: Non mi piaceva come era venuta. Volevo lasciarla lì.
choice
  "PRENDILA" -> station_kuromi_keep
  "LASCIALA QUI" -> station_kuromi_leave

@station_kuromi_leave
hide image
end

@station_kuromi_keep
set kuromi_kept
: Prendi il foglietto di Kuromi.
BIA: Sei tornato a prenderla.
CAT: Siamo tornati indietro per un altro pezzo di carta.
BIA: Sì.
CAT: ...Va bene. Tienilo all'asciutto.
hide image
sfx item
checkpoint
end

@station_shop_window
: Nella vetrina: VECCHIA RAM. SSD. CAVO MISTERIOSO. DUE MAC VECCHISSIMI.
CAT: Voi due collezionate computer rotti?
BIA: Decidi tu.
CAT: Non è così che funzionano le domande.
end

# C-OPT, la biglietteria: niente contatore di errori, l'aiuto è solo nel menu di Bia
@station_ticket_machine
SYSTEM: BIGLIETTERIA.
if station_ticket -> station_done
SYSTEM: DESTINAZIONE: CASA.
SYSTEM: PER CONTINUARE, INSERIRE L'ORA IN CUI IL TEMPO SI È FERMATO.
choice
  "09:12" -> station_ticket_0912
  "17:11" -> station_ticket_1711
  "25:00" -> station_ticket_2500
  "ANNULLA" -> station_ticket_cancel

@station_ticket_0912
SYSTEM: QUELLO ERA UN ALTRO DISASTRO.
CAT: Edificio sbagliato.
end

@station_ticket_2500
SYSTEM: ORA NON VALIDA.
CAT: Venticinque non è un'ora.
CAT: È un'età.
BIA: Un'età bellissima.
end

@station_ticket_1711
SYSTEM: STAMPA IN CORSO...
: Un piccolo biglietto. VALIDO PER UNA PERSONA. DA: QUI. A: CASA.
: PASSEGGERO: __________
sfx item
set station_ticket
CAT: Non c'è nessun nome.
CAT: I biglietti senza nome non valgono. Ovviamente.
CAT: {p:400}...Tienilo lo stesso.
end

@station_ticket_cancel
SYSTEM: BUONA GIORNATA.
SYSTEM: O ERA IERI?
end

@cat_interact_station
choice
  "PARLA" -> cat_talk_station
  "ACCAREZZA" -> cat_pet

@cat_talk_station
CAT: Odio la pioggia.
CAT: Sono digitale. Non può nemmeno toccarmi.
CAT: La odio lo stesso. Per principio.
end

@station_done
end
