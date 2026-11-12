# Memory II, la stazione sotto la pioggia: STORIA.md §5

@station_arrival
if seen_station_arrival -> station_done
: Pioggia. Una piccola stazione. Tre orologi. Nessuno che aspetta.
: La pioggia cade di traverso, come se fosse in ritardo.
if not bia_following -> station_arrival_keeper
BIA: Io vado al mercatino. C'è roba vecchia.
special bia_to_spot

@station_arrival_keeper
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

# Tra le schede e il sigillo si caricano gli orologi: è l'unico punto in cui si controllano.
@clockkeeper_menu
if memory_2 -> clockkeeper_menu_talk
if station_cards_done -> clockkeeper_menu_wind

@clockkeeper_menu_talk
choice
  "ORDINA LE SCHEDE" -> station_cards [if not station_cards_done]
  "GLI OROLOGI?" -> clockkeeper_clocks
  "LA PIOGGIA?" -> clockkeeper_rain
  "LA BIBLIOTECA?" -> clockkeeper_library
  "CIAO" -> clockkeeper_bye

@clockkeeper_menu_wind
choice
  "CARICA GLI OROLOGI" -> station_clocks_wind
  "GLI OROLOGI?" -> clockkeeper_clocks
  "LA PIOGGIA?" -> clockkeeper_rain
  "LA BIBLIOTECA?" -> clockkeeper_library
  "CIAO" -> clockkeeper_bye

@clockkeeper_clocks
if memory_2 -> clockkeeper_clocks_solved
if station_cards_done -> clockkeeper_clocks_rules
CLOCKKEEPER: Tre orologi. Uno ricorda, uno dimentica, uno tira a indovinare.
CLOCKKEEPER: Li carico nell'ordine sbagliato.
CLOCKKEEPER: Così restano umili.
goto clockkeeper_menu

@clockkeeper_clocks_rules
call clockkeeper_opinions
goto clockkeeper_menu

# Le regole senza numeri: di quanto sbagliano lo dice la pozzanghera sotto l'orologio di destra,
# e solo a chi la guarda.
@clockkeeper_opinions
CLOCKKEEPER: Uno ricorda, uno dimentica, uno tira a indovinare. Ognuno ha la sua opinione.
CLOCKKEEPER: Quello che ricorda si è fermato nel momento giusto. Ha ragione lui.
CLOCKKEEPER: Gli altri due si fanno i dispetti: quanto uno corre, tanto l'altro resta indietro.
CLOCKKEEPER: Di quanto, non lo so. Quando si è fermato tutto, io guardavo per terra.
CLOCKKEEPER: Mettili sull'ora che ognuno crede giusta. Poi dimmelo e li carico insieme.
CAT: Quindi la regola è non fidarsi di nessuno. Finalmente una regola sensata.
return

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

# C02, primo passo: quattro schede, un ordine d'arrivo. Si controlla solo a fila completa,
# così un errore non dice quale scheda era sbagliata. Il retro della pioggia è lavato via:
# la sua regola sta sull'orario appeso al terzo palo, e solo chi lo guarda la trova.
# Soluzione unica (verificata provando tutte le 24 file): STUDYQUEST, PIOGGIA, FASTWEB, DISEGNO.

@station_cards
clear tmp_b
CLOCKKEEPER: Quattro schede, arrivate con quattro treni. Una per treno.
CLOCKKEEPER: Rimettile in ordine d'arrivo. Sul retro ho preso appunti.
CLOCKKEEPER: Quello che non c'è scritto, la stazione se lo ricorda. Io no.
call station_cards_read

# tmp_a: "almeno 2 errori", per far comparire l'aiuto (STORIA §12)
@station_cards_menu
clear tmp_a
if clock_errors < 2 -> station_cards_menu_choice
set tmp_a

@station_cards_menu_choice
choice
  "METTILE IN FILA" -> station_cards_start
  "RILEGGI" -> station_cards_reread
  "CHIEDI AIUTO A BIA" -> station_cards_help [if tmp_a]
  "LASCIA STARE" -> station_cards_leave

