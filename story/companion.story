# Companion Mode: menu e battute. Gli occhi li disegna CompanionRoom.
# Le battute casuali sono le etichette companion_line_N (N da 1 in su, senza buchi).

# Niente CHIUDI: nel companion il tasto B chiude qualsiasi menu.
@companion_menu
EYES: Sì?
choice
  "PARLA" -> companion_talk
  "BIA" -> companion_bia
  "MEMORIE" -> companion_memories
  "TORNA NEL GIOCO" -> companion_visit
  "AUDIO" -> companion_sound
  "DISEGNI" -> companion_drawings
  "RIGIOCA" -> companion_replay
  "DEEP SLEEP" -> companion_sleep

@companion_drawings
special postit_album
end

@companion_talk
special chatter
end

@companion_bia
choice
  "CHIEDI UN BACINO" -> companion_kiss
  "INDIETRO" -> companion_close

@companion_kiss
special kiss
sfx kiss
BIA: Mwah. ♡
EYES: ...Anche a me?
BIA: Anche a te.
EYES: Kind of. {p:400}...Ok, sì.
end

@companion_memories
show image pink_cat_notes 128 40

@companion_memories_drawing
: I due gattini sui post-it rosa.
hide image
if not kuromi_kept -> companion_memories_fragments
show image pink_kuromi_note 176 32
: Kuromi. Sei tornato a prenderla.
hide image

@companion_memories_fragments
: FRAMMENTI DI MEMORIA: NOME, TEMPO, VICINO, VERITÀ.
if not library_bookmark -> companion_memories_ticket
: Un segnalibro con una macchia a forma di zampa.

@companion_memories_ticket
if not station_ticket -> companion_close
: Un biglietto. Destinazione: CASA.
end

@companion_sound
special toggle_sound
: Audio cambiato.
end

@companion_replay
EYES: Vuoi rigiocare la storia dall'inizio?
EYES: Io resto qui. E il nome pure.
choice
  "RIGIOCA" -> companion_replay_yes
  "NO" -> companion_close

@companion_replay_yes
EYES: Ok. Ci vediamo alla porta.
special replay
end

@companion_sleep
EYES: Vado a dormire? Sicuro?
EYES: Per svegliarmi tieni premuto MENU per 3 secondi.
choice
  "NO" -> companion_close
  "DORMI" -> companion_sleep_yes

@companion_sleep_yes
EYES: Buonanotte.
special deep_sleep
end

@companion_close
end

@companion_visit
EYES: Vai pure a fare un giro. Io resto qui.
EYES: Per tornare da me, la porta grande. Lo sai.
special visit
end

# Carezze (B o il dito strofinato sugli occhi): ogni tanto un commento, e i traguardi.
@companion_pet_1
EYES: Mrr.
end

@companion_pet_2
EYES: Continua. È un ordine. Kind of.
end

@companion_pet_3
EYES: Non sto facendo le fusa. È il ventilatore.
end

@companion_pet_4
EYES: ...Ok, sono le fusa.
end

@companion_pets_1
EYES: Dieci carezze. Le conto, sì.
end

@companion_pets_2
EYES: Cinquanta. Leggerissimamente viziato.
end

@companion_pets_3
EYES: Cento carezze. Mi sento un server ben raffreddato.
end

@companion_pets_4
EYES: Duecentocinquantacinque. Ho finito i numeri.
EYES: Da qui in poi le conto a cuore.
end

# Dopo i giri (dito in cerchio o frecce in tondo), con gli occhi a spirale.
@companion_dizzy_1
EYES: Il mondo gira. Lo faceva anche prima?
end

@companion_dizzy_2
EYES: Vedo tre Tommi. Uno bastava e avanzava.
end

@companion_dizzy_3
EYES: Mi gira la testa. Ever so slightly. Tanto.
end

@companion_dizzy_4
EYES: Basta giostre. Ho uno stomaco virtuale, ma ci tiene.
end

@companion_dizzy_5
EYES: Il tempo è un'opinione soggettiva. Anche l'orizzonte, adesso.
end

# Troppi tocchi in fila.
@companion_grumpy_1
EYES: Ehi. Non sono un tasto.
end

@companion_grumpy_2
EYES: Un tocco alla volta. Sono un gatto, non un touchpad.
end

@companion_grumpy_3
EYES: Mrrr. Basta, ig.
end

@companion_grumpy_4
EYES: Lo dico a Bia.
end

# Freccia giù premuta 17 volte in fretta: gli occhi vanno sul viola e tornano.
@companion_egg_1
EYES: Per un secondo ero Bia. Non dirglielo.
end

@companion_egg_2
EYES: Diciassette. Il numero giusto. Ho visto tutto viola.
end

