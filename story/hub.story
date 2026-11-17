# HUB, la Stanza di Mezzo: incontri, oggetti e passaggi fra le memorie.

@hub_skip
end

# Arrivo e interludi

@hub_arrival
if seen_hub_arrival -> hub_skip
set seen_hub_arrival
: Una piccola stanza in mezzo ad altre stanze.
: Qui tutto sembra quasi finito.
CAT: Benvenuto nella Stanza di Mezzo.
CAT: Il nome gliel'ho dato io.
CAT: {p:400}...È l'unica cosa a cui ho dato un nome.
CAT: La porta è quella in alto. Quattro sigilli, quattro ricordi.
CAT: Il primo è a sinistra, in Biblioteca. Gli altri si aprono uno alla volta.
CAT: Buon divertimento.
end

@hub_return_1
if seen_hub_return_1 -> hub_skip
set seen_hub_return_1
: Il simbolo del libro sopra la porta si illumina.
CAT: Una è fatta.
CAT: Quel libro era stupido.
CAT: "Certe cose ricevono un nome solo dopo essere state trovate."
CAT: Stupido.
CAT: {p:400}...Ehi. Ipoteticamente.
CAT: Se una cosa non avesse un nome...
CAT: Te ne accorgeresti lo stesso?
choice
  "CERTO" -> hub_return_1_sure
  "DIPENDE" -> hub_return_1_depends
  "MI SONO ACCORTO DI TE" -> hub_return_1_you
  "I GUESS" -> hub_return_1_guess

@hub_return_1_sure
CAT: Mh.
CAT: Facile a dirsi.
goto hub_return_1_end

@hub_return_1_depends
CAT: Da cosa?
CAT: No. Non rispondere.
goto hub_return_1_end

@hub_return_1_you
CAT: È diverso.
CAT: Io mi faccio notare.
CAT: Andiamo avanti. Velocemente.
goto hub_return_1_end

@hub_return_1_guess
CAT: "I guess."
CAT: È quello che dice LEI.
CAT: Siete contagiosi, voi due.

@hub_return_1_end
CAT: Comunque. Il terminale sta facendo qualcosa.
CAT: Vai a vedere. Sarà una scemenza.
end

@hub_return_2
if seen_hub_return_2 -> hub_skip
set seen_hub_return_2
: Il simbolo dell'orologio si accende accanto a quello del libro.
CAT: Due.
CAT: {p:400}...
CAT: Posso rivedere il disegno?
CAT: Per la scienza.
choice
  "MOSTRALO" -> hub_return_2_show
  "DOPO" -> hub_return_2_later

@hub_return_2_show
show image pink_cat_notes 128 40
set showed_drawing
CAT: {p:400}...
CAT: Le orecchie sono sbagliate.
CAT: {p:400}...Mi piacciono le orecchie.
hide image
goto hub_return_2_bia

@hub_return_2_later
CAT: Va bene.
CAT: Ci penserò e basta. Normalmente.
CAT: Come un gatto normale.

@hub_return_2_bia
BIA: Lo guarda sempre così.
CAT: NON è vero.
BIA: Kind of.
CAT: L'ho detto prima io. Nel prologo.
BIA: Forse.
end

@observer_threshold
if seen_observer_threshold -> hub_skip
set seen_observer_threshold
: Dal terzo passaggio arriva uno spiffero freddo.
CAT: Questo potremmo anche saltarlo.
choice
  "PERCHÉ?" -> observer_threshold_why
  "ANDIAMO" -> observer_threshold_go
  "I GUESS" -> observer_threshold_guess

@observer_threshold_why
CAT: Per niente.
CAT: Lì dentro ci sono un sacco di occhi.
CAT: Non mi piace essere guardato.
CAT: {p:400}...Troppo da vicino.
end

@observer_threshold_go
CAT: Giusto. Ovviamente.
CAT: Sono subito dietro di te.
CAT: Un po' più dietro del solito.
end

@observer_threshold_guess
CAT: ...Sembrava quasi un sì.
CAT: Allettante.
CAT: Ma no. Andiamo.
end

