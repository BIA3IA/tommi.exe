# Memory I, Biblioteca dei Nomi: STORIA.md §4

@library_arrival
if seen_library_arrival -> library_done
: Polvere. Scaffali altissimi. Un silenzio così denso che lo potresti archiviare.
LIBRARIAN: SHHHH.
CAT: Nessuno ha detto niente.
LIBRARIAN: Stavate pensando. Ad alta voce.
CAT: Non può sentire i pensieri.
LIBRARIAN: {shake}SHHHH.{/shake}
if not bia_following -> librarian_intro
BIA: Io mi metto sul tappeto. Boh, si legge meglio.
special bia_to_spot

@librarian_intro
LIBRARIAN: Benvenuti nella Biblioteca dei Nomi.
LIBRARIAN: Ogni nome appartiene a un libro.
LIBRARIAN: Qualcuno ha spostato il registro nero.
LIBRARIAN: Tre testimoni. Una contraddizione.
CAT: Fantastico. Scartoffie.
LIBRARIAN: Trovate la dichiarazione falsa e il registro è vostro.
# alla fine, così Bia (visible_if) compare sullo scaffale solo dopo la scena
set seen_library_arrival
end

@library_exit
if not memory_1 -> library_done
if seen_library_exit -> library_done
set seen_library_exit
LIBRARIAN: Già ve ne andate?
LIBRARIAN: Restituite pure i nomi che non vi servono.
CAT: Lui non ha nomi di scorta.
LIBRARIAN: Peccato. A qualcuno di noi farebbe comodo.
: Il Bibliotecario guarda il gatto. Solo per un attimo.
CAT: Porta. Subito.
end

@library_log
: Il registro degli accessi.
: 09:10 — ARCHIVIO APERTO
: 09:12 — INTERRUZIONE DI CORRENTE
: 09:15 — ARCHIVIO CHIUSO A CHIAVE
end

@library_note
: Una nota tecnica.
: Durante un'interruzione di corrente, la porta dell'archivio non può aprirsi.
: La serratura meccanica resta chiusa finché non torna la corrente.
end

@library_witness_a
: Testimone A, il Custode.
: "Sono entrato nell'archivio alle 09:10."
if not library_shelf_open -> library_done
: "Lo scaffale dei nomi l'ho spolverato io."
: "Il dorso rosso non era né il primo né l'ultimo. Questo me lo ricordo."
end

@library_witness_b
: Testimone B, l'Orologiaia.
: "Ho sentito aprirsi la porta dell'archivio alle 09:12."
if not library_shelf_open -> library_done
: "NIENTE DA DICHIARARE stava a sinistra di UNA VITA TRANQUILLA."
: "Vicini? Non saprei. Le distanze, come gli orari, sono un'opinione."
end

@library_witness_c
: Testimone C, il Bibliotecario.
: "Ho chiuso a chiave l'archivio alle 09:15."
if heard_witness_c -> library_witness_c_shelf
set heard_witness_c
LIBRARIAN: Sono un testimone affidabilissimo.
LIBRARIAN: Chieda a chiunque.
LIBRARIAN: Chieda a ME.
CAT: Non è così che funzionano i testimoni.

@library_witness_c_shelf
if not library_shelf_open -> library_done
: "Lo scaffale l'ho riordinato io. In ordine alfabetico. Non me ne pento."
end

@library_librarian
if not seen_library_arrival -> library_arrival
# i salvataggi di prima dello scaffale hanno memory_1 senza library_shelf_open
if not memory_1 -> librarian_menu
set library_shelf_open

@librarian_menu
choice
  "SO CHI MENTE." -> library_accuse [if not library_shelf_open]
  "I NOMI?" -> librarian_names
  "ALTRO…" -> librarian_menu_more
  "CIAO" -> librarian_bye

@librarian_menu_more
choice
  "IL GATTO?" -> librarian_cat
  "IL REGISTRO?" -> librarian_ledger
  "CIAO" -> librarian_bye

@librarian_names
if memory_1 -> librarian_names_solved
LIBRARIAN: Ogni nome appartiene a un libro.
LIBRARIAN: Il Suo, per esempio, è in prestito.
LIBRARIAN: Da restituire entro... vediamo...
LIBRARIAN: {p:400}Mai. Che fortuna.
goto librarian_menu

@librarian_names_solved
LIBRARIAN: Ha trovato la contraddizione.
LIBRARIAN: Uscendo, può prendere in prestito il silenzio.
goto librarian_menu

