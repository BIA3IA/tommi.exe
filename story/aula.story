# Memoria VICINO: le file si contano dalla cattedra; L/R guardando la cattedra.
# Soluzione univoca: file 2,4,1,3; comincia a sinistra e non attraversare il corridoio
# cambiando fila. Quindi 2L,2R,4R,4L,1L,1R,3R,3L; poi torna accanto a 3R.

@aula_arrival
if seen_aula_arrival -> aula_skip
set seen_aula_arrival
: Un'aula universitaria. La cattedra è davanti, l'ingresso alle tue spalle.
: Ogni banco ha un monitor. Il proiettore è già acceso.
CAT: Questa non è nemmeno la vostra lezione.
BIA: No.
CAT: Però vi ricordate benissimo dove eravate.
BIA: Più o meno. Quel giorno lui non dormiva da più di ventiquattr'ore.
CAT: Ottimo. Un testimone lucidissimo.
: La slide porta un titolo: RICOSTRUZIONE DI UN PERCORSO.
CAT: Proiettore, cattedra, cartello in fondo. Qualcuno ha lasciato le istruzioni.
checkpoint
end

@aula_skip
end

@aula_projector
: LEZIONE 7 — RICOSTRUZIONE DI UN PERCORSO.
: "Attivare tutti gli otto PC. Una fila alla volta: entrambi i PC prima di cambiare fila."
: "La terza fila viene dopo tutte le altre."
: "Tra la seconda fila e la prima passa esattamente un'altra fila. La seconda viene prima."
CAT: Bene. La prima non viene per prima.
: Una nota rimanda alla cattedra per la regola del corridoio.
end

@aula_lectern
: Una cattedra. Il microfono è spento; il pennarello non ha il tappo.
: Sul piano c'è una nota: "Inizia dal PC di sinistra della prima fila che hai dedotto."
: "Tra la fine di una fila e l'inizio della successiva non attraversare il corridoio."
: "Le lettere L e R indicano sinistra e destra GUARDANDO LA CATTEDRA."
CAT: Non chi fa lezione. Tu che la guardi.
end

@aula_sign
: L'AULA CHIUDE ALLE 20:00.
: Sotto: "File numerate dalla cattedra verso l'ingresso: 1, 2, 3, 4."
BIA: Già le otto?
BIA: In uni passiamo giornate a studiare, a parlare. Poi guardo l'ora ed è sera.
CAT: Gli orologi della stazione non possono prendersi la colpa anche qui.
end

@aula_poster
: Un poster: "ENTRA NEL TEAM IT DI POLINETWORK. LINK IN BIO!"
CAT: C'è un QR code. Non inquadrarlo.
BIA: Ormai lo sai a memoria.
CAT: Contro la mia volontà.
end

@aula_sequence_wrong
inc aula_errors
call aula_reset_pcs
SYSTEM: PERCORSO INCOERENTE. PC SPENTI. RIPARTIRE DALL'INIZIO.
CAT: Nessuno ha perso il ricordo. Abbiamo perso il filo.
checkpoint
end

@aula_reset_pcs
reset aula_step
clear aula_sequence_done
clear aula_pc_1L
clear aula_pc_1R
clear aula_pc_2L
clear aula_pc_2R
clear aula_pc_3L
clear aula_pc_3R
clear aula_pc_4L
clear aula_pc_4R
return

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
BIA: Era qui.
BIA: Il nostro primo bacio. Durante una lezione che non era nemmeno la nostra.
CAT: Un metodo discutibile per scegliere un'aula.
BIA: Lui non dormiva da più di ventiquattr'ore.
BIA: Però di questo ti ricordi.
: Resti in piedi accanto al banco. Il monitor ne illumina il bordo.
BIA: Quando ci siamo conosciuti, abbiamo parlato tantissimo.
BIA: Ti ascoltavo e pensavo: ma queste cose le faccio anch'io.
BIA: Mi hai aiutata a capire un sacco di cose su di me.
CAT: E adesso avete trovato anche un banco. Giornata produttiva.
BIA: Tommi nota le cose.
sfx kiss
BIA: Questa me la ricordo bene.
sfx item
set memory_aula
: Hai trovato un FRAMMENTO DI MEMORIA: VICINO.
checkpoint
end

@aula_memory_again
: Il banco del vostro primo bacio. Terza fila, a destra guardando la cattedra.
BIA: Non serve rifare il percorso. Questo ce lo teniamo.
end

@bia_aula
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
BIA: Ragiona sulle file prima che sui lati.
BIA: La terza è l'ultima; tra la seconda e la prima deve starne esattamente un'altra.
BIA: Poi guarda da che lato hai finito ogni coppia.
BIA: Non devi attraversare il corridoio per cominciare la successiva.
checkpoint
end

