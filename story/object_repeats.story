# Letture successive degli oggetti: la prima visita e la seconda restano negli script originali.
# Il mazzo di ogni oggetto è scelto da StoryRoom soltanto per le interazioni successive.
# Nessuna variante cambia stato, assegna oggetti o sostituisce i comandi degli enigmi.

@repeat_hub_bowl_1
: Ti chini. Sul fondo della ciotola si riflette un pezzetto di soffitto.
CAT: Il soffitto non è commestibile. Ho controllato.
end

@repeat_hub_bowl_2
: Lo spazio per il nome è ancora vuoto.
CAT: Non devi compilare tutto quello che trovi.
end

@repeat_hub_bowl_3
: Una ciotola pulita, in attesa del suo primo graffio.
CAT: È un oggetto molto ottimista.
end

@repeat_hub_bowl_4
CAT: Se la guardi ancora, non si riempie.
CAT: ...Puoi provare. Per rigore scientifico.
end

@repeat_hub_tally_1
if memory_3 -> repeat_hub_tally_after_1
: Le tacche non hanno numeri accanto.
CAT: Altrimenti sarebbero una tabella. Molto meno elegante.
end

@repeat_hub_tally_2
if memory_3 -> repeat_hub_tally_after_2
: Una linea più profonda interrompe le altre.
CAT: Anche le decorazioni hanno giornate difficili.
end

@repeat_hub_tally_3
if memory_3 -> repeat_hub_tally_after_3
: Passi lo sguardo lungo il muro. Le tacche continuano.
CAT: Ti avevo suggerito una porta, mi pare.
end

@repeat_hub_tally_4
if memory_3 -> repeat_hub_tally_after_4
: Da lontano sembrano tutte uguali. Da vicino, nessuna lo è.
CAT: Sì. Hai degli occhi molto funzionanti.
end

@repeat_hub_cushion_1
: Il bordo del cuscino è un po' schiacciato.
CAT: Sarà il peso delle aspettative.
end

@repeat_hub_cushion_2
CAT: Non serve girargli intorno.
CAT: È morbido anche dall'altro lato.
end

@repeat_hub_cushion_3
: Sulla stoffa c'è un minuscolo pelo scuro.
CAT: Potrebbe essere tuo.
CAT: Non ho detto che è una buona ipotesi.
end

@repeat_hub_cushion_4
: Il cuscino sembra troppo comodo per questa stanza.
BIA: Una cosa comoda potevamo mettercela.
CAT: Una. Non esageriamo.
end

@repeat_hub_plant_1
: Il vaso è vero. Sulla pianta il dibattito è aperto.
CAT: Non chiedere a lei. Ha già detto che è finita.
end

@repeat_hub_plant_2
: L'etichetta della pianta è più dettagliata delle foglie.
BIA: Si chiama documentazione.
CAT: Ah. La parte che non legge nessuno.
end

@repeat_hub_plant_3
CAT: Non innaffiarla.
CAT: Se cresce, qualcuno deve disegnare altre foglie.
end

@repeat_hub_plant_4
: Il vaso non si è mosso di un millimetro.
CAT: Eppure non riceve mai complimenti per la sua affidabilità.
end

@repeat_library_shelf_names_1
: Un dorso ha il nome scritto così piccolo che serve avvicinarsi.
CAT: Magari era una persona riservata.
end

@repeat_hub_tree_1
: Un cubetto si accende un istante dopo quello accanto. L'onda continua lungo il filo.
BIA: Tommi voleva che facessero proprio così.
CAT: Naturalmente aveva un'opinione anche sull'ordine delle lucine.
end

@repeat_hub_tree_2
: Il filo gira dietro il tronco e raggiunge il battiscopa.
CAT: Anche un albero di Natale ha una gestione dei cavi migliore della mia.
CAT: Io non ho cavi. Sono molto organizzato.
end

@repeat_hub_tree_3
: Da vicino, ogni lucina ha uno spigolo chiaro e due facce di colore diverso.
BIA: Vedi? Non sono piatte.
CAT: Una preoccupazione che non avevo. Adesso sì.
end

@repeat_hub_tree_4
: L'alberello è piccolo. Il progetto delle luci, evidentemente, no.
BIA: Questo è solo il prototipo.
CAT: Le parole che precedono sempre un altro scatolone in casa.
end

@repeat_library_spellbook_1
: Tra le formule e i piccoli steli dorati, qualcuno ha scritto: "compra il pane".
CAT: Finalmente un incantesimo con un obiettivo chiaro.
goto library_spellbook_menu