@librarian_cat
LIBRARIAN: Quale gatto?
CAT: Io.
LIBRARIAN: Non vedo nessun gatto. Vedo un oggetto non catalogato.
CAT: Sono PROPRIO qui.
LIBRARIAN: Essere qui non vuol dire essere schedati.
goto librarian_menu

@librarian_ledger
LIBRARIAN: Il registro nero è il nostro libro più importante.
LIBRARIAN: È quasi completamente vuoto.
LIBRARIAN: È questo che lo rende importante.
CAT: È questo che lo rende un quaderno.
goto librarian_menu

@librarian_bye
LIBRARIAN: Shhh. Arrivederci. Shhh.
end

@library_accuse
LIBRARIAN: Quale dichiarazione è impossibile?
# tmp_a: "almeno 2 errori", per far comparire l'aiuto (STORIA §12)
clear tmp_a
if library_errors < 2 -> library_accuse_choice
set tmp_a

@library_accuse_choice
choice
  "A: IL CUSTODE" -> library_accuse_wrong
  "B: L'OROLOGIAIA" -> library_accuse_right
  "C: IL BIBLIOTECARIO" -> library_accuse_wrong
  "CHIEDI AIUTO A BIA" -> library_accuse_help [if tmp_a]

@library_accuse_help
call library_hint
goto library_accuse_choice

@library_accuse_wrong
inc library_errors
CAT: Plausibile. Ma non impossibile.
CAT: Rileggi la nota tecnica.
end

@library_accuse_right
LIBRARIAN: Esatto.
LIBRARIAN: Un suono si può ricordare male.
LIBRARIAN: Una contraddizione è più difficile da nascondere.
CAT: Leggerissimamente sospetto.
CAT: Allora? Il registro?
LIBRARIAN: Ho detto che è vostro. Non ho detto quando.
LIBRARIAN: Qualcuno ha riordinato lo scaffale dei nomi. In ordine ALFABETICO.
CAT: Mostri.
LIBRARIAN: Rimettete i cinque libri al loro posto. Chiedete ai testimoni.
LIBRARIAN: E leggete. Tutto. Shhh.
set library_shelf_open
call shelf_alphabetical
checkpoint
end

# Aiuto di Bia a due livelli: il secondo dopo il primo (anche in una conversazione successiva)
# oppure subito dopo 4 errori
@library_hint
if library_errors >= 4 -> library_hint_second
if heard_library_hint -> library_hint_second
set heard_library_hint
BIA: Boh... io guarderei gli orari.
return

@library_hint_second
BIA: Se la porta non può aprirsi senza corrente, cosa non torna alle 09:12?
return

# Aiuto dello scaffale: prima la fonte, poi come incrociare gli indizi; mai l'ordine intero
@library_shelf_hint
if heard_shelf_hint -> library_shelf_hint_second
set heard_shelf_hint
BIA: Boh... il file sul leggio l'hai letto? Tutto tutto?
BIA: Io all'hackathon no. Gabri sì. Kind of per questo siamo andati fuori traccia.
return

@library_shelf_hint_second
BIA: Il file fissa un libro. Il fermalibri ne limita un altro ai due estremi.
BIA: Incrocia quel bordo con la testimonianza su NIENTE DA DICHIARARE.
BIA: Poi resta il dorso rosso: non può stare ai bordi, e il centro è già occupato. I guess.
return

@library_black_ledger
# dopo la soluzione si rilegge la frase: return senza chiamante chiude lo script
if memory_1 -> library_ledger_words
if ex_library_black_ledger -> library_black_ledger_again
set ex_library_black_ledger
: Il registro nero. Chiuso da un lucchetto a forma di punto interrogativo.
CAT: Si dà delle arie. Si vede.
end

@library_black_ledger_again
: Bussi. Non risponde.
CAT: Maleducato. Un po' mi piace.
end

@library_ledger_words
: "Un nome non basta a dire a chi appartieni."
: "Certe cose ricevono un nome solo dopo essere state trovate."
CAT: Che libro stupido.
CAT: ...Possiamo andare?
return

@library_bia
if bia_met_library -> bia_library_menu
set bia_met_library
CAT: Leggi per terra?
BIA: Boh. Il tappeto è comodo.
CAT: Non è così che funziona "comodo".
BIA: Fai il vocabolario, adesso?
CAT: Imparo. Da voi due. Purtroppo.