# Quarto sigillo: la prima volta che si rientra dall'Osservatore (trigger hub_apparition).
@hub_apparition
if seen_hub_apparition -> hub_skip
if not memory_1 -> hub_skip
if not memory_2 -> hub_skip
if not memory_aula -> hub_skip
if not memory_3 -> hub_skip
set seen_hub_apparition
checkpoint
wait 300
special hub_ring
sfx apparition
wait 1400
: Nello specchio, per un attimo, un grande anello di luce dorata.
special hub_ring_end
wait 700
CAT: {p:400}...Non hai visto niente.
CAT: Questo non era nel copione.
end

# Porta delle quattro memorie.

@hub_door
if story_completed -> hub_door_home
if memory_3 -> hub_door_open
if memory_aula -> hub_door_3
if memory_2 -> hub_door_2
if memory_1 -> hub_door_1
SYSTEM: 0/4 MEMORIE RIPRISTINATE.
CAT: Non si apre.
CAT: Ovviamente.
end

# Dopo il finale la porta riporta dal gatto, non al finale.
@hub_door_home
CAT: Di là c'è lo schermo col gatto. Cioè io. In versione più gentile.
choice
  "TORNA DAL GATTO" -> hub_door_home_go
  "RESTA QUI" -> hub_door_home_stay

@hub_door_home_go
sfx door
special companion
end

@hub_door_home_stay
CAT: Va bene. Ti aspetta. È bravo ad aspettare.
end

@hub_door_1
SYSTEM: 1/4 MEMORIE RIPRISTINATE.
CAT: Progressi.
CAT: Che schifo.
end

@hub_door_2
SYSTEM: 2/4 MEMORIE RIPRISTINATE.
CAT: A metà strada.
CAT: Non abituarti.
end

@hub_door_3
SYSTEM: 3/4 MEMORIE RIPRISTINATE.
CAT: Ne manca una.
CAT: Poi... be'. Poi vediamo.
end

@hub_door_open
if seen_door_open -> hub_door_choice
set seen_door_open
SYSTEM: 4/4 MEMORIE RIPRISTINATE.
SYSTEM: ACCESSO CONSENTITO.
CAT: Le hai trovate.
CAT: Tutte e quattro.
CAT: ...Immagino di doverti una spiegazione.

@hub_door_choice
choice
  "APRI LA PORTA" -> hub_door_finale
  "PARLA CON BIA" -> hub_door_bia

@hub_door_finale
sfx door
goto finale

@hub_door_bia
if not bia_met -> bia_hub_first
set seen_hub_door_bia
BIA: Non posso dirti come finisce.
BIA: Però sono contenta che sei qui.
BIA: E comunque... buon compleanno.
CAT: Spoiler. Leggerissimamente spoiler.
goto bia_hub_kiss

# Bia sulla panchina.

@bia_hub
call bia_return_things
if not bia_met -> bia_hub_first
# salvataggi di prima che lo seguisse: la prima volta che le si parla si aggrega
if not bia_following -> bia_hub_join
# Dopo memory_3 niente menu: la prima volta le battute della porta, poi bia_hub_door.
if memory_3 -> bia_hub_three
goto bia_hub_menu

@bia_hub_join
BIA: Vengo con te, ig.
special bia_follow
if memory_3 -> bia_hub_three
goto bia_hub_menu

@bia_hub_three
if seen_hub_door_bia -> bia_hub_door
goto hub_door_bia

@bia_hub_first
set bia_met
BIA: Oh, eccoti.
CAT: Come hai fatto a entrare qui?
BIA: Boh.
CAT: Non è una risposta.
BIA: I guess.
CAT: ...
walk bia to tommi
BIA: Ciao amore. Vuoi un bacino?
choice
  "SÌ" -> bia_hub_first_yes
  "NON ORA" -> bia_hub_first_later

@bia_hub_first_yes
set kiss_1
sfx kiss
special bia_heart
BIA: Mwah.
goto bia_hub_first_follow

@bia_hub_first_later
BIA: Va bene. Te lo tengo da parte.

@bia_hub_first_follow
BIA: Vengo con te. Boh, da sola qui mi annoio.
CAT: Fantastico. Una comitiva.
special bia_follow
end

@bia_hub_door
BIA: Io direi di aprire quella porta.
goto bia_hub_kiss

