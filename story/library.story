# Memory I, Biblioteca dei Nomi: STORIA.md §4

@library_arrival
if seen_library_arrival -> library_done
: Polvere. Scaffali altissimi. Un silenzio così denso che lo potresti archiviare.
LIBRARIAN: SHHHH.
CAT: Nessuno ha detto niente.
LIBRARIAN: Stavate pensando. Ad alta voce.
CAT: Non può sentire i pensieri.
LIBRARIAN: {shake}SHHHH.{/shake}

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
end

@library_witness_b
: Testimone B, l'Orologiaia.
: "Ho sentito aprirsi la porta dell'archivio alle 09:12."
end

@library_witness_c
: Testimone C, il Bibliotecario.
: "Ho chiuso a chiave l'archivio alle 09:15."
if heard_witness_c -> library_done
set heard_witness_c
LIBRARIAN: Sono un testimone affidabilissimo.
LIBRARIAN: Chieda a chiunque.
LIBRARIAN: Chieda a ME.
CAT: Non è così che funzionano i testimoni.
end

@library_librarian
if not seen_library_arrival -> library_arrival

@librarian_menu
choice
  "SO CHI MENTE." -> library_accuse [if not memory_1]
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
: Il registro si apre. Le pagine sono vuote, tranne una frase.
call library_ledger_words
sfx item
set memory_1
: Hai trovato un FRAMMENTO DI MEMORIA: NOME.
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
CAT: Come hai fatto ad arrivare LASSÙ?
BIA: Boh.
CAT: Non c'è una scala.
BIA: Lo so. Era più comodo così.
CAT: Non è così che funziona "comodo".
BIA: Fai il vocabolario, adesso?
CAT: Imparo. Da voi due. Purtroppo.

@bia_library_menu
choice
  "AIUTO" -> bia_library_help
  "COSA LEGGI?" -> bia_library_reading
  "SCENDI?" -> bia_library_down
  "CIAO" -> bia_library_bye

@bia_library_help
if memory_1 -> bia_library_cart_help
call library_hint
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
BIA: No.
BIA: Da qui vedo tutto.
BIA: Anche te che leggi ogni cosa due volte.
CAT: È scrupoloso.
BIA: Lo so. Mi piace.
goto bia_library_menu

@bia_library_bye
BIA: Ciao. Io resto in alto.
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
: TOMMI. Vedi: UTENTE. Vedi anche: DETECTIVE (NON PAGATO).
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
end

@library_return_slot_again
: Il foglietto non c'è più. Qualcuno se l'è ripreso.
CAT: Non guardare me. Io non ho tasche.
end

@library_bookend
if ex_library_bookend -> library_bookend_again
set ex_library_bookend
: Un vecchio componente elettronico, usato come fermalibri. Ronza piano.
CAT: Qui anche i mobili sono computer.
BIA: Non buttarlo. Può servire.
CAT: A COSA?
BIA: Boh.
end

@library_bookend_again
: Ronza un motivetto. Un po' stonato.
CAT: Non incoraggiarlo.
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