@bia_library_menu
choice
  "AIUTO" -> bia_library_help
  "COSA LEGGI?" -> bia_library_reading
  "COME VA?" -> bia_library_down
  "CIAO" -> bia_library_bye

@bia_library_help
if memory_1 -> bia_library_cart_help
if library_shelf_open -> bia_library_shelf_help
call library_hint
goto bia_library_menu

@bia_library_shelf_help
call library_shelf_hint
goto bia_library_menu

@bia_library_cart_help
if library_bookmark -> bia_library_all_done
BIA: Uno di quei libri è in vacanza.
BIA: Forse va dove c'è il tempo.
goto bia_library_menu

@bia_library_all_done
BIA: Hai già fatto. Bravo.
goto bia_library_menu

@bia_library_reading
BIA: Un libro senza titolo.
BIA: È bellissimo.
CAT: È bianco. Lo vedo da qui.
BIA: Sì. Finale aperto.
goto bia_library_menu

@bia_library_down
BIA: Bene.
BIA: Da qui vedo tutto.
BIA: Anche te che leggi ogni cosa due volte.
CAT: È scrupoloso.
BIA: Lo so. Mi piace.
goto bia_library_menu

@bia_library_bye
BIA: Ciao. Io resto a leggere.
end

@library_shelf_names
if ex_library_shelf_names -> library_shelf_names_again
set ex_library_shelf_names
: File e file di libri. Su ogni dorso c'è un nome.
: Il tuo non c'è. Hai controllato lo stesso.
CAT: Controllano tutti.
end

@library_shelf_names_again
: Un libro si chiama ERMENEGILDO. È sottilissimo.
CAT: Ermenegildo ha avuto una vita tranquilla.
end

@library_catalogue
: Uno schedario. Cassettini dalla A alla Z.

@library_catalogue_drawers
choice
  "T" -> library_catalogue_t
  "B" -> library_catalogue_b
  "G" -> library_catalogue_g
  "CHIUDI" -> library_done

@library_catalogue_t
: TOMMI. Vedi: UTENTE. Vedi anche: BIA.
goto library_catalogue_drawers

@library_catalogue_b
: BIA. La scheda non c'è. Al suo posto, un biglietto:
: "Torno subito. Forse."
goto library_catalogue_drawers

@library_catalogue_g
if ex_library_catalogue_c -> library_catalogue_g_card
set ex_library_catalogue_c
inc cat_clues

@library_catalogue_g_card
: GATTO. Nessuna voce.
: Solo una scheda vuota, con una minuscola impronta in un angolo.
CAT: Refuso.
CAT: Tutto il cassetto è un refuso.
goto library_catalogue_drawers

@library_return_slot
if ex_library_return_slot -> library_return_slot_again
set ex_library_return_slot
inc cat_clues
: Una fessura d'ottone. RESTITUIRE QUI I NOMI.
: C'è un foglietto incastrato.
: "RESTITUITO: 1 NOME. CONDIZIONI: MAI USATO."
: "MOTIVO: NON È VENUTO NESSUNO."
CAT: {p:400}...
CAT: Scartoffie tristi. Avanti.
goto library_return_slot_shelf

@library_return_slot_again
: Il foglietto non c'è più. Qualcuno se l'è ripreso.
CAT: Non guardare me. Io non ho tasche.

@library_return_slot_shelf
if not library_shelf_open -> library_done
: In fondo alla fessura c'è una ricevuta nuova.
: "RESTITUIRE ENTRO MAI: va rimesso a destra di YOGA PER GATTI INESISTENTI."
: "Non per forza accanto. Basta a destra."
end

@library_bookend
if ex_library_bookend -> library_bookend_again
set ex_library_bookend
: Un vecchio componente elettronico, usato come fermalibri. Ronza piano.
CAT: Qui anche i mobili sono computer.
BIA: Non buttarlo. Può servire.
CAT: A COSA?
BIA: Boh.
goto library_bookend_shelf

@library_bookend_again
: Ronza un motivetto. Un po' stonato.
CAT: Non incoraggiarlo.

@library_bookend_shelf
if not library_shelf_open -> library_done
: Sotto c'è un biglietto: "UNA VITA TRANQUILLA si appoggia a un fermalibri."
: "Uno dei due. Ce n'è un altro all'altro capo dello scaffale."
CAT: Una vita tranquilla, appoggiata a un ferro che ronza. Certo.
end