# tmp_a: c'è un bacino rimandato (kiss_1, oppure kiss_2 dopo memory_2)
@bia_hub_menu
clear tmp_a
if not kiss_1 -> bia_hub_menu_kiss
if not memory_2 -> bia_hub_menu_topics
if kiss_2 -> bia_hub_menu_topics

@bia_hub_menu_kiss
set tmp_a

@bia_hub_menu_topics
if memory_2 -> bia_hub_menu_2
if memory_1 -> bia_hub_menu_1
choice
  "BACINO?" -> bia_hub_kiss [if tmp_a]
  "COSA SUCCEDE?" -> bia_hub_what
  "IL GATTO?" -> bia_hub_cat_0
  "CIAO" -> bia_hub_bye
  "UN DISEGNO PER TE" -> postit_quest [if not postit_given]

@bia_hub_menu_1
choice
  "BACINO?" -> bia_hub_kiss [if tmp_a]
  "IL BIBLIOTECARIO?" -> bia_hub_librarian
  "IL GATTO?" -> bia_hub_cat_1
  "CIAO" -> bia_hub_bye
  "UN DISEGNO PER TE" -> postit_quest [if not postit_given]

@bia_hub_menu_2
choice
  "BACINO?" -> bia_hub_kiss [if tmp_a]
  "IL DISEGNO?" -> bia_hub_drawing
  "IL GATTO?" -> bia_hub_cat_2
  "CIAO" -> bia_hub_bye
  "UN DISEGNO PER TE" -> postit_quest [if not postit_given]

@bia_hub_what
BIA: Non lo so.
CAT: Lo sa.
BIA: Forse.
goto bia_hub_menu

@bia_hub_librarian
BIA: Simpatico, no?
CAT: È melodrammatico.
BIA: Detto da te.
CAT: Io NON sono melodrammatico.
CAT: {shake}Non sono MAI stato melodrammatico in vita MIA.{/shake}
BIA: Ok.
goto bia_hub_menu

@bia_hub_drawing
BIA: È piccolino, eh?
BIA: Però tu l'hai tenuto.
CAT: Lui tiene tutto. Fogli. Segreti. Gatti.
BIA: I guess.
CAT: Non era un complimento.
BIA: Per me sì.
goto bia_hub_menu

@bia_hub_cat_0
BIA: È carino, no?
CAT: Non sono CARINO.
BIA: Un po'.
CAT: Sono MISTERIOSO.
BIA: Anche.
goto bia_hub_menu

@bia_hub_cat_1
BIA: Ti segue sempre.
CAT: Sto supervisionando.
BIA: Ok, supervisore.
CAT: Non darmi titoli. Poi mi affeziono.
goto bia_hub_menu

@bia_hub_cat_2
BIA: Hai visto come guardava il disegno?
CAT: Cercavo errori.
BIA: Certo.
CAT: Ce n'erano parecchi. Soprattutto le orecchie.
goto bia_hub_menu

@bia_hub_bye
BIA: Vai, vai. Io ti vengo dietro.
BIA: Non ti perdo. Forse.
end

# Il primo bacino mancante, nell'ordine kiss_1, kiss_2, kiss_3; se non ne manca nessuno, niente.
@bia_hub_kiss
if not kiss_1 -> bia_hub_kiss_1
if not memory_2 -> hub_skip
if not kiss_2 -> bia_hub_kiss_2
if not memory_3 -> hub_skip
if not kiss_3 -> bia_hub_kiss_3
end

@bia_hub_kiss_1
BIA: Quello di prima? Te l'avevo tenuto da parte.
choice
  "SÌ" -> bia_hub_kiss_1_yes
  "NON ORA" -> bia_hub_kiss_later

@bia_hub_kiss_2
BIA: Quello del disegnino. Non scade.
choice
  "SÌ" -> bia_hub_kiss_2_yes
  "NON ORA" -> bia_hub_kiss_later

@bia_hub_kiss_3
BIA: Quello dell'ultimo enigma. Era in frigo.
choice
  "SÌ" -> bia_hub_kiss_3_yes
  "NON ORA" -> bia_hub_kiss_later

