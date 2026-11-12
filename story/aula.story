# Memoria VICINO: le file si contano dalla cattedra; L/R guardando la cattedra.
# Segni sulle coppie: 1 triangolo, 2 cerchio, 3 rombo, 4 quadrato.
# Cerchio prima del triangolo con una coppia in mezzo; quadrato non agli estremi; rombo ultimo.
# In ogni coppia, puntino vuoto prima del pieno: 2L,2R,4R,4L,1L,1R,3R,3L; poi torna a 3R.

@aula_arrival
if seen_aula_arrival -> aula_skip
set seen_aula_arrival
: Aula 21.0.1. La cattedra è davanti, l'ingresso alle tue spalle.
: Ogni fila ha due gruppi di tre postazioni. Il proiettore è già acceso.
: Solo gli otto PC accanto al corridoio centrale sono collegati. Hanno una forma e un puntino.
CAT: Questa non è nemmeno la vostra lezione.
BIA: No. Electric systems for transportation.
CAT: Però vi ricordate benissimo dove eravate.
BIA: Più o meno. Quel giorno lui non dormiva da più di ventiquattr'ore.
CAT: Ottimo. Un testimone lucidissimo.
if not bia_following -> aula_arrival_slide
BIA: Ti aspetto lì.
special bia_to_spot

@aula_arrival_slide
: La slide porta un titolo: ELECTRIC SYSTEMS FOR TRANSPORTATION.
: Qualcuno ci ha scritto sopra, a pennarello: RICOSTRUZIONE DI UN PERCORSO.
CAT: Proiettore, cattedra, cartello in fondo. Qualcuno ha lasciato le istruzioni.
checkpoint
end

@aula_skip
end

@aula_unplugged_pc
: Il cavo di alimentazione è staccato dalla presa. Questo PC non si accende.
end

# Rientrando prima del sigillo torna al suo banco; la prima volta ci pensa l'arrivo.
@bia_enter_aula
if memory_aula -> aula_skip
if not seen_aula_arrival -> aula_skip
special bia_to_spot
end

@aula_board
if ex_aula_board -> aula_board_again
set ex_aula_board
: Una lavagna. Formule a metà, un paio di archi, una scritta che nessuno ha cancellato.
: In un angolo, in piccolo: "Non è un indizio. È la lezione di ieri."
CAT: Elettrotecnica. Non è roba vostra.
CAT: Infatti nemmeno la lezione lo era.
end

@aula_board_again
: Le formule sono ancora lì. Il gesso, un po' meno.
CAT: Se le fissi abbastanza, a un certo punto ti fissano loro.
end

@aula_projector
: LEZIONE 7 — ELECTRIC SYSTEMS FOR TRANSPORTATION.
: Sotto, a pennarello: RICOSTRUZIONE DI UN PERCORSO.
: "Attivare tutti gli otto PC contrassegnati, accanto al corridoio centrale. Gli altri sono scollegati."
: "Una fila alla volta: entrambi i PC contrassegnati prima di cambiare fila."
: "Il percorso viene verificato soltanto a completamento. I frammenti restano nascosti fino ad allora."
: "Il cerchio precede il triangolo. Tra le loro coppie passa esattamente un'altra coppia."
: In fondo alla slide: "Altri vincoli sulla cattedra e sul cartello all'ingresso."
if aula_errors >= 2 -> aula_projector_glitched
CAT: Nessuna legenda. Toccherà guardare i banchi.
end

@aula_projector_glitched
: Il disegno sotto il titolo è cambiato da quando il proiettore ha sfarfallato.
CAT: Adesso ha i colori dei monitor. E la freccia ha cambiato idea.
end

@aula_lectern
: Una cattedra. Il microfono è spento; il pennarello non ha il tappo.
: Sul piano c'è una nota: "La coppia col rombo viene dopo tutte le altre."
: "In ogni coppia, prima il PC col puntino vuoto, poi quello col puntino pieno."
: "Le lettere L e R indicano sinistra e destra GUARDANDO LA CATTEDRA."
CAT: Non chi fa lezione. Tu che la guardi.
end

@aula_sign
: L'AULA CHIUDE ALLE 20:00.
: Sotto: "File numerate dalla cattedra verso l'ingresso: 1, 2, 3, 4."
: A matita, sul bordo: "Il quadrato non apre e non chiude il percorso."
BIA: Già le otto?
BIA: In uni passiamo giornate a studiare, a parlare. Poi guardo l'ora ed è sera.
CAT: Gli orologi della stazione non possono prendersi la colpa anche qui.
end

@aula_poster
: Il logo di PoliNetwork su un poster: "ENTRA NEL TEAM IT DI POLINETWORK. LINK IN BIO!"
CAT: C'è un QR code. Non inquadrarlo.
BIA: Ormai lo sai a memoria.
CAT: Contro la mia volontà.
BIA: Ora fallo con la voce di Tommi nel video.
CAT: No.
end

@aula_sequence_wrong
inc aula_errors
call aula_reset_pcs
SYSTEM: PERCORSO INCOERENTE. PC SPENTI. RIPARTIRE DALL'INIZIO.
CAT: Nessuno ha perso il ricordo. Abbiamo perso il filo.
if aula_errors == 2 -> aula_slide_glitch
checkpoint
end