# Il gatto di ogni stanza ha il suo ingresso: uno script non sa in che stanza sta.
@cat_interact_library
choice
  "PARLA" -> cat_talk_library
  "ACCAREZZA" -> cat_pet

@cat_talk_library
CAT: Libri. Libri dappertutto.
CAT: Sai quanti hanno un gatto in copertina?
CAT: Nessuno. Ho controllato. Che maleducati.
end

@library_cart
: Un carrello di libri. L'etichetta dice: DA RIMETTERE A POSTO — NOMI.
if library_bookmark -> library_done
LIBRARIAN: Uno di questi libri non c'entra niente.
LIBRARIAN: Mi tormenta da un secolo.
CAT: Hai provato a spostarlo?
LIBRARIAN: Vorrebbe dire ammettere che esiste.
choice
  "COME DARE UN NOME A UNA STELLA" -> library_cart_star
  "BREVE STORIA DEGLI OROLOGI" -> library_cart_clocks
  "NOMI PER COSE PICCOLE E SCURE" -> library_cart_dark
  "LASCIA STARE" -> library_cart_leave

@library_cart_star
LIBRARIAN: Le stelle hanno un nome. Alcune ne hanno due. Resta qui.
end

@library_cart_dark
CAT: Quello lascialo stare.
LIBRARIAN: Il gatto ha ragione. È inquietante, ma ha ragione.
: Lo sfogli. Tutte le pagine sono bianche. La prima ha un'orecchia d'asino.
CAT: Di gatto, semmai. Vabbè. Rimettilo a posto.
end

@library_cart_clocks
LIBRARIAN: Ma certo. Gli orologi vanno con il TEMPO.
LIBRARIAN: Presto servirà a qualcuno.
: Ti porge un segnalibro. Sopra c'è una piccola impronta.
sfx item
set library_bookmark
CAT: È una macchia.
CAT: Una macchia con le dita.
end

@library_cart_leave
LIBRARIAN: Sì. Lo lasci lì. Lo lasci lì per un altro secolo.
end

@library_done
end

# Rientrando prima del sigillo torna sul suo tappeto; la prima volta ci pensa l'arrivo.
@bia_enter_library
if memory_1 -> library_done
if not seen_library_arrival -> library_done
special bia_to_spot
end

# Scaffale dei nomi (STORIA.md §4, espansione v2). Si apre dopo il "chi mente";
# memory_1 arriva solo con i cinque libri in ordine: N, A, Y, R, U.
@library_name_shelf
if memory_1 -> library_name_shelf_done
if library_shelf_open -> library_name_shelf_open
: Cinque libri in fila. Una targhetta dice: IN RIORDINO.
CAT: Non toccare. Qui pure la polvere ha un numero di catalogo.
end

@library_name_shelf_done
: NIENTE, ALMANACCO, YOGA, RESTITUIRE, UNA VITA. N, A, Y, R, U.
CAT: Il tuo server, in biblioteca. Ever so slightly inquietante.
end

@library_name_shelf_open
reset shelf_hand
reset shelf_dest
choice
  "SCAMBIA DUE LIBRI" -> shelf_pick_menu
  "LEGGI I DORSI" -> shelf_read
  "CHIUDI" -> library_done

@shelf_pick_menu
choice
  "1 (A SINISTRA)" -> shelf_pick_1
  "2" -> shelf_pick_2
  "3" -> shelf_pick_3
  "4, 5…" -> shelf_pick_menu_more

@shelf_pick_menu_more
choice
  "4" -> shelf_pick_4
  "5 (A DESTRA)" -> shelf_pick_5
  "1, 2, 3…" -> shelf_pick_menu
  "LASCIA STARE" -> library_name_shelf_open

@shelf_read
: Da sinistra a destra:
call shelf_get_1
call shelf_say_title
call shelf_get_2
call shelf_say_title
call shelf_get_3
call shelf_say_title
call shelf_get_4
call shelf_say_title
call shelf_get_5
call shelf_say_title
goto library_name_shelf_open

@shelf_took
call shelf_hand_get
call shelf_say_took
goto shelf_pick_menu

@shelf_swap
call shelf_hand_get
call shelf_dest_get2
if shelf_tmp == 1 -> shelf_same_1
if shelf_tmp == 2 -> shelf_same_2
if shelf_tmp == 3 -> shelf_same_3
if shelf_tmp == 4 -> shelf_same_4
goto shelf_same_5

@shelf_same_1
if shelf_tmp2 == 1 -> shelf_put_back
goto shelf_do_swap