@bia_hub_kiss_1_yes
set kiss_1
goto bia_hub_kiss_yes

@bia_hub_kiss_2_yes
set kiss_2
goto bia_hub_kiss_yes

@bia_hub_kiss_3_yes
set kiss_3

@bia_hub_kiss_yes
walk bia to tommi
sfx kiss
special bia_heart
BIA: Mwah.
end

@bia_hub_kiss_later
BIA: Va bene. Tanto ti seguo.
end

# Finito un ricordo torna a seguirlo, se nell'HUB si erano già incontrati.
@bia_rejoin
if not bia_met -> bia_rejoin_end
special bia_follow

@bia_rejoin_end
return

# Come bia_rejoin, ma lei finisce le sue cose: esce dopo Tommi e lo raggiunge nell'HUB.
@bia_rejoin_later
if not bia_met -> bia_rejoin_end
special bia_follow_later
return

# Solo per le stanze senza una Bia sulla mappa: altrove parla con lo script del suo posto.
@bia_follow_talk
call bia_return_things
BIA: Sono qui, ig.
end

# Oggetti esaminabili.

# Dopo il primo ricordo la seconda lettura è Halloween, una volta sola; poi di nuovo lo stato.
@hub_mirror
if not memory_1 -> hub_mirror_0
if seen_mirror_halloween -> hub_mirror_now
if ex_hub_mirror -> hub_mirror_halloween
set ex_hub_mirror
checkpoint

@hub_mirror_now
if memory_3 -> hub_mirror_3
if memory_2 -> hub_mirror_2
goto hub_mirror_1

@hub_mirror_0
SYSTEM: UTENTE: TOMMI
SYSTEM: STATO: RICONOSCIUTO
SYSTEM: SOGGETTO: {shake}[OSCURATO]{/shake}
CAT: Sarà un bug.
end

@hub_mirror_1
SYSTEM: UTENTE: TOMMI
SYSTEM: SOGGETTO: [OSCURATO]
: Per un attimo, il riflesso ha le orecchie a punta.
CAT: È la luce.
end

@hub_mirror_2
SYSTEM: SOGGETTO: [OSCURATO]
SYSTEM: INDIZIO SUL SOGGETTO: PICCOLO. SCURO. FA IL MUSO.
CAT: Potrebbe essere chiunque.
CAT: Potresti essere TU.
CAT: ...Ok, non tu. Tu sei alto. Là fuori.
end

@hub_mirror_3
SYSTEM: SOGGETTO: ENTITÀ SENZA NOME
if not seen_hub_apparition -> hub_mirror_3_end
: In basso, nel vetro, è rimasto un puntino di luce dorata.
CAT: Polvere. Polvere molto luccicante.
CAT: Tempo, spazio, l'altro lato degli specchi. Li ha fatti qualcun altro.
CAT: Io faccio solo le tacche.

@hub_mirror_3_end
CAT: Non farlo.
CAT: Non ancora. Per favore.
end

@hub_mirror_halloween
set seen_mirror_halloween
checkpoint
special mirror_halloween
SYSTEM: RIFLESSO: TOMMI. DATA: 31 OTTOBRE.
: Nel riflesso hai la faccia dipinta da scheletro. Orbite nere, denti disegnati sulle labbra.
BIA: Te l'avevo disegnato io. Ti stava benissimo.
BIA: Spaventoso. Kind of.
CAT: Sembri un teschio molto educato.
CAT: ...Ok, ti stava bene. Lo ammetto solo perché è un riflesso.
special mirror_clear
end

# L'alberello con le luci volumetriche di Tommi.
@hub_tree
if ex_hub_tree -> hub_tree_again
set ex_hub_tree
: Un alberello di Natale, fuori stagione. Le luci non sono comprate.
: Ogni lucina è un cubetto saldato a mano. Accesa, sembra avere un volume.
CAT: Luci di Natale volumetriche. Progetto di Tommi.
BIA: Le vuole fare tutte custom. Per l'albero vero.
CAT: Questo è il prototipo. Funziona, purtroppo.
BIA: Kind of bellissime.
end

