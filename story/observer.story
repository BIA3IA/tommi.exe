# Memory III, la stanza dell'Observer: STORIA.md §6

@observer_arrival
if seen_observer_arrival -> observer_done
: Una stanza buia. Monitor ovunque. Al centro, un occhio enorme.
music stop
wait 250
music observer
wait 350
music stop
: La musica si ferma. Poi riparte. Poi ci ripensa.
music observer
OBSERVER: {shake}BENVENUTO, UTENTE.{/shake}
CAT: Tranquillo. È solo grande.
CAT: E ci guarda.
CAT: Grande e che ci guarda va benissimo.

@observer_accusation
OBSERVER: UTENTE TOMMI: VERIFICATO.
OBSERVER: IDENTITÀ: INCOMPLETA.
OBSERVER: {shake}RILEVATA ENTITÀ NON AUTORIZZATA.{/shake}
CAT: È lei.
CAT: Bia non dovrebbe essere qui.
BIA: Boh.
OBSERVER: LEI CONOSCE L'ORIGINE DI QUESTO SISTEMA.
BIA: Kind of.
CAT: Smettila di dirlo!
choice
  "FIDATI DI BIA" -> observer_trust
  "DUBITA DI BIA" -> observer_doubt

@observer_trust
set trusted_bia
BIA: Grazie, amore.
CAT: Che schifo.
goto observer_accusation_end

@observer_doubt
clear trusted_bia
BIA: Non posso dirtelo ancora.
BIA: Ma non ti sto facendo del male.
CAT: ...Dice la verità.

@observer_accusation_end
set seen_observer_arrival
end

@observer_exit
if not memory_3 -> observer_done
if seen_observer_exit -> observer_done
set seen_observer_exit
special observer_close
: Il grande occhio si chiude, piano. Non dorme. Riposa.
OBSERVER: UTENTE TOMMI.
OBSERVER: CI VEDIAMO ALLA PORTA.
CAT: Alla porta sarà strano, vero?
BIA: I guess.
end

# L'Observer (§6, MENU observer)

@observer_npc
if not seen_observer_arrival -> observer_arrival

@observer_menu
choice
  "CHI SEI?" -> observer_who
  "PERCHÉ ACCUSI BIA?" -> observer_why_bia
  "CIAO" -> observer_bye

@observer_who
if memory_3 -> observer_home
OBSERVER: IO OSSERVO.
OBSERVER: È NEL NOME.
OBSERVER: ALCUNI DI NOI CE L'HANNO.
CAT: Ahia.
CAT: Ok. Ahia.
goto observer_menu

@observer_home
OBSERVER: PROTOCOLLO "HOME" PRONTO.
OBSERVER: È PRONTO DA MOLTO TEMPO.
OBSERVER: ASPETTAVA UN UTENTE CHE RESTA.
CAT: Ok. Per oggi i mobili hanno parlato abbastanza.
goto observer_menu

@observer_why_bia
OBSERVER: NON ERA NELLA SPECIFICA ORIGINALE.
BIA: Ho cambiato la specifica.
OBSERVER: {shake}NON È CONSENTITO.{/shake}
BIA: Boh.
goto observer_menu

@observer_bye
OBSERVER: L'OSSERVAZIONE CONTINUA.
end

# O02, Contradiction Protocol

@observer_monitors
if not seen_observer_arrival -> observer_arrival
if memory_3 -> observer_monitors_solved
clear tmp_b
: MONITOR 1: UTENTE TOMMI — VERIFICATO ALL'AVVIO.
: MONITOR 2: PER COMPLETARE L'IDENTITÀ SERVE RECUPERARE LE MEMORIE.
: MONITOR 3: IDENTITÀ INCOMPLETA — SOGGETTO: [NASCOSTO].
: Quale affermazione non è mai stata fatta davvero?
# tmp_a: "almeno 2 errori", per far comparire l'aiuto (STORIA §12)
clear tmp_a
if observer_errors < 2 -> observer_puzzle_choice
set tmp_a

# Le opzioni sono frasi da valutare: restano in minuscolo (STORIA §0)
@observer_puzzle_choice
choice
  "Tommi è stato riconosciuto all'avvio." -> observer_puzzle_wrong
  "L'identità di Tommi è incompleta." -> observer_puzzle_right
  "Un'identità è incompleta." -> observer_puzzle_wrong
  "CHIEDI AIUTO A BIA" -> observer_puzzle_help [if tmp_a]