@shelf_same_2
if shelf_tmp2 == 2 -> shelf_put_back
goto shelf_do_swap

@shelf_same_3
if shelf_tmp2 == 3 -> shelf_put_back
goto shelf_do_swap

@shelf_same_4
if shelf_tmp2 == 4 -> shelf_put_back
goto shelf_do_swap

@shelf_same_5
if shelf_tmp2 == 5 -> shelf_put_back
goto shelf_do_swap

@shelf_put_back
: Lo rimetti dov'era.
goto library_name_shelf_open

@shelf_do_swap
call shelf_hand_put2
call shelf_dest_put
call shelf_say_swap
reset shelf_hand
reset shelf_dest
checkpoint
if shelf_1 != 1 -> library_name_shelf_open
if shelf_2 != 2 -> library_name_shelf_open
if shelf_3 != 3 -> library_name_shelf_open
if shelf_4 != 4 -> library_name_shelf_open
if shelf_5 != 5 -> library_name_shelf_open

@library_shelf_solved
: L'ultimo libro scivola al suo posto. Clic.
: Sui dorsi, da sinistra: N, A, Y, R, U.
CAT: NAYRU. Come il tuo server.
CAT: Hai messo in ordine una biblioteca per scrivere il nome di un computer. Tipico.
LIBRARIAN: Ordine ripristinato. Shhh.
: Il registro nero si apre. Le pagine sono vuote, tranne una frase.
call library_ledger_words
sfx item
set memory_1
: Hai trovato un FRAMMENTO DI MEMORIA: NOME.
checkpoint
if not bia_met -> library_done
BIA: Chiudo il libro. Ormai è tutto in ordine. Kind of.
walk bia to tommi
call bia_rejoin
end

@library_instructions
: Un leggio. Sopra, un file stampato: ISTRUZIONI_BIBLIOTECA.txt
: 41 pagine. Corpo 8. Nessuna figura.
CAT: Nessuno legge queste cose. Nessuno.
choice
  "LEGGI TUTTO" -> library_instructions_read
  "SALTA ALLA FINE" -> library_instructions_skip
  "LASCIA STARE" -> library_instructions_leave

# L'indizio decisivo (6.2) sta in mezzo apposta: chi salta, lo perde.
@library_instructions_read
: 1.1 La Biblioteca dei Nomi è aperta dalle 9:00 alle 9:00.
: 1.2 Il silenzio è obbligatorio. Anche quello dei pensieri.
: 1.3 I pensieri ad alta voce vanno segnalati al Bibliotecario.
: 2.1 I nomi in prestito si restituiscono integri, senza soprannomi aggiunti.
: 2.2 Un nome smarrito resta smarrito finché qualcuno non lo trova.
: 3.1 Le scale sono vietate. Chi è già in alto ci resta.
: 4.1 È vietato dare un nome ai gatti. Anche a quelli non catalogati.
CAT: Hm.
: 5.1 Le pagine bianche non si leggono ad alta voce.
: 6.1 Lo scaffale dei nomi non va mai riordinato in ordine alfabetico.
: 6.2 YOGA PER GATTI INESISTENTI va al centro esatto dello scaffale.
: 6.3 Come ogni gatto, del resto: si mette sempre in mezzo.
: 7.1 Gli orologi della biblioteca sono decorativi. Anche quelli che funzionano.
: 8.1 Le istruzioni vanno lette per intero prima di ogni attività.
: 8.2 Nessuno lo fa.
: 9.1 Sono vietati i commenti del gatto.
CAT: ...
: 10.1 Fine. Grazie per l'attenzione. Ne dubitiamo.
CAT: L'hai letto tutto. Pure i numeri.
CAT: Gabri sarebbe fiero. Io sono solo stanco.
end

@library_instructions_skip
: Pagina 41. "10.1 Fine. Grazie per l'attenzione. Ne dubitiamo."
CAT: Gabri l'avrebbe letto.
CAT: Tutto. Con l'evidenziatore.
end

@library_instructions_leave
CAT: Saggio. Da un file di istruzioni non è mai uscito niente di buono.
CAT: Tranne, di solito, la risposta.
end