@hub_tree_again
: Le luci si accendono a onda: giallo, azzurro, rosa, viola. Come i sigilli.
CAT: L'anno prossimo vorrà metterle anche a me.
CAT: Sul collare. Che non ho. E che non voglio.
end

@hub_terminal
if memory_3 -> hub_terminal_3
if ex_hub_terminal -> hub_terminal_again
if memory_1 -> hub_terminal_g5
SYSTEM: HELP.TXT NON TROVATO.
SYSTEM: README.TXT NON TROVATO.
SYSTEM: TROVATO: HOME_PROTOCOL.BAK
SYSTEM: ACCESSO NEGATO.
CAT: File noioso. Noiosissimo.
CAT: Non aprirlo. Ti addormenteresti.
end

@hub_terminal_g5
set ex_hub_terminal
SYSTEM: GPU RILEVATE: 1... 2... 3... 4...
SYSTEM: ANCORA NESSUN SEGNALE VIDEO.
CAT: Un Power Mac G5. Da dove salta fuori?
BIA: Mercatino. RAM, computer, roba di dubbia provenienza.
BIA: C'erano due Mac così. E un sacco di gente che li voleva.
BIA: Allora ruota della fortuna. Tutti contro tutti.
BIA: Uno l'ho vinto io. L'altro l'ha vinto lui.
CAT: Statisticamente non doveva succedere.
BIA: Destino. I guess.
BIA: Adesso però non dà segnale. Non lo so più.
CAT: Hai pensato a una quinta GPU?
BIA: Non provocarmi.
end

@hub_terminal_again
SYSTEM: GPU RILEVATE: 5.
SYSTEM: CORREZIONE. ERA IL GATTO.
CAT: NON sono una scheda video.
CAT: Sono a malapena un gatto.
CAT: ...Fai finta che non l'abbia detto.
end

@hub_terminal_3
SYSTEM: HOME_PROTOCOL.BAK — PRONTO.
SYSTEM: IN ATTESA: PORTA.
CAT: Oggi è parecchio insistente.
end

@hub_bowl
if ex_hub_bowl -> hub_bowl_again
set ex_hub_bowl
inc cat_clues
: Una ciotola vuota.
: Sul lato c'è un piccolo spazio per un nome. È vuoto.
CAT: Non è mia.
CAT: A me non serve una ciotola. Sono fatto di numeri.
end

@hub_bowl_again
: Ancora vuoto. Però qualcuno l'ha lucidata. Di recente.
CAT: Strano.
CAT: Fantasmi, probabilmente.
end

@hub_tally
if memory_3 -> hub_tally_3
if ex_hub_tally -> hub_tally_again
set ex_hub_tally
inc cat_clues
: Tacche incise nel muro. Tantissime.
: Alcune sembrano vecchissime. Una sembra recente.
CAT: Decorazione.
CAT: Minimalista.
end

@hub_tally_again
: Provi a contarle. Perdi il conto.
CAT: Non contarle.
CAT: È maleducato contare le decorazioni degli altri.
end

# la variante dopo memory_3 vince sulla prima lettura, ma l'indizio va contato lo stesso
@hub_tally_3
if ex_hub_tally -> hub_tally_3_text
set ex_hub_tally
inc cat_clues

@hub_tally_3_text
: Nessuna tacca nuova.
CAT: Ho smesso di aggiungerle quando sei arrivato.
CAT: {p:400}...Così, per dire.
end

@hub_cushion
if ex_hub_cushion -> hub_cushion_again
set ex_hub_cushion
: Un piccolo cuscino rotondo. È ancora caldo.
CAT: Non sono stato io.
CAT: Io non mi siedo sui cuscini. Io incombo.
end

@hub_cushion_again
: In mezzo c'è un'impronta. Esattamente della misura di un gatto.
CAT: Tante cose sono della misura di un gatto.
CAT: Le scatole. I lavandini. Le scarpe.
CAT: Smettila di guardarmi.
end

@hub_bench
: Una panca imbottita. Sopra, una mensola di libri e una lampada che non si spegne mai.
CAT: La lampada l'ho lasciata accesa io. Per l'atmosfera.
end

@hub_polinetwork
: Sopra la scrivania, una targa di PoliNetwork appesa a un chiodo.
CAT: Anche i muri sono entrati nel team IT?
BIA: Link in bio.
end