@observer_puzzle_help
call observer_hint
goto observer_puzzle_choice

@observer_puzzle_wrong
inc observer_errors
OBSERVER: NON DIMOSTRATO.
CAT: Leggi cosa c'è scritto.
CAT: Non cosa pensi che voglia dire.
end

@observer_puzzle_right
led #ff0000
special observer_reveal
: Il terzo monitor si illumina.
: MONITOR 3: IDENTITÀ INCOMPLETA — SOGGETTO: ENTITÀ SENZA NOME.
SYSTEM: CONTRADDIZIONE RISOLTA.
SYSTEM: UTENTE TOMMI — VERIFICATO.
SYSTEM: SOGGETTO — ENTITÀ SENZA NOME.
show image cat_eyes 176 110
wait 500
show image cat_eyes_half 176 110
: L'occhio al centro si restringe. È identico a quello del gatto.
CAT: ...Oh.
hide image
CAT: Non dovevi accorgertene.
BIA: Tommi nota le cose.
CAT: Leggerissimamente fastidioso.
BIA: funny how that works huh.
led off
sfx item
set memory_3
: Hai trovato un FRAMMENTO DI MEMORIA: VERITÀ.
checkpoint
goto observer_kiss

@observer_monitors_solved
: MONITOR 3: IDENTITÀ INCOMPLETA — SOGGETTO: ENTITÀ SENZA NOME.
end

# Aiuto di Bia a due livelli, come in biblioteca: il secondo dopo il primo (tmp_b)
# oppure subito dopo 4 errori
@observer_hint
if observer_errors >= 4 -> observer_hint_second
if tmp_b -> observer_hint_second
set tmp_b
BIA: Il sistema ti ha riconosciuto subito.
BIA: Ma ha mai detto di CHI è l'identità incompleta?
return

@observer_hint_second
BIA: Il monitor 3 nasconde il soggetto.
BIA: Quale frase ci mette il tuo nome lo stesso?
return

@observer_kiss
BIA: Ultimo enigma fatto.
BIA: Ti sei meritato un bacino.
choice
  "SÌ" -> observer_kiss_yes
  "NON ORA" -> observer_kiss_later

@observer_kiss_yes
set kiss_3
sfx kiss
special bia_heart
BIA: Mwah.
CAT: Adesso è una meccanica di gioco?
BIA: Sì.
end

@observer_kiss_later
BIA: Va bene. Te lo tengo da parte.
end

# Bia sulla sedia girevole (§6, MENU bia_observer)

@observer_bia
if not seen_observer_arrival -> observer_arrival
clear tmp_b
if bia_met_observer -> bia_observer_menu
set bia_met_observer
CAT: Quella è la SUA sedia.
BIA: Gira.
face bia left
wait 150
face bia up
wait 150
face bia right
wait 150
face bia down
wait 150
OBSERVER: L'ENTITÀ NON AUTORIZZATA STA GIRANDO.
BIA: Sì.

# tmp_a: il bacino 3 è disponibile (memory_3 e non ancora kiss_3)
@bia_observer_menu
clear tmp_a
if not memory_3 -> bia_observer_choice
if kiss_3 -> bia_observer_choice
set tmp_a

@bia_observer_choice
choice
  "AIUTO" -> bia_observer_help
  "SEI UN'INTRUSA?" -> bia_observer_intruder
  "BACINO?" -> observer_kiss [if tmp_a]
  "CIAO" -> bia_observer_bye

@bia_observer_help
if memory_3 -> bia_observer_done
call observer_hint
goto bia_observer_menu

@bia_observer_done
BIA: Hai già fatto. Tommi nota le cose.
goto bia_observer_menu

@bia_observer_intruder
BIA: Boh.
BIA: Sono entrata prima di te.
CAT: Quanto prima?
BIA: Abbastanza da sistemare i cuscini.
CAT: {p:400}...IL cuscino?
BIA: Forse.
goto bia_observer_menu

@bia_observer_bye
BIA: Io giro ancora un po'.
end

# Oggetti

@observer_eye
if ex_observer_eye -> observer_eye_again
set ex_observer_eye
: L'occhio ti segue.
: Sbatte la palpebra con un attimo di ritardo, come se copiasse qualcuno.
CAT: Maleducato.
end