# Meccanica dello scaffale: gli script hanno solo reset e inc, quindi copiare un contatore
# vuol dire contarlo a mano. shelf_tmp e shelf_tmp2 tengono i due libri durante lo scambio.
@shelf_alphabetical
# A, I, N, R, U
reset shelf_1
inc shelf_1
inc shelf_1
reset shelf_2
inc shelf_2
inc shelf_2
inc shelf_2
reset shelf_3
inc shelf_3
reset shelf_4
inc shelf_4
inc shelf_4
inc shelf_4
inc shelf_4
reset shelf_5
inc shelf_5
inc shelf_5
inc shelf_5
inc shelf_5
inc shelf_5
return

@shelf_pick_1
if shelf_hand > 0 -> shelf_dest_1
reset shelf_hand
inc shelf_hand
goto shelf_took

@shelf_dest_1
reset shelf_dest
inc shelf_dest
goto shelf_swap

@shelf_pick_2
if shelf_hand > 0 -> shelf_dest_2
reset shelf_hand
inc shelf_hand
inc shelf_hand
goto shelf_took

@shelf_dest_2
reset shelf_dest
inc shelf_dest
inc shelf_dest
goto shelf_swap

@shelf_pick_3
if shelf_hand > 0 -> shelf_dest_3
reset shelf_hand
inc shelf_hand
inc shelf_hand
inc shelf_hand
goto shelf_took

@shelf_dest_3
reset shelf_dest
inc shelf_dest
inc shelf_dest
inc shelf_dest
goto shelf_swap

@shelf_pick_4
if shelf_hand > 0 -> shelf_dest_4
reset shelf_hand
inc shelf_hand
inc shelf_hand
inc shelf_hand
inc shelf_hand
goto shelf_took

@shelf_dest_4
reset shelf_dest
inc shelf_dest
inc shelf_dest
inc shelf_dest
inc shelf_dest
goto shelf_swap

@shelf_pick_5
if shelf_hand > 0 -> shelf_dest_5
reset shelf_hand
inc shelf_hand
inc shelf_hand
inc shelf_hand
inc shelf_hand
inc shelf_hand
goto shelf_took

@shelf_dest_5
reset shelf_dest
inc shelf_dest
inc shelf_dest
inc shelf_dest
inc shelf_dest
inc shelf_dest
goto shelf_swap

@shelf_hand_get
if shelf_hand == 1 -> shelf_get_1
if shelf_hand == 2 -> shelf_get_2
if shelf_hand == 3 -> shelf_get_3
if shelf_hand == 4 -> shelf_get_4
goto shelf_get_5

@shelf_dest_get2
if shelf_dest == 1 -> shelf_get2_1
if shelf_dest == 2 -> shelf_get2_2
if shelf_dest == 3 -> shelf_get2_3
if shelf_dest == 4 -> shelf_get2_4
goto shelf_get2_5

@shelf_hand_put2
if shelf_hand == 1 -> shelf_put2_1
if shelf_hand == 2 -> shelf_put2_2
if shelf_hand == 3 -> shelf_put2_3
if shelf_hand == 4 -> shelf_put2_4
goto shelf_put2_5

@shelf_dest_put
if shelf_dest == 1 -> shelf_put_1
if shelf_dest == 2 -> shelf_put_2
if shelf_dest == 3 -> shelf_put_3
if shelf_dest == 4 -> shelf_put_4
goto shelf_put_5

@shelf_get_1
reset shelf_tmp
inc shelf_tmp
if shelf_1 == 1 -> shelf_ret
inc shelf_tmp
if shelf_1 == 2 -> shelf_ret
inc shelf_tmp
if shelf_1 == 3 -> shelf_ret
inc shelf_tmp
if shelf_1 == 4 -> shelf_ret
inc shelf_tmp
return

@shelf_get2_1
reset shelf_tmp2
inc shelf_tmp2
if shelf_1 == 1 -> shelf_ret
inc shelf_tmp2
if shelf_1 == 2 -> shelf_ret
inc shelf_tmp2
if shelf_1 == 3 -> shelf_ret
inc shelf_tmp2
if shelf_1 == 4 -> shelf_ret
inc shelf_tmp2
return

@shelf_put_1
reset shelf_1
inc shelf_1
if shelf_tmp == 1 -> shelf_ret
inc shelf_1
if shelf_tmp == 2 -> shelf_ret
inc shelf_1
if shelf_tmp == 3 -> shelf_ret
inc shelf_1
if shelf_tmp == 4 -> shelf_ret
inc shelf_1
return

@shelf_put2_1
reset shelf_1
inc shelf_1
if shelf_tmp2 == 1 -> shelf_ret
inc shelf_1
if shelf_tmp2 == 2 -> shelf_ret
inc shelf_1
if shelf_tmp2 == 3 -> shelf_ret
inc shelf_1
if shelf_tmp2 == 4 -> shelf_ret
inc shelf_1
return