@station_cards_read
: FASTWEB HACK, MILANO. Stropicciata, gli angoli piegati e ripiegati. Chi la teneva era agitata.
: Sul retro: "ARRIVATO DOPO STUDYQUEST."
: STUDYQUEST. Un'app per studiare, un po' gioco. Non ha vinto.
: Sul retro: "TRA ME E IL DISEGNO DEL GATTO, ALMENO UNA SCHEDA."
: IL DISEGNO DEL GATTO. Un post-it rosa, piegato.
: Sul retro: "TRA ME E LA PIOGGIA, ALMENO UNA SCHEDA."
: LA PIOGGIA. Una nuvola a matita. È arrivata fradicia.
: Sul retro c'era un appunto. L'acqua se l'è preso tutto.
return

@station_cards_reread
call station_cards_read
goto station_cards_menu

@station_cards_help
call station_hint
goto station_cards_menu

@station_cards_leave
CLOCKKEEPER: Le tengo qui. Tanto il tempo ce l'ho.
end

@station_cards_start
reset station_card_slot
clear tmp_card_fastweb
clear tmp_card_quest
clear tmp_card_drawing
clear tmp_card_rain
clear tmp_cards_slip

@station_cards_pick
if station_card_slot == 1 -> station_cards_ask_2
if station_card_slot == 2 -> station_cards_ask_3
: Quale è arrivata per prima?
goto station_cards_choice

@station_cards_ask_2
: E per seconda?
goto station_cards_choice

@station_cards_ask_3
: E per terza? L'ultima va in fondo da sola.

# Le schede già messe in fila spariscono dal menu.
@station_cards_choice
choice
  "FASTWEB HACK" -> station_card_fastweb [if not tmp_card_fastweb]
  "STUDYQUEST" -> station_card_quest [if not tmp_card_quest]
  "IL DISEGNO DEL GATTO" -> station_card_drawing [if not tmp_card_drawing]
  "LA PIOGGIA" -> station_card_rain [if not tmp_card_rain]

@station_card_quest
set tmp_card_quest
if station_card_slot != 0 -> station_card_slip
goto station_card_next

@station_card_rain
set tmp_card_rain
if station_card_slot != 1 -> station_card_slip
goto station_card_next

@station_card_fastweb
set tmp_card_fastweb
if station_card_slot != 2 -> station_card_slip
goto station_card_next

# il disegno è l'ultimo: sceglierlo tra i primi tre è sempre un errore
@station_card_drawing
set tmp_card_drawing

@station_card_slip
set tmp_cards_slip

@station_card_next
inc station_card_slot
if station_card_slot < 3 -> station_cards_pick
if tmp_cards_slip -> station_cards_wrong
goto station_cards_right

@station_cards_wrong
inc clock_errors
CLOCKKEEPER: Il tempo non è d'accordo.
CAT: Uno dei retri non torna. Non ti dico quale. Non lo so.
end

@station_cards_right
set station_cards_done
sfx item
CLOCKKEEPER: Esatto. Quattro treni, quattro schede.
CLOCKKEEPER: Adesso gli orologi.
call clockkeeper_opinions
checkpoint
end

# Aiuto di Bia a due livelli: il secondo dopo il primo (tmp_b, nella stessa conversazione)
# oppure subito dopo 4 errori
@station_hint
if clock_errors >= 4 -> station_hint_second
if tmp_b -> station_hint_second
set tmp_b
BIA: Boh. Il retro della pioggia non si legge più.
BIA: Però è arrivata fradicia. Io cercherei in giro quando pioveva, I guess.
return

# il metodo, mai i posti: la fila la mette Tommi
@station_hint_second
BIA: L'orario lascia pochi posti alla pioggia. Mettila in uno, poi segui gli altri retri.
BIA: Se un retro non torna, la pioggia andava nell'altro posto, ig.
return