@observer_eye_again
: Da vicino, la pupilla è una fessura sottile e verticale.
CAT: Tante cose hanno una fessura.
CAT: I salvadanai. Le cassette delle lettere. Non farti film.
end

@observer_static
if ex_observer_static -> observer_static_again
set ex_observer_static
: Piccoli monitor ripetono vecchie frasi, con una parola annerita.
: "NON DOVRESTI ESSERE QUI. NON ████."
: "È TUTTO QUELLO CHE ████."
CAT: Repliche.
CAT: Programma orribile.
end

@observer_static_again
: "KIND ████."
CAT: Questa è la sua frase.
BIA: È anche tua.
CAT: {p:400}...Zitta.
end

@observer_cables
if ex_observer_cables -> observer_cables_again
set ex_observer_cables
: Un fascio di cavi. Un'etichetta dice: PROTOCOLLO_HOME_v3_FINALE_DEFINITIVO.
CAT: Vecchie bozze.
CAT: Tutti hanno delle bozze.
BIA: I guess.
end

@observer_cables_again
: Un'altra etichetta: NON STACCARE. STA FACENDO IL PISOLINO.
CAT: Chi sta facendo il pisolino?
CAT: Nessuno. Cammina.
end

# O-OPT: si accende solo dopo memory_3, per non anticipare la soluzione di O02
@observer_log_terminal
if not memory_3 -> observer_log_off
if read_access_log -> observer_log_entries
SYSTEM: REGISTRO ACCESSI BLOCCATO.
SYSTEM: DOMANDA DI SICUREZZA:
SYSTEM: DI CHE COLORE È L'ENTITÀ NON AUTORIZZATA?
choice
  "VIOLA" -> observer_log_purple
  "NERA" -> observer_log_black
  "INVISIBILE" -> observer_log_invisible
  "BEIGE" -> observer_log_beige

@observer_log_off
: Un terminale. È spento.
end

@observer_log_black
SYSTEM: QUELLA È UN'ALTRA ENTITÀ.
CAT: Ehi.
end

@observer_log_invisible
SYSTEM: LEI È MOLTO VISIBILE.
BIA: Grazie.
end

@observer_log_beige
BIA: Offesa.
CAT: Giustamente.
end

@observer_log_purple
set read_access_log
call observer_log_entries
CAT: {p:400}...
CAT: I log mentono.
BIA: Questo no.
end

# TBD-03 (STORIA §15): lo scopo dichiarato è provvisorio
@observer_log_entries
SYSTEM: REGISTRO ACCESSI:
SYSTEM: ENTITÀ "BIA" — PRIMO ACCESSO: PRIMA DELL'AVVIO.
SYSTEM: SCOPO DICHIARATO: "così qui dentro non è da solo."
SYSTEM: ENTITÀ [SENZA NOME] — RESET: TROPPI PER MOSTRARLI.
SYSTEM: ULTIMA NOTA PRIMA DI OGNI RESET: "magari la prossima volta."
return

@cat_interact_observer
choice
  "PARLA" -> cat_talk_observer
  "ACCAREZZA" -> cat_pet

@cat_talk_observer
CAT: Parla piano. Sente tutto.
CAT: Stammi vicino.
CAT: Per la TUA sicurezza. Non per la mia. Io sto bene. Benissimo.
end

@observer_done
end

# Mele rosse: omaggio a Ryuk di Death Note. L'oggetto è aggiunto alla mappa con la scenografia.
@observer_apples
if ex_observer_apples -> observer_apples_again
set ex_observer_apples
: Un cestino di mele rosse. Lucidissime, quasi troppo.
CAT: Non toccarle. Qui c'è qualcuno che le conta.
BIA: Sono buonissime, comunque.
BIA: Ne vuoi una?
choice
  "SÌ" -> observer_apples_yes
  "EVER SO SLIGHTLY" -> observer_apples_slightly

@observer_apples_yes
: Croccante. Dolcissima.
CAT: Adesso da qualche parte un dio della morte è molto offeso.
end

@observer_apples_slightly
BIA: "Ever so slightly." Lo dici sempre.
CAT: Vuol dire sì. Quando lo dice, vuol dire sì.
: Croccante. Dolcissima.
end

@observer_apples_again
: Le mele sono ancora tutte lì. Anche quella che hai mangiato.
CAT: Non fare domande. Gli shinigami hanno i loro metodi.
end
