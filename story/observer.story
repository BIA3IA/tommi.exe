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
if not bia_following -> observer_accusation
BIA: Io vado a far girare la sedia.
special bia_to_spot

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
: Il grande occhio ti segue fino all'uscita.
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

# O02, il registro: i soggetti sono anneriti, un quadratino per lettera (STORIA §6, Espansione v2)

@observer_monitors
if not seen_observer_arrival -> observer_arrival
if memory_3 -> observer_monitors_solved
if not observer_mana -> observer_monitors_dark
clear tmp_b
: MONITOR 1: UTENTE [█████] — VERIFICATO ALL'AVVIO.
: MONITOR 2: [█████] — ALIMENTA L'OCCHIO. GLI ALTRI DUE DORMONO.
: MONITOR 3: IDENTITÀ INCOMPLETA — SOGGETTO: [].
OBSERVER: REGISTRO DANNEGGIATO. RICOSTRUIRE I SOGGETTI.
# tmp_a: "almeno 2 errori", per far comparire l'aiuto (STORIA §12)
clear tmp_a
if observer_errors < 2 -> observer_registry_menu
set tmp_a

@observer_registry_menu
choice
  "RICOSTRUISCI" -> observer_registry_1
  "CHIEDI AIUTO A BIA" -> observer_puzzle_help [if tmp_a]
  "LASCIA STARE" -> observer_done

@observer_puzzle_help
call observer_hint
goto observer_registry_menu

# Il controllo arriva solo alla fine: un errore non dice quale monitor era sbagliato.
@observer_registry_1
clear observer_bad_registry
: MONITOR 1: UTENTE [█████].
choice
  "TOMMI" -> observer_registry_2
  "BIA" -> observer_registry_1_bad
  "NAYRU" -> observer_registry_1_bad
  "IL GATTO" -> observer_registry_1_bad

@observer_registry_1_bad
set observer_bad_registry

@observer_registry_2
: MONITOR 2: [█████] — ALIMENTA L'OCCHIO.
choice
  "TOMMI" -> observer_registry_2_bad
  "BIA" -> observer_registry_2_bad
  "NAYRU" -> observer_registry_3
  "IL GATTO" -> observer_registry_2_bad

@observer_registry_2_bad
set observer_bad_registry

@observer_registry_3
: MONITOR 3: SOGGETTO [].
choice
  "TOMMI" -> observer_registry_3_bad
  "BIA" -> observer_registry_3_bad
  "NAYRU" -> observer_registry_3_bad
  "IL GATTO" -> observer_registry_check

@observer_registry_3_bad
set observer_bad_registry

@observer_registry_check
if observer_bad_registry -> observer_puzzle_wrong
goto observer_puzzle_right

@observer_puzzle_wrong
clear observer_bad_registry
inc observer_errors
OBSERVER: REGISTRO INCOERENTE.
CAT: Leggi cosa c'è scritto.
CAT: Non cosa pensi che voglia dire.
end

@observer_puzzle_right
led #ff0000
special observer_reveal
: Il terzo monitor si illumina.
: MONITOR 3: IDENTITÀ INCOMPLETA — SOGGETTO: ENTITÀ SENZA NOME.
SYSTEM: REGISTRO RICOSTRUITO. CONTRADDIZIONE RISOLTA.
SYSTEM: UTENTE TOMMI — VERIFICATO.
SYSTEM: SOGGETTO — ENTITÀ SENZA NOME.
show image cat_eyes 176 110
wait 500
show image cat_eyes_half 176 110
: L'occhio al centro ha la stessa pupilla di quello del gatto.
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

@observer_monitors_dark
: Tre monitor sulla scrivania. Spenti.
: Un cavo scende dalla scrivania e si perde tra le piastrelle del pavimento.
CAT: Niente mana, niente monitor.
CAT: Prima l'impianto. Poi le domande.
end