# C02, secondo passo: ognuno va messo sull'ora che crede giusta alle 17:11.
# Mezzo fermo sulle cinque; la pozzanghera mostra capovolto quello di destra sulle otto (+3);
# quello di sinistra fa il dispetto opposto (-3), le due. Si controlla solo caricandoli tutti
# insieme dal Clockkeeper: girare le lancette non dice mai se un orologio è giusto.

@station_clocks_wind
CLOCKKEEPER: Tutti e tre insieme. Tre chiavette, tre giri.
: Tre scatti, uno per orologio.
if clock_left != 5 -> station_clocks_wrong
if clock_middle != 0 -> station_clocks_wrong
if clock_right != 4 -> station_clocks_wrong
goto station_clocks_solved

# Stesse parole per ogni configurazione sbagliata: niente indizi su quale orologio non va.
@station_clocks_wrong
inc clock_errors
: Le lancette tremano un secondo. Poi restano dove sono.
CLOCKKEEPER: Il tempo non è d'accordo.
CAT: Almeno uno mente. Non chiedermi quale: non lo so davvero.
end

@station_clocks_leave
checkpoint
end

@station_clocks_solved
: Le tre lancette scattano insieme. Per un secondo, gli orologi sono d'accordo.
special station_calm
: Il temporale si attenua. L'orologio di mezzo riparte.
CLOCKKEEPER: Le due e undici. Le cinque e undici. Le otto e undici.
CLOCKKEEPER: Tre opinioni, un'ora sola. Che bello.
BIA: Il tempo è un'opinione soggettiva.
CAT: Detto da due che arrivano sempre in ritardo.
BIA: Appunto. Soggettiva.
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
call bia_rejoin_later
end

# Bacino opzionale 2: anche dal menu di Bia, se rimandato
@station_kiss
walk bia to tommi
BIA: Hai fatto tutto questo per un disegnino.
BIA: Allora. Bacino?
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

# Aiuto di Bia sugli orologi: il secondo livello resta sbloccato anche nelle conversazioni dopo
# Primo livello: dove guardare. Secondo: il metodo. Mai le ore.
@station_clock_hint
if heard_clock_hint -> station_clock_hint_second
set heard_clock_hint
BIA: Boh. Il Clockkeeper ha detto che guardava per terra.
BIA: Io guarderei per terra anch'io. Sotto gli orologi, I guess.
return

@station_clock_hint_second
BIA: Nell'acqua l'orologio sta a testa in giù. Raddrizzalo nella testa, poi fidati.
BIA: Poi quelli di MILANO: quanto uno corre, l'altro resta indietro. ZÜRICH sta in mezzo.
BIA: Quando ti torna tutto, li fai caricare. I guess.
return

# Bia accanto al banco del mercatino

@station_bia
call bia_return_things
clear tmp_b
if bia_met_station -> station_bia_menu
set bia_met_station
CAT: Hai aperto un banco al mercatino?
BIA: Sto solo guardando.
CAT: Con i computer rotti.
BIA: Mi trovo bene.
CAT: Li ripari?
BIA: No. Faccio assistenza morale.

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
if station_cards_done -> station_bia_clock_help
call station_hint
goto station_bia_menu

@station_bia_clock_help
call station_clock_hint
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

# Oggetti. Gli orologi si girano solo dopo le schede; prima si guardano e basta.

@station_clock_left
if memory_2 -> station_clock_left_solved
: Questo orologio è indietro. Si scorda le ore per strada, una alla volta.
if station_cards_done -> station_clock_left_turn
call station_clock_left_say
CAT: Smemorato. Non giudico. Giudico un po'.
end

@station_clock_left_solved
: È ancora indietro. Ma adesso lo sa, e sembra più tranquillo.
CAT: Ha fatto pace con sé stesso. Beato lui.
end