@repeat_library_spellbook_2
: Un segnalibro viola spunta da una pagina piena di baffi e orecchie disegnate.
CAT: Il livello scientifico di questo manuale continua a migliorare.
goto library_spellbook_menu

@repeat_library_spellbook_3
: Sul risvolto: "Non smontare il libro per automatizzare gli incantesimi."
BIA: Quella nota è per Tommi.
CAT: Era incredibilmente specifica, sì.
goto library_spellbook_menu

@repeat_library_spellbook_4
: La copertina è tiepida. Le foglie dorate sembrano quasi cercare la luce.
CAT: Se comincia anche a chiedere acqua, lo riportiamo alla pianta.
goto library_spellbook_menu

@repeat_library_shelf_names_2
: Su uno scaffale ci sono due nomi uguali, in grafie diverse.
CAT: Succede. Per questo hanno inventato i cognomi.
end

@repeat_library_shelf_names_3
: Qualcuno ha rimesso un libro al contrario. Il nome guarda il muro.
CAT: Sta evitando una conversazione. Lo rispetto.
end

@repeat_library_shelf_names_4
: Tra due libri resta un piccolo spazio.
CAT: Non significa che manchi qualcosa.
CAT: ...Potrebbe essere semplicemente un pessimo fermalibri.
end

@repeat_station_weather_terminal_1
if memory_2 -> repeat_station_weather_terminal_dry_1
SYSTEM: PIOGGIA CONFERMATA.
CAT: Grazie. Ci stavamo chiedendo da dove arrivasse l'acqua.
end

@repeat_station_weather_terminal_dry_1
SYSTEM: PIOGGIA TERMINATA. BOLLETTINO IN AGGIORNAMENTO.
CAT: Il cielo ha fatto prima del computer.
end

@repeat_station_weather_terminal_2
if memory_2 -> repeat_station_weather_terminal_dry_2
SYSTEM: PROBABILITÀ DI PIOGGIA: GIÀ SUCCESSO.
CAT: Finalmente una previsione attendibile.
end

@repeat_station_weather_terminal_dry_2
SYSTEM: NESSUNA NUOVA GOCCIA RILEVATA.
CAT: Puoi anche guardare fuori. Ma così fa più professionale.
end

@repeat_station_weather_terminal_3
if memory_2 -> repeat_station_weather_terminal_dry_3
: Il terminale elenca un numero impressionante di modi per dire "piove".
CAT: Non c'è "ho capito" tra i pulsanti?
end

@repeat_station_weather_terminal_dry_3
: Sul terminale è comparso un piccolo sole.
CAT: Lo ha disegnato dopo. Troppo facile.
end

@repeat_station_weather_terminal_4
if memory_2 -> repeat_station_weather_terminal_dry_4
SYSTEM: OMBRELLO CONSIGLIATO.
CAT: Ce lo potevi dire prima di entrare.
end

@repeat_station_weather_terminal_dry_4
SYSTEM: OMBRELLO NON NECESSARIO.
CAT: Bene. Adesso dobbiamo solo asciugarlo.
end

@repeat_station_signs_1
: MILANO. ZÜRICH. MILANO. Il gattino è ancora nell'angolo del cartello ZÜRICH.
CAT: Un passeggero senza biglietto. Denuncialo.
end

@repeat_station_signs_2
: Sotto i tre nomi di città, il piccolo gatto disegnato non indica una direzione.
CAT: Nessun gatto accetta responsabilità sugli itinerari.
end

@repeat_station_signs_3
: Il disegno nell'angolo di ZÜRICH occupa pochissimo spazio.
CAT: Eppure è la parte più importante del cartello.
CAT: Dal punto di vista grafico. Ovviamente.
end

@repeat_station_signs_4
: I cartelli continuano a dire MILANO, ZÜRICH, MILANO.
BIA: Almeno questi si ricordano dove devono andare.
CAT: Non si muovono. È un vantaggio enorme.
end

@repeat_station_bench_1
if memory_2 -> repeat_station_bench_dry_1
: Sul bordo della panchina, le gocce si sono messe in fila.
CAT: Hanno capito la stazione meglio di noi.
end

@repeat_station_bench_dry_1
: Sulla panchina è rimasta qualche goccia. Non ne arrivano altre.
CAT: Adesso manca solo una salvietta.
end