# Dopo due errori la slide si guasta: stessa regola, disegnata come la vedono i monitor.
@aula_slide_glitch
: Il proiettore sfarfalla. Quando si ferma, il disegno sotto il titolo non è più lo stesso.
CAT: Qualcuno ha messo le mani sulla slide. O l'ha solo guardata dall'altra parte.
checkpoint
end

@aula_reset_pcs
reset aula_step
clear aula_sequence_done
clear aula_bad_order
clear aula_pc_1L
clear aula_pc_1R
clear aula_pc_2L
clear aula_pc_2R
clear aula_pc_3L
clear aula_pc_3R
clear aula_pc_4L
clear aula_pc_4R
return

@aula_pc_check
if aula_step < 8 -> aula_skip
if aula_bad_order -> aula_sequence_wrong

@aula_sequence_complete
set aula_sequence_done
SYSTEM: PERCORSO COMPLETO.
: I frammenti, nell'ordine di accensione: IL POSTO È IN PENULTIMA FILA A DESTRA.
: Ora basta trovare quel banco. Puoi rileggere ogni frammento sul suo monitor.
CAT: Guardando la cattedra. Abbiamo stabilito una convenzione, usiamola.
checkpoint
end

@aula_wrong_place
: Non è questo il posto del ricordo.
: La frase dice: IN PENULTIMA FILA A DESTRA, guardando la cattedra.
CAT: Quattro file. La penultima non è l'ultima.
end

@aula_memory
: Ti fermi accanto al banco della terza fila, a destra del corridoio.
walk bia to tommi
: Bia ti prende la mano. Per un po' guarda solo il banco.
BIA: Sì. Era qui.
BIA: Non era nemmeno la nostra lezione.
BIA: Del prof non ho sentito una parola. I guess non stavo ascoltando lui.
: Restate in piedi accanto al banco. Il monitor ne illumina il bordo.
sfx kiss
special bia_heart
BIA: Mwah.
: Il gatto fissa il proiettore con molta attenzione.
CAT: Non ho visto niente.
sfx item
set memory_aula
: Hai trovato un FRAMMENTO DI MEMORIA: VICINO.
checkpoint
call bia_rejoin_later
end

@aula_memory_again
: Il banco della terza fila, a destra guardando la cattedra. Il monitor è ancora acceso.
BIA: Non serve rifare il percorso. Questo ce lo teniamo.
end

@bia_aula
call bia_return_things
choice
  "AIUTO" -> aula_bia_help
  "NOI DUE?" -> aula_bia_memory
  "RICOMINCIA" -> aula_bia_restart
  "CIAO" -> aula_skip

@aula_bia_help
if memory_aula -> aula_memory_again
if aula_sequence_done -> aula_bia_place_hint
if aula_errors >= 4 -> aula_hint_second
if heard_aula_hint -> aula_hint_second
set heard_aula_hint
BIA: Prima le forme sulle cornici. Ogni forma compare su due PC della stessa fila.
BIA: Le regole sono sparse: slide, nota sulla cattedra, bordo del cartello.
BIA: E quei puntini, uno vuoto e uno pieno, non sono due pixel mancanti.
checkpoint
end

@aula_bia_place_hint
BIA: La frase è completa. Adesso dobbiamo ritrovare quel banco.
BIA: Quattro file, contate dalla cattedra. La penultima è la terza.
BIA: A destra guardando la cattedra. Resta in piedi accanto al banco, basta quello.
end

@aula_hint_second
BIA: Tieni da parte la coppia che deve chiudere. Non può occupare lo spazio tra le altre due.
BIA: Incrocia quello spazio con la regola scritta sul cartello.
BIA: Poi trova le forme sui banchi. Per il primo PC di ogni coppia, guarda il puntino. Non il lato.
end

@aula_bia_memory
if memory_aula -> aula_memory_again
BIA: Non era la nostra lezione, ma siamo rimasti.
BIA: Prima ritroviamo il percorso. Poi ti faccio vedere una cosa.
end

@aula_bia_restart
if memory_aula -> aula_memory_again
call aula_reset_pcs
: Gli otto PC sono spenti. Puoi ricominciare il percorso.
checkpoint
end

@aula_desk_1L
if not seen_aula_arrival -> aula_arrival
call aula_mark_1L
if memory_aula -> aula_completed_1L
if aula_sequence_done -> aula_completed_1L
if aula_pc_1L -> aula_word_1L
if aula_step == 4 -> aula_accept_1L
set aula_bad_order

@aula_accept_1L
set aula_pc_1L
inc aula_step
sfx select
checkpoint

@aula_word_1L
: PC 1L: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_desk_1R
if not seen_aula_arrival -> aula_arrival
call aula_mark_1R
if memory_aula -> aula_completed_1R
if aula_sequence_done -> aula_completed_1R
if aula_pc_1R -> aula_word_1R
if aula_step == 5 -> aula_accept_1R
set aula_bad_order