# Aiuto di Bia a due livelli: il primo dice dove guardare, il secondo il metodo. Mai la risposta.
# Il secondo arriva dopo il primo nella stessa conversazione (tmp_b) oppure subito dopo 4 errori.
@observer_hint
if not observer_mana -> observer_pipes_hint
if observer_errors >= 4 -> observer_hint_second
if tmp_b -> observer_hint_second
set tmp_b
BIA: Le frasi le hai lette. Le parti nere, le hai guardate?
BIA: Non sono tutte lunghe uguali. I guess.
return

@observer_hint_second
BIA: Ogni quadratino nero è una lettera. Contali, monitor per monitor.
BIA: Poi pensa a chi ha un nome lungo così. Anche zero è un numero.
return

@observer_kiss
walk bia to tommi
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
call bia_rejoin_later
end

@observer_kiss_later
BIA: Va bene. Te lo tengo da parte.
call bia_rejoin_later
end

# Rientrando prima del sigillo torna accanto alla sedia; la prima volta ci pensa l'arrivo.
@bia_enter_observer
if memory_3 -> observer_done
if not seen_observer_arrival -> observer_done
special bia_to_spot
end

# Bia accanto alla sedia girevole (§6, MENU bia_observer). Seduta non si può: gira lei.

@observer_bia
call bia_return_things
if not seen_observer_arrival -> observer_arrival
clear tmp_b
if bia_met_observer -> bia_observer_menu
set bia_met_observer
CAT: Quella è la SUA sedia.
BIA: Gira.
call bia_spin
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
call bia_spin
end

# Un giro su se stessa, in senso orario.
@bia_spin
face bia left
wait 150
face bia up
wait 150
face bia right
wait 150
face bia down
wait 150
return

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
: "NON DOVRESTI ESSERE QUI. NON ██████."
: "È TUTTO QUELLO CHE █████."
CAT: Repliche.
CAT: Programma orribile.
end

@observer_static_again
: "KIND ██."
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

# Mele rosse: omaggio a Ryuk di Death Note.
@observer_din
: Un armadio server. Sulla targhetta: DIN.
CAT: Dea del potere, chiusa in un armadio. Ha fatto carriera al contrario.
end

@observer_farore
: Un altro armadio server. Sulla targhetta: FARORE.
CAT: Dea del coraggio. Il coraggio di stare in un angolo al buio.
end

@observer_polinetwork
: Tra i monitor, un foglio di PoliNetwork fissato al muro col nastro adesivo.
BIA: Entra nel team IT di PoliNetwork. Link in bio!
CAT: Tommi, il tuo video è arrivato fin qui. Qui non arriva nemmeno la luce.
end

@observer_chair
: Una sedia girevole viola. Gira ancora un po', da sola.
CAT: Qualcuno ci si è appena alzato. O ci ha appena fatto un giro.
end

@observer_apples
if ex_observer_apples -> observer_apples_again
set ex_observer_apples
: Un cestino di mele rosse. Lucidissime, quasi troppo.
CAT: Non toccarle. Qui c'è qualcuno che le conta.
BIA: Sono buonissime, comunque.
BIA: Hai fame?
choice
  "SÌ" -> observer_apples_yes
  "EVER SO SLIGHTLY" -> observer_apples_slightly

@observer_apples_yes
BIA: Tieni.
: Croccante. Dolcissima.
CAT: Adesso da qualche parte un dio della morte è molto offeso.
end

@observer_apples_slightly
BIA: Un pochino, quindi. Allora mezza.
: Bia la spezza in due. Una metà a te, una a lei.
: Croccante. Dolcissima.
CAT: Mezzo dio della morte offeso. Un compromesso.
end

@observer_apples_again
: Le mele sono ancora tutte lì. Anche quella che hai mangiato.
CAT: Non fare domande. Gli shinigami hanno i loro metodi.
end

