# Prologo: STORIA.md §2

@boot
hide image
hide actor tommi
hide actor bia
wait 1200
SYSTEM: INIZIALIZZAZIONE...
SYSTEM: CARICAMENTO MEMORIE...{p:600}
SYSTEM: {shake}ERRORE.{/shake}
SYSTEM: IDENTITÀ INCOMPLETA.
wait 600
show image cat_eyes_half 176 110
wait 300
show image cat_eyes 176 110
wait 700
EYES: Oh.
EYES: Non dovresti essere qui. Non ancora.
EYES: ...{p:500}Tommi?
EYES: Interessante.
EYES: Premi A se riesci a leggere.
EYES: Oh. L'hai premuto.
EYES: Tanto l'avresti premuto comunque, no?
EYES: Qui il testo funziona così.
EYES: Ti ricordi cos'è successo?
# Due "NO": la scelta è finta, e il gatto se ne accorge.
choice
  "NO" -> boot_no
  "NO" -> boot_other_no

@boot_other_no
EYES: ...Hai scelto l'altro "no".
EYES: Audace.

@boot_no
EYES: Bene.
EYES: Neanch'io.
EYES: C'è un file con il tuo nome sopra.
EYES: Il resto manca.
EYES: Questa console non si accende davvero finché non ritrovi i tuoi ricordi.
EYES: Quattro. Sparsi in quattro stanze.
EYES: Ognuno accende un sigillo su una porta.
EYES: E dietro la porta c'è una cosa per te.
EYES: Che cosa, non te lo dico. Non insistere.
wait 1200
EYES: ...Siete in ritardo, comunque. Come sempre.
EYES: Il tempo qui dentro è un'opinione soggettiva.
EYES: Kind of.
show image cat_eyes_half 176 110
EYES: Non guardarmi così.
show image cat_eyes 176 110
EYES: Le regole non le ho scritte io.
choice
  "CHI SEI?" -> boot_who
  "DOVE SONO?" -> boot_where
  "WAIT WYM" -> boot_wym

@boot_who
EYES: Un gatto.
EYES: Prossima domanda.
EYES: Era una battuta. Non c'è una prossima domanda.
goto boot_door

@boot_where
EYES: In un posto piccolo.
EYES: Quattrocentottanta per trecentoventi.
EYES: Però si vede benissimo.
goto boot_door

@boot_wym
EYES: "wym."
EYES: Qui dentro puoi usare parole intere.
EYES: ...Lo so cosa vuol dire. Non sono vecchio.

@boot_door
EYES: Dai. Ti faccio vedere la porta.
EYES: La odierai.
wait 400
fade out
hide image
show actor tommi
room HUB start
fade in
end