@station_clock_middle
if memory_2 -> station_clock_middle_solved
if ex_station_clock_middle -> station_clock_middle_again
set ex_station_clock_middle
: Questo orologio si è fermato alle 17:11. Se lo ricorda benissimo.
: Giorno e mese, se strizzi gli occhi.
CAT: Strizzare gli occhi è barare.
goto station_clock_middle_more

# Dialga, ma solo di striscio: un diamante blu e una battuta.
@station_clock_middle_again
: Si è fermato alle 17:11. Sotto le lancette c'è un piccolo diamante blu.
CAT: Un orologio con la gemma. Si crede il padrone del tempo.
BIA: Tipo un Pokémon leggendario. Boh.

@station_clock_middle_more
if station_cards_done -> station_clock_middle_turn
end

@station_clock_middle_solved
: Ha ripreso a ticchettare. Sembra sollevato.
: Le lancette ricordano ancora le 17:11.
end

@station_clock_right
if memory_2 -> station_clock_right_solved
if ex_station_clock_right -> station_clock_right_again
set ex_station_clock_right
: Questo orologio non sa che ore sono. Ci prova lo stesso.
: Adesso dice PRESTO.
CAT: Non è un numero.
goto station_clock_right_more

@station_clock_right_again
: Adesso dice QUASI.
CAT: Smettila di guardarlo. Lo stai incoraggiando.

@station_clock_right_more
if station_cards_done -> station_clock_right_turn
end

@station_clock_right_solved
: Adesso dice ADESSO.
CAT: Finalmente un orologio sincero. Non durerà.
end

# Le lancette in parole: quadrante da 12 ore, i minuti restano sempre sugli 11
@station_clock_say_0
: Le lancette segnano le dodici e undici.
return

@station_clock_say_1
: Le lancette segnano l'una e undici.
return

@station_clock_say_2
: Le lancette segnano le due e undici.
return

@station_clock_say_3
: Le lancette segnano le tre e undici.
return

@station_clock_say_4
: Le lancette segnano le quattro e undici.
return

@station_clock_say_5
: Le lancette segnano le cinque e undici.
return

@station_clock_say_6
: Le lancette segnano le sei e undici.
return

@station_clock_say_7
: Le lancette segnano le sette e undici.
return

@station_clock_say_8
: Le lancette segnano le otto e undici.
return

@station_clock_say_9
: Le lancette segnano le nove e undici.
return

@station_clock_say_10
: Le lancette segnano le dieci e undici.
return

@station_clock_say_11
: Le lancette segnano le undici e undici.
return

# clock_left conta i passi in avanti dalla posizione iniziale (le nove)
@station_clock_left_say
if clock_left == 0 -> station_clock_say_9
if clock_left == 1 -> station_clock_say_10
if clock_left == 2 -> station_clock_say_11
if clock_left == 3 -> station_clock_say_0
if clock_left == 4 -> station_clock_say_1
if clock_left == 5 -> station_clock_say_2
if clock_left == 6 -> station_clock_say_3
if clock_left == 7 -> station_clock_say_4
if clock_left == 8 -> station_clock_say_5
if clock_left == 9 -> station_clock_say_6
if clock_left == 10 -> station_clock_say_7
goto station_clock_say_8

@station_clock_left_turn
call station_clock_left_say
choice
  "AVANTI" -> station_clock_left_fwd
  "INDIETRO" -> station_clock_left_back
  "LASCIA" -> station_clocks_leave

@station_clock_left_fwd
call station_clock_left_step
goto station_clock_left_turn

# indietro di un'ora = avanti di undici, non c'è un'istruzione per scendere
@station_clock_left_back
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
call station_clock_left_step
goto station_clock_left_turn

@station_clock_left_step
if clock_left >= 11 -> station_clock_left_wrap
inc clock_left
return

@station_clock_left_wrap
reset clock_left
return