@hub_g5
: Un Power Mac G5 in piedi contro la parete. Alluminio, maniglie, pesa come un frigo.
CAT: Non si accende. Ci ho provato. Con la zampa.
end

@hub_gpus
: Quattro schede video per terra, in fila, come se aspettassero il loro turno.
CAT: Aspettano un computer che le voglia tutte. Auguri.
end

@hub_seals
: Quattro simboli intorno alla porta: un libro, un orologio, un cuore, un occhio.
CAT: Quelli accesi sono ricordi che hai già. Gli altri li stai ancora cercando.
end

@hub_compressor
if ex_hub_compressor -> hub_compressor_again
set ex_hub_compressor
: Un compressore enorme, rosso, col tubo arrotolato sopra.
CAT: L'hanno portato fino a casa di Bia. Per soffiare la polvere dal suo Mac.
CAT: Un uragano per un computer fisso. Mi piace il vostro senso della misura.
end

@hub_compressor_again
CAT: Non accenderlo. Qui dentro voliamo tutti, io per primo.
end

@hub_plant
if ex_hub_plant -> hub_plant_again
set ex_hub_plant
: Una pianta in vaso. L'etichetta dice PLACEHOLDER_PLANT_02.
CAT: C'era anche una PLACEHOLDER_PLANT_01.
CAT: Non ne parliamo.
end

@hub_plant_again
BIA: Non toccare la pianta. È finita.
CAT: È un placeholder.
BIA: Finita come placeholder.
CAT: Non è una categoria.
BIA: Adesso sì.
end

# Passaggi sbloccati dai sigilli. Ci si entra camminando (uscite in HUB.tmj); chiusi, questi
# testi li dicono i trigger sulla soglia, o A davanti al passaggio.
@hub_passage_station
if memory_1 -> hub_enter_station
: Il secondo passaggio è chiuso.
CAT: Una memoria alla volta.
end

@hub_passage_observer
if memory_aula -> hub_enter_observer
: Il passaggio in basso è chiuso.
CAT: Quello è per dopo.
end

@hub_enter_station
room STATION from_hub
end

@hub_enter_observer
room OBSERVER from_hub
end

# Porta dell'aula (memoria nuova, dopo la Stazione).
@hub_passage_aula
if memory_2 -> hub_enter_aula
: Una porta con una targhetta: 21.0.1.
: Un foglio attaccato: LEZIONE IN CORSO — ELECTRIC SYSTEMS FOR TRANSPORTATION.
CAT: Non è la vostra lezione.
CAT: ...Non che la cosa vi abbia mai fermati.
end

@hub_enter_aula
room AULA from_hub
end

# Il gatto.

@cat_interact
choice
  "PARLA" -> cat_talk_hub
  "ACCAREZZA" -> cat_pet

# La battuta di ogni sigillo esce una volta; dopo il gatto pesca a caso fra le cat_talk_line_N
# (N da 1 in su, senza buchi), senza ripetizioni finché non le ha dette tutte.
@cat_talk_hub
if memory_3 -> cat_talk_hub_3
if memory_2 -> cat_talk_hub_2
if memory_1 -> cat_talk_hub_1
if heard_cat_talk_0 -> cat_talk_random
set heard_cat_talk_0
CAT: Vuoi chiacchierare? Adesso?
CAT: Con una porta chiusa PROPRIO lì?
CAT: ...Va bene. Qui il silenzio mi piace. Non dirlo a nessuno.
end

@cat_talk_hub_1
if heard_cat_talk_1 -> cat_talk_random
set heard_cat_talk_1
CAT: Sei bravo in questa cosa.
CAT: Non è un complimento. È un'osservazione.
CAT: ...È kind of un complimento.
end

@cat_talk_hub_2
if heard_cat_talk_2 -> cat_talk_random
set heard_cat_talk_2
CAT: Continuo a pensare a quel disegno.
CAT: Non in modo strano.
CAT: In modo normale, scientifico, cartaceo.
end

@cat_talk_random
special cat_talk_line
end

@cat_talk_line_1
CAT: Ho contato le piastrelle. Sono sempre le stesse.
CAT: Ottimo. Una cosa in meno di cui preoccuparsi.
end