# Il mana wireless (piano-espansione): la griglia di piastrelle sul pavimento, prima di O02.
# Ogni contatore pipe_R_C conta i quarti di giro orari dalla partenza. Contano solo le piastrelle
# bagnate: delle 12 reti senza perdite una sola evita il bollino di DIN e sta nei 9 lampi di NAYRU.
# Nessuna spia prima della soluzione. Geometria e disegno in src/game/observer_effects.cpp.

@observer_pipes_intro
if ex_observer_pipes -> observer_pipes_intro_done
set ex_observer_pipes
: Le piastrelle del pavimento girano. Sotto ognuna corre un canale.
CAT: Il mana parte da NAYRU, laggiù in basso, e deve arrivare all'occhio.
CAT: Dove passa, niente perdite: ogni tubo bagnato deve finire in un altro tubo.
CAT: Le piastrelle asciutte non contano. Possono guardare dove vogliono.
BIA: Nel tuo Minecraft, con Mekanism, va tutto wireless.
CAT: Anche il mana, wireless. Ovviamente.
CAT: Qui invece tubi. Il budget era questo.
BIA: Io invece faccio incantesimi. Col mio libro di Ars Nouveau, ig.
CAT: Uno automatizza, l'altra fa magie. Siete una mod intera.
CAT: E niente spie. Il mana si vede solo quando arriva.

@observer_pipes_intro_done
return

# La prima piastrella è avvitata: insegna che i bollini sono delle dee.
@observer_pipe_3_0
if observer_mana -> observer_pipes_locked
call observer_pipes_intro
: Questa è avvitata al pavimento. Ha un bollino blu, come la targhetta di NAYRU.
CAT: È sua. Le dee i tubi li marcano.
end

@observer_pipe_0_1
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_0_1
if pipe_0_1 < 4 -> observer_pipes_turned
reset pipe_0_1
goto observer_pipes_turned

@observer_pipe_0_2
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_0_2
if pipe_0_2 < 4 -> observer_pipes_turned
reset pipe_0_2
goto observer_pipes_turned

@observer_pipe_0_3
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_0_3
if pipe_0_3 < 4 -> observer_pipes_turned
reset pipe_0_3
goto observer_pipes_turned

@observer_pipe_1_0
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_1_0
if pipe_1_0 < 4 -> observer_pipes_turned
reset pipe_1_0
goto observer_pipes_turned

@observer_pipe_1_1
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_1_1
if pipe_1_1 < 4 -> observer_pipes_turned
reset pipe_1_1
goto observer_pipes_turned

@observer_pipe_1_2
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_1_2
if pipe_1_2 < 4 -> observer_pipes_turned
reset pipe_1_2
goto observer_pipes_turned

@observer_pipe_1_3
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_1_3
if pipe_1_3 < 4 -> observer_pipes_turned
reset pipe_1_3
goto observer_pipes_turned

@observer_pipe_2_0
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_2_0
if pipe_2_0 < 4 -> observer_pipes_turned
reset pipe_2_0
goto observer_pipes_turned

@observer_pipe_2_1
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_2_1
if pipe_2_1 < 4 -> observer_pipes_turned
reset pipe_2_1
goto observer_pipes_turned

@observer_pipe_2_2
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_2_2
if pipe_2_2 < 4 -> observer_pipes_turned
reset pipe_2_2
goto observer_pipes_turned

@observer_pipe_2_3
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_2_3
if pipe_2_3 < 4 -> observer_pipes_turned
reset pipe_2_3
goto observer_pipes_turned

@observer_pipe_3_1
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_3_1
if pipe_3_1 < 4 -> observer_pipes_turned
reset pipe_3_1
goto observer_pipes_turned

@observer_pipe_3_2
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_3_2
if pipe_3_2 < 4 -> observer_pipes_turned
reset pipe_3_2
goto observer_pipes_turned