@aula_accept_1R
set aula_pc_1R
inc aula_step
sfx select
checkpoint

@aula_word_1R
: PC 1R: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_desk_2L
if not seen_aula_arrival -> aula_arrival
call aula_mark_2L
if memory_aula -> aula_completed_2L
if aula_sequence_done -> aula_completed_2L
if aula_pc_2L -> aula_word_2L
if aula_step == 0 -> aula_accept_2L
set aula_bad_order

@aula_accept_2L
set aula_pc_2L
inc aula_step
sfx select
checkpoint

@aula_word_2L
: PC 2L: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_desk_2R
if not seen_aula_arrival -> aula_arrival
call aula_mark_2R
if memory_aula -> aula_completed_2R
if aula_sequence_done -> aula_completed_2R
if aula_pc_2R -> aula_word_2R
if aula_step == 1 -> aula_accept_2R
set aula_bad_order

@aula_accept_2R
set aula_pc_2R
inc aula_step
sfx select
checkpoint

@aula_word_2R
: PC 2R: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_desk_3L
if not seen_aula_arrival -> aula_arrival
call aula_mark_3L
if memory_aula -> aula_completed_3L
if aula_sequence_done -> aula_completed_3L
if aula_pc_3L -> aula_word_3L
if aula_step == 7 -> aula_accept_3L
set aula_bad_order

@aula_accept_3L
set aula_pc_3L
inc aula_step
sfx select
checkpoint

@aula_word_3L
: PC 3L: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_desk_3R
if not seen_aula_arrival -> aula_arrival
call aula_mark_3R
if memory_aula -> aula_completed_3R
if aula_sequence_done -> aula_completed_3R
if aula_pc_3R -> aula_word_3R
if aula_step == 6 -> aula_accept_3R
set aula_bad_order

@aula_accept_3R
set aula_pc_3R
inc aula_step
sfx select
checkpoint

@aula_word_3R
: PC 3R: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_desk_4L
if not seen_aula_arrival -> aula_arrival
call aula_mark_4L
if memory_aula -> aula_completed_4L
if aula_sequence_done -> aula_completed_4L
if aula_pc_4L -> aula_word_4L
if aula_step == 3 -> aula_accept_4L
set aula_bad_order

@aula_accept_4L
set aula_pc_4L
inc aula_step
sfx select
checkpoint

@aula_word_4L
: PC 4L: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_desk_4R
if not seen_aula_arrival -> aula_arrival
call aula_mark_4R
if memory_aula -> aula_completed_4R
if aula_sequence_done -> aula_completed_4R
if aula_pc_4R -> aula_word_4R
if aula_step == 2 -> aula_accept_4R
set aula_bad_order

@aula_accept_4R
set aula_pc_4R
inc aula_step
sfx select
checkpoint

@aula_word_4R
: PC 4R: ATTIVO. Frammento in attesa della verifica.
goto aula_pc_check

@aula_completed_1L
: PC 1L: "PENULTIMA".
if memory_aula -> aula_pcs_already_done
goto aula_wrong_place

@aula_completed_1R
: PC 1R: "FILA".
if memory_aula -> aula_pcs_already_done
goto aula_wrong_place

@aula_completed_2L
: PC 2L: "IL".
if memory_aula -> aula_pcs_already_done
goto aula_wrong_place

@aula_completed_2R
: PC 2R: "POSTO".
if memory_aula -> aula_pcs_already_done
goto aula_wrong_place

@aula_completed_3L
: PC 3L: "DESTRA".
if memory_aula -> aula_pcs_already_done
goto aula_wrong_place

@aula_completed_3R
: PC 3R: "A".
if memory_aula -> aula_memory_again
goto aula_memory

@aula_completed_4L
: PC 4L: "IN".
if memory_aula -> aula_pcs_already_done
goto aula_wrong_place

@aula_completed_4R
: PC 4R: "È".
if memory_aula -> aula_pcs_already_done
goto aula_wrong_place

@aula_pcs_already_done
: Il PC conserva il suo frammento. Il percorso è già completo.
CAT: Nessun esame supplementare. Per oggi.
end

# Le piccole marcature restano leggibili anche come testo, prima e dopo la verifica.

@aula_mark_1L
: Sulla cornice del PC: un triangolo. Accanto, un piccolo puntino vuoto.
return

@aula_mark_1R
: Sulla cornice del PC: un triangolo. Accanto, un piccolo puntino pieno.
return

@aula_mark_2L
: Sulla cornice del PC: un cerchio. Accanto, un piccolo puntino vuoto.
return

@aula_mark_2R
: Sulla cornice del PC: un cerchio. Accanto, un piccolo puntino pieno.
return

@aula_mark_3L
: Sulla cornice del PC: un rombo. Accanto, un piccolo puntino pieno.
return

@aula_mark_3R
: Sulla cornice del PC: un rombo. Accanto, un piccolo puntino vuoto.
return

@aula_mark_4L
: Sulla cornice del PC: un quadrato. Accanto, un piccolo puntino pieno.
return

@aula_mark_4R
: Sulla cornice del PC: un quadrato. Accanto, un piccolo puntino vuoto.
return