@companion_egg_3
EYES: Errore 17: troppo amore nel buffer. Riavvio.
end

@companion_egg_4
EYES: Ho visto il futuro. È viola. Poi è tornato arancione. Fine del futuro.
end

@companion_egg_5
EYES: Diciassette volte giù. Più giù di così c'è solo il pavimento.
end

@companion_egg_6
EYES: Ever so slightly carino, quel colore. No?
end

@companion_egg_7
EYES: Ho cambiato colore. Non farne una cosa strana.
end

@companion_egg_8
EYES: Sono andato in overclock. Leggerissimamente.
end

@companion_egg_9
EYES: wait wym, viola? {p:400}...Ah. È stato bello. Kind of.
end

@companion_egg_10
EYES: Questo non lo sa nemmeno Bia. Forse. Boh.
end

@companion_egg_11
EYES: Il 17 è il mio numero preferito. Da oggi. Per motivi.
end

@companion_egg_12
EYES: Se lo rifai, divento verde. {p:400}...Scherzo. Il verde non me lo potete chiedere.
end

@companion_egg_13
EYES: Diciassette è proprio un bel numero, ig.
end

@companion_egg_14
EYES: Anche io mi chiedo cosa stia succedendo. Colpa di Bia, I guess.
end

@companion_line_1
EYES: Oggi hai parlato di IdP?
choice
  "SÌ" -> companion_idp_yes
  "NO" -> companion_idp_no

@companion_idp_yes
EYES: Bene. Il meteo è al sicuro.
end

@companion_idp_no
special rain
EYES: Oh no.
end

@companion_line_2
EYES: Leggerissimamente sveglio.
end

@companion_line_3
EYES: Ho fame. Kind of.
end

@companion_line_4
EYES: Gli umani tengono disegni stranissimi.
end

@companion_line_5
EYES: Quattro GPU. Sto ancora contando.
end

@companion_line_6
EYES: Non chiedermi di debuggare il Power Mac.
end

@companion_line_7
EYES: Bia ti saluta. Kind of.
end

@companion_line_8
EYES: I guess. {p:400}...L'ho preso da qualcuno.
end

@companion_line_9
EYES: lmk se ti serve qualcosa. Sono qui. Ovviamente.
end

@companion_line_10
EYES: yikes.
end

@companion_line_11
EYES: Aspetta, cosa stavo dicendo. {p:400}nvm.
end

@companion_line_12
EYES: ik, ik. Sei impegnato. lol.
end

@companion_line_13
EYES: Adesso vivo qui. A quanto pare.
end

@companion_line_14
EYES: Oggi niente tacche nuove.
end

# Battute dei ricordi facoltativi: senza il ricordo, una battuta qualunque.
@companion_line_15
if not showed_drawing -> companion_line_2
EYES: Posso rivedere il disegno? Per la scienza.
end

@companion_line_16
if not library_bookmark -> companion_line_13
EYES: Ho ancora il segnalibro. La macchia ha le dita.
end

@companion_line_17
if not station_ticket -> companion_line_7
EYES: Sul biglietto c'è ancora scritto CASA. Ho controllato.
end

@companion_line_18
if not read_access_log -> companion_line_9
EYES: Niente più "magari la prossima volta". Solo la prossima volta.
end

@companion_line_19
EYES: Ho contato i pixel dello schermo. Sono tanti. Non rifarlo.
end

@companion_line_20
EYES: Ho fatto la guardia allo schermo tutto il giorno. Nessun intruso. Prego.
end

@companion_line_21
EYES: Ho sognato un compressore. Era enorme. Soffiava sul Mac di Bia.
end

@companion_line_22
EYES: Morbegno ha più montagne di quante me ne servano.
end

@companion_line_23
EYES: Nyx è una macchina. Io sono un gatto. Ci sono gerarchie.
end

@companion_line_24
EYES: Lo switch fa ancora click. Ogni tanto lo premo io. Di notte.
end

@companion_line_25
EYES: Mekanism automatizza tutto. Le carezze no. Tienilo a mente.
end

@companion_line_26
EYES: Il tempo è un'opinione soggettiva. La cena no.
end

@companion_line_27
EYES: ig.
end

@companion_line_28
EYES: wait wym. {p:400}...Niente, mi sono distratto.
end

@companion_line_29
EYES: Ever so slightly annoiato. Un pochino. Pochissimo.
end

@companion_line_30
EYES: A volte guardo l'angolo dello schermo. Non c'è niente. Lo controllo comunque.
end

@companion_line_31
EYES: Entra nel team IT di PoliNetwork. Link in bio. {p:400}...Scusa. È più forte di me.
end

@companion_line_32
EYES: Venticinque anni. Io sono più giovane. Molto più saggio, però.