@repeat_station_bench_2
: Tra due assi c'è spazio per perdere esattamente una moneta.
CAT: Una scelta progettuale molto specifica.
end

@repeat_station_bench_3
: La panchina è abbastanza lunga per stare vicini senza doverlo ammettere.
CAT: Io scelgo l'estremità opposta.
CAT: Per controllare tutto il perimetro.
end

@repeat_station_bench_4
if memory_2 -> repeat_station_bench_dry_4
: Sotto la panchina c'è un angolino riparato dalla pioggia.
CAT: Non è un suggerimento. Lo stavo solo segnalando.
end

@repeat_station_bench_dry_4
: Adesso il posto sotto la panchina non è più l'unico asciutto.
CAT: È comunque un ottimo posto. Vista sulle scarpe.
end

@repeat_station_puddle_1
: L'acqua trema appena quando passi.
CAT: Si emoziona per poco.
end

@repeat_station_puddle_2
: Guardandola da un'altra angolazione, la stazione sembra capovolta.
CAT: Non significa che dobbiamo risolverla anche al contrario.
end

@repeat_station_puddle_3
: Ti fermi prima di mettere un piede nell'acqua.
CAT: Bravo. Le scarpe sono oggetti che puoi scegliere di tenere asciutti.
end

@repeat_station_puddle_4
: La pozzanghera non ha una targhetta, a differenza di quasi tutto il resto.
CAT: Potrei chiamarla. Ma si monterebbe la testa.
end

@repeat_station_lost_property_1
: Il guanto cerca ancora il suo compagno.
CAT: Se lo troviamo, gli facciamo compilare un modulo.
end

@repeat_station_lost_property_2
: L'ombrello è stato dimenticato proprio nella stanza dove piove.
BIA: Capita.
CAT: Una difesa molto rapida, la tua.
end

@repeat_station_lost_property_3
: La medaglietta senza nome prende luce per un attimo.
CAT: Non strofinarla. Non escono geni. Solo ditate.
end

@repeat_station_lost_property_4
: Nessuno è venuto a reclamare gli oggetti smarriti.
CAT: Quindi anche l'ufficio oggetti smarriti è stato smarrito.
end

@repeat_station_vending_1
: Il distributore continua a mostrare ESAURITO.
CAT: Almeno non devi scegliere una fila sbagliata.
end

@repeat_station_vending_2
: Premi piano il tasto. Non succede niente.
CAT: La macchina ha preso una decisione. La rispettiamo?
end

@repeat_station_vending_3
: Lo sportellino del ritiro è vuoto.
CAT: Puoi guardarci da più vicino. Diventa solo più grande.
end

@repeat_station_vending_4
: Il cartello promette uno SNACK MISTERIOSO.
CAT: Il mistero è chi abbia riempito questo distributore.
end

@repeat_observer_eye_1
if seen_observer_exit -> repeat_observer_eye_closed_1
: L'occhio resta sul muro. La sensazione di essere guardato ti segue comunque.
CAT: Non puoi interrogarlo finché non sbatte la palpebra.
end

@repeat_observer_eye_closed_1
: L'occhio è chiuso. La stanza sembra meno affollata.
CAT: Non fare rumore. È un muro molto stanco.
end

@repeat_observer_eye_2
if seen_observer_exit -> repeat_observer_eye_closed_2
: Guardi l'occhio. L'occhio guarda te.
CAT: Una conversazione senza un solo verbo interessante.
end

@repeat_observer_eye_closed_2
: La palpebra chiusa disegna una linea sottile sul monitor.
CAT: Anche osservare può aspettare.
end

@repeat_observer_eye_3
if seen_observer_exit -> repeat_observer_eye_closed_3
: Da qui non riesci a capire dove guardi esattamente.
CAT: Magari la pianta nell'altra stanza. Chi può dirlo.
end

@repeat_observer_eye_closed_3
: Nessuna pupilla. Nessun inseguimento. Solo il ronzio degli schermi.
CAT: Possiamo smettere di fissarlo, adesso?
end

@repeat_observer_eye_4
if seen_observer_exit -> repeat_observer_eye_closed_4
: L'occhio non ha sopracciglia. Deve essere difficile fare una faccia perplessa.
CAT: Si arrangia. Lo vedi benissimo.
end

@repeat_observer_eye_closed_4
: L'occhio continua a riposare.
CAT: Io non lo sveglierei per chiedergli se sta dormendo.
end