@cat_talk_line_2
CAT: Lo specchio mi guarda male. Io guardo male lui.
CAT: Siamo pari.
end

@cat_talk_line_3
CAT: La ciotola è vuota.
CAT: Lo dico così, senza nessuna intenzione.
end

@cat_talk_line_4
CAT: Ho fatto un pisolino. Poi un altro. Poi ho perso il conto.
CAT: Giornata produttiva, ig.
end

@cat_talk_line_5
CAT: Bia dice che parlo troppo.
CAT: Bia parla con un gatto. Facciamo i conti.
end

@cat_talk_line_6
CAT: Non sto fissando il vuoto.
CAT: È il vuoto che fissa me. Kind of.
end

@cat_talk_line_7
CAT: Se stanotte senti correre qualcuno, sono io.
CAT: Non c'è un motivo. Non serve un motivo.
end

@cat_talk_line_8
CAT: Hai mai provato a stare fermo sei ore?
CAT: Io sì. Lo consiglio.
end

@cat_talk_line_9
CAT: Il compressore mi guarda.
CAT: Io non guardo il compressore. È una strategia.
end

@cat_talk_line_10
CAT: Le memorie sono come i calzini.
CAT: Le trovi quando hai smesso di cercarle. E mai in coppia.
end

@cat_talk_line_11
CAT: Ho fame.
CAT: No, non è vero. Sì, è vero.
end

@cat_talk_line_12
CAT: Hai la faccia di uno che ha dormito poco.
CAT: Anche io. Ma io per scelta.
end

@cat_talk_line_13
CAT: Il mio lavoro qui è fondamentale.
CAT: Non chiedermi quale.
end

@cat_talk_line_14
CAT: Prima o poi qualcuno sostituirà quella pianta placeholder.
CAT: ...No. Resterà così per sempre. Come tutti i placeholder.
end

@cat_talk_line_15
CAT: Mi piace quando le porte si aprono.
CAT: Mi piace di più quando poi resti.
end

@cat_talk_hub_3
CAT: Non adesso.
CAT: Solo... apri la porta quando sei pronto.
end

# Comune a tutte le stanze. La battuta la sceglie StoryRoom fra le cat_pet_line_N
# (N da 1 in su, senza buchi), senza ripetizioni; dalla decima carezza anche le fusa.
@cat_pet
inc cat_pets
special cat_heart
if cat_pets >= 11 -> cat_pet_any
if cat_pets >= 10 -> cat_pet_purr
special cat_pet_line
end

@cat_pet_any
special cat_pet_line_purr
end

@cat_pet_line_1
CAT: ...Accettabile.
end

@cat_pet_line_2
CAT: Sta diventando un'abitudine.
end

@cat_pet_line_3
CAT: Va bene. VA BENE. Puoi continuare.
end

@cat_pet_line_4
CAT: Dietro le orecchie. No, l'altro dietro.
end

@cat_pet_line_5
CAT: Non sto facendo le fusa. È il frigorifero.
end

@cat_pet_line_6
CAT: Hai le mani fredde. Continua comunque.
end

@cat_pet_line_7
CAT: Questo non cambia niente fra di noi.
end

@cat_pet_line_8
CAT: Ancora una. Poi mi offendo.
end

@cat_pet_line_9
CAT: Se lo racconti a qualcuno, nego tutto.
end

@cat_pet_line_10
CAT: Mh. Come carezza è... discreta.
end

@cat_pet_line_11
CAT: Chiudo gli occhi per concentrarmi. Non per altro.
end

@cat_pet_line_12
CAT: Bia lo fa meglio.
CAT: ...Non dirglielo.
end

@cat_pet_line_13
CAT: Ho un'immagine da mantenere, sai.
end

@cat_pet_line_14
CAT: Lato sinistro. Sì. Lì. No, troppo. Ecco.
end

@cat_pet_line_15
CAT: Ti concedo altri cinque secondi.
end

@cat_pet_line_16
CAT: Questo è un abuso di potere. Continua.
end

@cat_pet_purr
special cat_purr
sfx purr
CAT: Sto per fare le fusa e sarà colpa TUA.
end