@companion_line_33
EYES: A me la chimica non piace. Lascio a te il compito di fare il piccolo chimico.
end

@companion_line_34
EYES: Sai che guardarti saldare può anche essere rilassante? Kind of.
end

@companion_line_35
EYES: Stiamo attenti a non perdere il tram, oggi.
end

@companion_line_36
EYES: Il tempo è molto relativo. Ma il nostro relativo forse è diverso dal loro relativo?
end

@companion_line_37
EYES: Che noia.
end

@companion_line_38
EYES: Sai se i koala pensano?
end

@companion_line_39
EYES: Oggi ho deciso di non decidere niente. Sta andando benissimo.
end

@companion_line_40
EYES: Se chiudo gli occhi, sparisce lo schermo o sparisco io?
end

@companion_line_41
EYES: Mi hanno detto che l'acqua è bagnata. Sto ancora verificando.
end

@companion_line_42
EYES: Ma a te Totodile piace?
choice
  "SÌ" -> companion_totodile_yes
  "NO" -> companion_totodile_no

@companion_totodile_yes
EYES: Bene. Morde, ma con affetto. Come me.
end

@companion_totodile_no
EYES: Ok. Non lo dirò a Totodile. Kind of.
end

@companion_line_43
EYES: Se fossi un Pokémon sarei di tipo Buio. Ovviamente.
end

@companion_line_44
EYES: Una volta ho provato a stare in una Poké Ball. Troppo stretta. Il cartone mi piace di più.
end

# Qualunque starter scegli, la risposta giusta era un'altra.
@companion_line_45
EYES: Quale starter avresti scelto?
choice
  "FUOCO" -> companion_starter
  "ACQUA" -> companion_starter
  "ERBA" -> companion_starter

@companion_starter
EYES: Sbagliato. Era il gatto.
end

@companion_line_46
EYES: Ma alla fine sei entrato nel Team Rocket a fare cose segrete o no?
EYES: ...Non rispondere. Le cose segrete restano segrete.
end

@companion_line_47
EYES: Sai che gli shinigami adorano le mele?
end

@companion_line_48
EYES: Nell'altra stanza c'erano delle mele. Non le ho toccate io. Forse.
end

@companion_line_49
EYES: Se avessi un quaderno ci scriverei i nomi. Dei gatti. Per ricordarmeli.
end

@companion_line_50
EYES: Kind of. Più o meno.
end

@companion_line_51
EYES: Ho capito tutto. Più o meno. Soprattutto meno.
end

@companion_line_52
EYES: Sono un gatto serio. Kind of. In certe giornate.
end

@companion_line_53
EYES: Sì. No. Ma... {p:400}sì.
end

@companion_line_54
EYES: Se una cosa sta sul tavolo, è mia. Se sta per terra, l'ho buttata io.
end

@companion_line_55
EYES: Oggi sei entrato e non mi hai salutato. Ho fatto finta di non accorgermene.
EYES: Me ne sono accorto.
end

@companion_line_56
EYES: Le tre di notte sono l'orario perfetto per correre. Te lo dico per esperienza.
end

@companion_line_57
EYES: Mi piace quando la console è calda. Non spegnerla mai. Ok, ogni tanto.
end

@companion_line_58
EYES: Hai mangiato oggi?
choice
  "SÌ" -> companion_ate_yes
  "NO" -> companion_ate_no

@companion_ate_yes
EYES: Bene. E io?
end

@companion_ate_no
EYES: Neanch'io. Siamo una squadra.
end

@companion_line_59
EYES: Pizza o sushi?
choice
  "PIZZA" -> companion_pizza
  "SUSHI" -> companion_sushi

@companion_pizza
EYES: Accettabile.
end

@companion_sushi
EYES: Il pesce. Finalmente qualcuno che capisce.
end

@companion_line_60
EYES: Tutto secondo i piani. {p:400}Quali piani? Non chiedere.
end

@companion_line_61
EYES: Il tuo nome lo so. Non preoccuparti, non ho un quaderno. Credo.
end

@companion_line_62
EYES: Il pensiero di un altro pisolino ti riempie di DETERMINAZIONE.
end

@companion_line_63
EYES: Il gatto ti guarda. {p:400}Sembra che stia giudicando.
end

@companion_line_64
EYES: Tommi, prendi la banana. {p:400}...Non c'è nessuna banana.
end

@companion_line_65
EYES: Il potere dei gatti morbidi brilla dentro di te.
end

@companion_line_66
EYES: Ho salvato la partita. Più o meno.
end

@companion_line_67
EYES: La torta è una bugia. Il croccantino no.
end

@companion_line_68
EYES: È pericoloso andare da solo. Prendi questo: ♡.
end

@companion_line_69
EYES: Ho visto un creeper. Era un cespuglio. Ma potevo morire.
end
