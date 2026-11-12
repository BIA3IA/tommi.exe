# Battute per le visite successive

`story/object_repeats.story` contiene 18 mazzi da quattro varianti: 72 letture successive,
con qualche diramazione per lo stato della stanza. Il catalogo usato dal gioco è
`src/game/object_bark_catalog.h`.

La prima visita e la seconda lettura restano negli script originali. Dalla terza interazione,
il gioco può scegliere una variante del relativo mazzo. Le varianti non cambiano flag,
contatori, premi o progressione. Il codice di selezione evita una ripetizione immediata e usa
il mazzo intero prima di ricominciare.

Gli oggetti coperti sono:

- HUB: ciotola, tacche, cuscino, finestra e pianta.
- Biblioteca: scaffali dei nomi decorativi.
- Stazione: terminale meteo, cartelli, panchina, pozzanghera, oggetti smarriti e distributore.
- Osservatore: occhio, monitor con disturbi, cavi, mele, NAYRU e monitor del pirata.

Le letture dell'occhio cambiano dopo il saluto dell'Observer; l'occhio resta aperto. La panchina e il
terminale meteo distinguono prima e dopo la cessazione della pioggia. Tutte le varianti di
NAYRU ricordano che il canale di mana parte da lui. I cartelli mantengono i nomi delle città
o il gattino di ZÜRICH. Dopo `memory_3`, le tacche ricordano che il gatto ha smesso di aggiungerle:
le varianti conservano il ricordo, con commenti diversi.

Restano fuori il terminale dell'HUB (storia del G5 e rivelazione), i passaggi, i menu degli
NPC, il catalogo, il fermalibri e la fessura delle restituzioni, i controlli degli enigmi e
il tavolino della Stazione che gestisce il disegno e Kuromi. L'aula non ha ancora flag di
prima lettura per i suoi oggetti; non ne vengono aggiunti soltanto per questo repertorio.
Le informazioni necessarie agli enigmi restano sempre consultabili negli script originali.