# clock_middle conta i passi in avanti dalla posizione iniziale (le cinque)
@station_clock_middle_say
if clock_middle == 0 -> station_clock_say_5
if clock_middle == 1 -> station_clock_say_6
if clock_middle == 2 -> station_clock_say_7
if clock_middle == 3 -> station_clock_say_8
if clock_middle == 4 -> station_clock_say_9
if clock_middle == 5 -> station_clock_say_10
if clock_middle == 6 -> station_clock_say_11
if clock_middle == 7 -> station_clock_say_0
if clock_middle == 8 -> station_clock_say_1
if clock_middle == 9 -> station_clock_say_2
if clock_middle == 10 -> station_clock_say_3
goto station_clock_say_4

@station_clock_middle_turn
call station_clock_middle_say
choice
  "AVANTI" -> station_clock_middle_fwd
  "INDIETRO" -> station_clock_middle_back
  "LASCIA" -> station_clocks_leave

@station_clock_middle_fwd
call station_clock_middle_step
goto station_clock_middle_turn

@station_clock_middle_back
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
call station_clock_middle_step
goto station_clock_middle_turn

@station_clock_middle_step
if clock_middle >= 11 -> station_clock_middle_wrap
inc clock_middle
return

@station_clock_middle_wrap
reset clock_middle
return

# clock_right conta i passi in avanti dalla posizione iniziale (le quattro)
@station_clock_right_say
if clock_right == 0 -> station_clock_say_4
if clock_right == 1 -> station_clock_say_5
if clock_right == 2 -> station_clock_say_6
if clock_right == 3 -> station_clock_say_7
if clock_right == 4 -> station_clock_say_8
if clock_right == 5 -> station_clock_say_9
if clock_right == 6 -> station_clock_say_10
if clock_right == 7 -> station_clock_say_11
if clock_right == 8 -> station_clock_say_0
if clock_right == 9 -> station_clock_say_1
if clock_right == 10 -> station_clock_say_2
goto station_clock_say_3

@station_clock_right_turn
call station_clock_right_say
choice
  "AVANTI" -> station_clock_right_fwd
  "INDIETRO" -> station_clock_right_back
  "LASCIA" -> station_clocks_leave

@station_clock_right_fwd
call station_clock_right_step
goto station_clock_right_turn

@station_clock_right_back
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
call station_clock_right_step
goto station_clock_right_turn

@station_clock_right_step
if clock_right >= 11 -> station_clock_right_wrap
inc clock_right
return

@station_clock_right_wrap
reset clock_right
return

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

# L'orario sul terzo palo: è la regola che la pioggia ha lavato via dal retro della sua scheda.
@station_timetable
: ARRIVI DI IERI. Quattro treni, quattro righe. Gli orari sono sbavati.
: Accanto a ogni riga, a matita, il tempo che faceva quando è arrivato.
: Sole. Pioggia. Pioggia. Sole.
CAT: Qui il tempo che fa e il tempo che segna sono la stessa cosa.
CAT: Si vede.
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

@station_poster
: Un quadro appeso al pilastro: montagne, un lago, il tramonto.
: In un angolo, a matita: MORBEGNO.
CAT: Casa tua. Più o meno: il lago l'hanno avvicinato per l'inquadratura.
end

@station_big_puddle
: Una pozzanghera larga, sotto i distributori.
CAT: Questa non la guardo. Con le pozzanghere ho già dato.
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
: Sul banco del mercatino: VECCHIA RAM. SSD. CAVO MISTERIOSO. DUE MAC VECCHISSIMI.
CAT: Voi due collezionate computer rotti?
BIA: Decidi tu.
CAT: Non è così che funzionano le domande.
end

@station_billboard
: Il logo di PoliNetwork. Sotto: ENTRA NEL TEAM IT DI POLINETWORK. LINK IN BIO!
CAT: Anche qui. Ci seguono.
BIA: Ormai lo sai a memoria.
CAT: Quel video ha raggiunto anche le stazioni immaginarie.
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

# Rientrando prima del sigillo torna al banco del mercatino; la prima volta ci pensa l'arrivo.
@bia_enter_station
if memory_2 -> station_done
if not seen_station_arrival -> station_done
special bia_to_spot
end