@aula_bia_place_hint
BIA: La frase è completa. Adesso dobbiamo ritrovare quel banco.
BIA: Quattro file, contate dalla cattedra. La penultima è la terza.
BIA: A destra guardando la cattedra. Resta in piedi accanto al banco, basta quello.
end

@aula_hint_second
BIA: Le file sono 2, 4, 1, 3. Parti a sinistra della fila 2.
BIA: Accendi 2L, 2R, poi 4R, 4L, poi 1L, 1R, infine 3R e 3L.
BIA: Le L e le R sono guardando la cattedra. Puoi prenderti tutto il tempo che vuoi.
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
if memory_aula -> aula_completed_1L
if aula_sequence_done -> aula_completed_1L
if aula_pc_1L -> aula_word_1L
if aula_step == 4 -> aula_accept_1L
goto aula_sequence_wrong

@aula_accept_1L
set aula_pc_1L
inc aula_step
sfx select
checkpoint

@aula_word_1L
: PC 1L: "PENULTIMA".
if aula_step >= 8 -> aula_sequence_complete
end

@aula_desk_1R
if not seen_aula_arrival -> aula_arrival
if memory_aula -> aula_completed_1R
if aula_sequence_done -> aula_completed_1R
if aula_pc_1R -> aula_word_1R
if aula_step == 5 -> aula_accept_1R
goto aula_sequence_wrong

@aula_accept_1R
set aula_pc_1R
inc aula_step
sfx select
checkpoint

@aula_word_1R
: PC 1R: "FILA".
if aula_step >= 8 -> aula_sequence_complete
end

@aula_desk_2L
if not seen_aula_arrival -> aula_arrival
if memory_aula -> aula_completed_2L
if aula_sequence_done -> aula_completed_2L
if aula_pc_2L -> aula_word_2L
if aula_step == 0 -> aula_accept_2L
goto aula_sequence_wrong

@aula_accept_2L
set aula_pc_2L
inc aula_step
sfx select
checkpoint

@aula_word_2L
: PC 2L: "IL".
if aula_step >= 8 -> aula_sequence_complete
end

@aula_desk_2R
if not seen_aula_arrival -> aula_arrival
if memory_aula -> aula_completed_2R
if aula_sequence_done -> aula_completed_2R
if aula_pc_2R -> aula_word_2R
if aula_step == 1 -> aula_accept_2R
goto aula_sequence_wrong

@aula_accept_2R
set aula_pc_2R
inc aula_step
sfx select
checkpoint

@aula_word_2R
: PC 2R: "POSTO".
if aula_step >= 8 -> aula_sequence_complete
end

@aula_desk_3L
if not seen_aula_arrival -> aula_arrival
if memory_aula -> aula_completed_3L
if aula_sequence_done -> aula_completed_3L
if aula_pc_3L -> aula_word_3L
if aula_step == 7 -> aula_accept_3L
goto aula_sequence_wrong

@aula_accept_3L
set aula_pc_3L
inc aula_step
sfx select
checkpoint

@aula_word_3L
: PC 3L: "DESTRA".
if aula_step >= 8 -> aula_sequence_complete
end

@aula_desk_3R
if not seen_aula_arrival -> aula_arrival
if memory_aula -> aula_completed_3R
if aula_sequence_done -> aula_completed_3R
if aula_pc_3R -> aula_word_3R
if aula_step == 6 -> aula_accept_3R
goto aula_sequence_wrong

@aula_accept_3R
set aula_pc_3R
inc aula_step
sfx select
checkpoint

@aula_word_3R
: PC 3R: "A".
if aula_step >= 8 -> aula_sequence_complete
end

@aula_desk_4L
if not seen_aula_arrival -> aula_arrival
if memory_aula -> aula_completed_4L
if aula_sequence_done -> aula_completed_4L
if aula_pc_4L -> aula_word_4L
if aula_step == 3 -> aula_accept_4L
goto aula_sequence_wrong

@aula_accept_4L
set aula_pc_4L
inc aula_step
sfx select
checkpoint

@aula_word_4L
: PC 4L: "IN".
if aula_step >= 8 -> aula_sequence_complete
end

@aula_desk_4R
if not seen_aula_arrival -> aula_arrival
if memory_aula -> aula_completed_4R
if aula_sequence_done -> aula_completed_4R
if aula_pc_4R -> aula_word_4R
if aula_step == 2 -> aula_accept_4R
goto aula_sequence_wrong

@aula_accept_4R
set aula_pc_4R
inc aula_step
sfx select
checkpoint

@aula_word_4R
: PC 4R: "È".
if aula_step >= 8 -> aula_sequence_complete
end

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