@observer_pipe_3_3
if observer_mana -> observer_pipes_locked
if memory_3 -> observer_pipes_locked
call observer_pipes_intro
inc pipe_3_3
if pipe_3_3 < 4 -> observer_pipes_turned
reset pipe_3_3
goto observer_pipes_turned

@observer_pipes_locked
: Il mana scorre. Le piastrelle non girano più.
end

# Si controllano solo le otto piastrelle bagnate della soluzione (più quella avvitata).
@observer_pipes_turned
sfx select
checkpoint
if pipe_0_2 != 2 -> observer_done
if pipe_0_3 != 2 -> observer_done
if pipe_1_1 != 2 -> observer_done
if pipe_1_2 != 3 -> observer_done
if pipe_1_3 != 2 -> observer_done
if pipe_2_0 != 2 -> observer_done
if pipe_2_1 != 3 -> observer_done
if pipe_3_1 != 2 -> observer_done

@observer_mana_flows
set observer_mana
checkpoint
wait 600
: Il mana corre da NAYRU, piastrella dopo piastrella, fino all'occhio.
: Il bollino rosso resta asciutto. Il led di NAYRU smette di contare.
: Sulla scrivania, i tre monitor si accendono.
OBSERVER: ALIMENTAZIONE: STABILE.
CAT: Zero perdite. Ha automatizzato pure questo.
BIA: Tommi nota le cose. Anche i tubi.
end

# Aiuto di Bia sulla griglia: il secondo livello dopo il primo, anche dopo un salvataggio.
# Primo: dove guardare. Secondo: il metodo. Nessuno dei due dice quali piastrelle o come girarle.
@observer_pipes_hint
if heard_observer_pipes_hint -> observer_pipes_hint_second
set heard_observer_pipes_hint
BIA: Boh. Prima di girare a caso, guarda gli armadi. Leggi gli adesivi di NAYRU.
BIA: E guarda bene le piastrelle. Non sono tutte uguali.
return

@observer_pipes_hint_second
BIA: Segui il mana a mente, da NAYRU. Ogni T apre un ramo: deve finire in un tappo.
BIA: Conta i lampi e conta le bagnate, la prima compresa. E guarda di chi è ogni bollino.
return

@observer_nayru
if ex_observer_nayru -> observer_nayru_again
set ex_observer_nayru
: Tre armadi server. Targhette: NAYRU, FARORE, DIN. Ognuna col suo colore.
: Solo NAYRU ronza. Da lui parte un canale di mana. Il suo led lampeggia, poi si ferma.
call observer_nayru_stickers
CAT: Come la redstone. Dopo un po' si spegne.
CAT: Le altre due sono in ferie. Sono dee, si danno delle arie.
end

@observer_nayru_again
: NAYRU ronza. Ha l'aria di uno che fa tutto da solo.
call observer_nayru_stickers
CAT: Mi ricorda qualcuno.
end

@observer_nayru_stickers
: Adesivo: "UN LAMPO PER OGNI PIASTRELLA BAGNATA. LA PRIMA CONTA. OLTRE, NIENTE."
: Adesivo: "OGNI DEA HA I SUOI TUBI. NON SI PRESTANO."
return

# Un capitano pirata senza volto che parla per simboli: omaggio al trend "Pirate Gaster" (ricordi.md)
@observer_pirate
if ex_observer_pirate -> observer_pirate_again
set ex_observer_pirate
: Su un monitor, un capitano pirata. Tricorno, cappotto. Al posto della faccia, niente.
: Parla per simboli: "→♡ ~█^ #@ →→ *♡~"
CAT: Dice che la ciurma è al completo. Tutti misteriosi, tutti senza faccia.
CAT: Ottimo ambiente di lavoro.
end

@observer_pirate_again
: Il capitano indica il mare. "~~♡ █→ ^^ #"
CAT: Dice che sotto c'è un mondo distorto, dove il sopra è sotto.
BIA: Tommi ci andrebbe in vacanza. Con Giratina.
end