@shelf_get_2
reset shelf_tmp
inc shelf_tmp
if shelf_2 == 1 -> shelf_ret
inc shelf_tmp
if shelf_2 == 2 -> shelf_ret
inc shelf_tmp
if shelf_2 == 3 -> shelf_ret
inc shelf_tmp
if shelf_2 == 4 -> shelf_ret
inc shelf_tmp
return

@shelf_get2_2
reset shelf_tmp2
inc shelf_tmp2
if shelf_2 == 1 -> shelf_ret
inc shelf_tmp2
if shelf_2 == 2 -> shelf_ret
inc shelf_tmp2
if shelf_2 == 3 -> shelf_ret
inc shelf_tmp2
if shelf_2 == 4 -> shelf_ret
inc shelf_tmp2
return

@shelf_put_2
reset shelf_2
inc shelf_2
if shelf_tmp == 1 -> shelf_ret
inc shelf_2
if shelf_tmp == 2 -> shelf_ret
inc shelf_2
if shelf_tmp == 3 -> shelf_ret
inc shelf_2
if shelf_tmp == 4 -> shelf_ret
inc shelf_2
return

@shelf_put2_2
reset shelf_2
inc shelf_2
if shelf_tmp2 == 1 -> shelf_ret
inc shelf_2
if shelf_tmp2 == 2 -> shelf_ret
inc shelf_2
if shelf_tmp2 == 3 -> shelf_ret
inc shelf_2
if shelf_tmp2 == 4 -> shelf_ret
inc shelf_2
return

@shelf_get_3
reset shelf_tmp
inc shelf_tmp
if shelf_3 == 1 -> shelf_ret
inc shelf_tmp
if shelf_3 == 2 -> shelf_ret
inc shelf_tmp
if shelf_3 == 3 -> shelf_ret
inc shelf_tmp
if shelf_3 == 4 -> shelf_ret
inc shelf_tmp
return

@shelf_get2_3
reset shelf_tmp2
inc shelf_tmp2
if shelf_3 == 1 -> shelf_ret
inc shelf_tmp2
if shelf_3 == 2 -> shelf_ret
inc shelf_tmp2
if shelf_3 == 3 -> shelf_ret
inc shelf_tmp2
if shelf_3 == 4 -> shelf_ret
inc shelf_tmp2
return

@shelf_put_3
reset shelf_3
inc shelf_3
if shelf_tmp == 1 -> shelf_ret
inc shelf_3
if shelf_tmp == 2 -> shelf_ret
inc shelf_3
if shelf_tmp == 3 -> shelf_ret
inc shelf_3
if shelf_tmp == 4 -> shelf_ret
inc shelf_3
return

@shelf_put2_3
reset shelf_3
inc shelf_3
if shelf_tmp2 == 1 -> shelf_ret
inc shelf_3
if shelf_tmp2 == 2 -> shelf_ret
inc shelf_3
if shelf_tmp2 == 3 -> shelf_ret
inc shelf_3
if shelf_tmp2 == 4 -> shelf_ret
inc shelf_3
return

@shelf_get_4
reset shelf_tmp
inc shelf_tmp
if shelf_4 == 1 -> shelf_ret
inc shelf_tmp
if shelf_4 == 2 -> shelf_ret
inc shelf_tmp
if shelf_4 == 3 -> shelf_ret
inc shelf_tmp
if shelf_4 == 4 -> shelf_ret
inc shelf_tmp
return

@shelf_get2_4
reset shelf_tmp2
inc shelf_tmp2
if shelf_4 == 1 -> shelf_ret
inc shelf_tmp2
if shelf_4 == 2 -> shelf_ret
inc shelf_tmp2
if shelf_4 == 3 -> shelf_ret
inc shelf_tmp2
if shelf_4 == 4 -> shelf_ret
inc shelf_tmp2
return

@shelf_put_4
reset shelf_4
inc shelf_4
if shelf_tmp == 1 -> shelf_ret
inc shelf_4
if shelf_tmp == 2 -> shelf_ret
inc shelf_4
if shelf_tmp == 3 -> shelf_ret
inc shelf_4
if shelf_tmp == 4 -> shelf_ret
inc shelf_4
return

