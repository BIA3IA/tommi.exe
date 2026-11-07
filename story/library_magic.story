# Extra facoltativo: il libro di Bia non modifica gli enigmi della Biblioteca.

@library_spellbook
if ex_library_spellbook -> library_spellbook_again
set ex_library_spellbook
checkpoint
: Un libro verde petrolio, appoggiato sul tappeto. Steli dorati si intrecciano sulla copertina.
BIA: Quello è mio. Il libro degli incantesimi. Art Nouveau.
CAT: Pure il mana ha una direzione artistica.
goto library_spellbook_menu

@library_spellbook_again
: Nel libro c'è una pagina con l'orecchia. Un'orecchia disegnata.
CAT: Qualcuno ha scarabocchiato un gatto sul manuale. Approvo.

@library_spellbook_menu
choice
  "LEGGI" -> library_spellbook_read
  "PROVA UN INCANTESIMO" -> library_spellbook_cast
  "CHIUDI" -> library_spellbook_done

@library_spellbook_read
: "Evocazioni domestiche. Non risolvono i problemi. Tengono compagnia mentre ci pensi."
: Sul margine: "Per accorciare un corridoio, rivolgersi a Palkia. Questo libro fa cose più piccole."
BIA: Io faccio le magie. Lui vuole automatizzare pure il mana.
CAT: Divisione dei compiti. Terrificante.
end

@library_spellbook_cast
special library_spell
sfx item
wait 1100
: Dal libro si alza un piccolo gatto di carta, circondato da scintille di mana.
CAT: Un altro gatto? Non avevamo concordato un altro gatto.
BIA: È di carta. Non ti ruba la ciotola.
CAT: ...Va bene. Ma niente promozioni.
end

@library_spellbook_done
end