@repeat_observer_static_1
: I monitor mostrano le stesse vecchie frasi, tagliate in punti diversi.
CAT: Il montaggio peggiora a ogni replica.
end

@repeat_observer_static_2
: Per un attimo sembra comparire una parola intera. Poi torna il disturbo.
CAT: Non era importante.
CAT: Lo dico con grande sicurezza e nessuna prova.
end

@repeat_observer_static_3
: Lo schermo più piccolo sfarfalla. Quello accanto lo imita.
CAT: Un gruppo di lavoro molto produttivo.
end

@repeat_observer_static_4
: Una riga viene cancellata prima che tu finisca di leggerla.
CAT: Un sistema eccellente per non ricevere correzioni.
end

@repeat_observer_cables_1
: Due cavi identici entrano nello stesso fascio. È impossibile seguire quale sia quale.
CAT: Saranno identificabili dall'odore. È un sistema tecnico.
end

@repeat_observer_cables_2
: Un'etichetta è stata incollata sopra un'altra etichetta.
CAT: Documentazione aggiornata.
end

@repeat_observer_cables_3
: Il cavo più corto fa comunque un giro lunghissimo.
BIA: Avrà le sue ragioni.
CAT: Non diciamo così anche dei cavi, per favore.
end

@repeat_observer_cables_4
: Tutti i cavi spariscono dietro i mobili.
CAT: Ordine perfetto, visto dal davanti.
end

@repeat_observer_apples_1
: Non manca nemmeno una mela. Il cestino non spiega come sia possibile.
CAT: Non è tenuto a rispondere alle tue domande.
end

@repeat_observer_apples_2
: Le mele rosse sono tutte lucidissime.
CAT: C'è chi colleziona mele. C'è chi le conta.
end

@repeat_observer_apples_3
: Cerchi il segno del morso. Non lo trovi.
CAT: Non metterti a interrogare la frutta.
end

@repeat_observer_apples_4
: Il cestino è pieno come prima.
CAT: Nessuna ricevuta, nessun reclamo.
end

@repeat_observer_nayru_1
: NAYRU ronza. Da lui parte il canale di mana.
call observer_nayru_stickers
CAT: Sentito? Quel rumore significa che qualcun altro sta lavorando.
end

@repeat_observer_nayru_2
: Il canale di mana parte sempre da NAYRU.
call observer_nayru_stickers
CAT: Abbiamo un nome, un ronzio e una responsabilità. Molto più di parecchi uffici.
end

@repeat_observer_nayru_3
: NAYRU è acceso. Gli altri armadi restano in silenzio.
: Da NAYRU parte il canale di mana.
call observer_nayru_stickers
CAT: È il prezzo di essere affidabili.
end

@repeat_observer_nayru_4
: La targhetta dice NAYRU. Il canale di mana comincia qui.
call observer_nayru_stickers
CAT: Sì, hai letto bene. Puoi controllare anche dove va.
end

@repeat_observer_pirate_1
: Sul monitor il capitano senza volto continua a indicare l'orizzonte.
CAT: Una riunione di ciurma che poteva essere una mail.
end

@repeat_observer_pirate_2
: "~~ →♡ #█ ~". Il capitano aspetta una risposta.
CAT: Digli che il pappagallo è in ferie.
end

@repeat_observer_pirate_3
: Il cappello del capitano si muove appena. La faccia continua a non esserci.
CAT: Risparmio sui ritratti. Conosco il settore.
end

@repeat_observer_pirate_4
: Il mare sul monitor ha una sola onda, ripetuta all'infinito.
CAT: Un oceano molto economico. La ciurma non sembra lamentarsi.
end

@repeat_hub_tally_after_1
: Nessuna tacca nuova.
CAT: Ho smesso di aggiungerle quando sei arrivato.
CAT: Non serve controllare ogni minuto.
end

@repeat_hub_tally_after_2
: Le ultime tacche sono rimaste esattamente dov'erano.
CAT: Prima contavo. Adesso ho altro da fare.
CAT: Per esempio, seguirti mentre guardi il muro.
end

@repeat_hub_tally_after_3
: Fra una tacca e l'altra c'è lo stesso spazio di prima.
CAT: Sì. Sono ancora fermo a quel giorno.
CAT: Nel senso delle tacche. Cammino benissimo.
end

@repeat_hub_tally_after_4
: Il muro conserva i vecchi segni. Non ce ne sono di nuovi.
CAT: Puoi lasciarlo così.
CAT: Mi ricordo anche senza aggiungerne altre.
end