@shelf_put2_4
reset shelf_4
inc shelf_4
if shelf_tmp2 == 1 -> shelf_ret
inc shelf_4
if shelf_tmp2 == 2 -> shelf_ret
inc shelf_4
if shelf_tmp2 == 3 -> shelf_ret
inc shelf_4
if shelf_tmp2 == 4 -> shelf_ret
inc shelf_4
return

@shelf_get_5
reset shelf_tmp
inc shelf_tmp
if shelf_5 == 1 -> shelf_ret
inc shelf_tmp
if shelf_5 == 2 -> shelf_ret
inc shelf_tmp
if shelf_5 == 3 -> shelf_ret
inc shelf_tmp
if shelf_5 == 4 -> shelf_ret
inc shelf_tmp
return

@shelf_get2_5
reset shelf_tmp2
inc shelf_tmp2
if shelf_5 == 1 -> shelf_ret
inc shelf_tmp2
if shelf_5 == 2 -> shelf_ret
inc shelf_tmp2
if shelf_5 == 3 -> shelf_ret
inc shelf_tmp2
if shelf_5 == 4 -> shelf_ret
inc shelf_tmp2
return

@shelf_put_5
reset shelf_5
inc shelf_5
if shelf_tmp == 1 -> shelf_ret
inc shelf_5
if shelf_tmp == 2 -> shelf_ret
inc shelf_5
if shelf_tmp == 3 -> shelf_ret
inc shelf_5
if shelf_tmp == 4 -> shelf_ret
inc shelf_5
return

@shelf_put2_5
reset shelf_5
inc shelf_5
if shelf_tmp2 == 1 -> shelf_ret
inc shelf_5
if shelf_tmp2 == 2 -> shelf_ret
inc shelf_5
if shelf_tmp2 == 3 -> shelf_ret
inc shelf_5
if shelf_tmp2 == 4 -> shelf_ret
inc shelf_5
return

@shelf_ret
return

@shelf_say_title
if shelf_tmp == 1 -> shelf_say_title_1
if shelf_tmp == 2 -> shelf_say_title_2
if shelf_tmp == 3 -> shelf_say_title_3
if shelf_tmp == 4 -> shelf_say_title_4
goto shelf_say_title_5

@shelf_say_title_1
: NIENTE DA DICHIARARE. Dorso blu, sottilissimo.
return

@shelf_say_title_2
: ALMANACCO DEI RITARDI. Dorso rosso. È arrivato tardi anche qui.
return

@shelf_say_title_3
: YOGA PER GATTI INESISTENTI. Dorso nero.
return

@shelf_say_title_4
: RESTITUIRE ENTRO MAI. Dorso verde. Mai restituito, infatti.
return

@shelf_say_title_5
: UNA VITA TRANQUILLA. Dorso giallo. La biografia di Ermenegildo.
return

@shelf_say_took
if shelf_tmp == 1 -> shelf_say_took_1
if shelf_tmp == 2 -> shelf_say_took_2
if shelf_tmp == 3 -> shelf_say_took_3
if shelf_tmp == 4 -> shelf_say_took_4
goto shelf_say_took_5

@shelf_say_took_1
: Sfili NIENTE DA DICHIARARE. Con quale lo scambi?
return

@shelf_say_took_2
: Sfili ALMANACCO DEI RITARDI. Con quale lo scambi?
return

@shelf_say_took_3
: Sfili YOGA PER GATTI INESISTENTI. Con quale lo scambi?
return

@shelf_say_took_4
: Sfili RESTITUIRE ENTRO MAI. Con quale lo scambi?
return

@shelf_say_took_5
: Sfili UNA VITA TRANQUILLA. Con quale lo scambi?
return

@shelf_say_swap
if shelf_tmp2 == 1 -> shelf_say_swap_1
if shelf_tmp2 == 2 -> shelf_say_swap_2
if shelf_tmp2 == 3 -> shelf_say_swap_3
if shelf_tmp2 == 4 -> shelf_say_swap_4
goto shelf_say_swap_5

@shelf_say_swap_1
: Lo scambi con NIENTE DA DICHIARARE.
return

@shelf_say_swap_2
: Lo scambi con ALMANACCO DEI RITARDI.
return

@shelf_say_swap_3
: Lo scambi con YOGA PER GATTI INESISTENTI.
return

@shelf_say_swap_4
: Lo scambi con RESTITUIRE ENTRO MAI.
return

@shelf_say_swap_5
: Lo scambi con UNA VITA TRANQUILLA.
return
