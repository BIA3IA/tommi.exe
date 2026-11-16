# Piccole cose dimenticate: facoltative, senza effetti sugli enigmi.

@bia_clip
if bia_clip_found -> bia_things_done
: Accanto al tappeto, una molletta per capelli viola. Sopra c'è un personaggino dei cartoni.
CAT: Qualcuno legge sdraiato e perde pezzi. Abbiamo una sospettata.
choice
  "PRENDI" -> bia_clip_take
  "LASCIA" -> bia_things_done

@bia_clip_take
set bia_clip_found
sfx item
: Raccogli la molletta di Bia. Meglio ridargliela.
checkpoint
end

@bia_keys
if bia_keys_found -> bia_things_done
: Un mazzo di chiavi per terra. Il portachiavi è viola e dice NYX.
CAT: Nyx. La dea della notte. O una Mercedes viola, a giudicare dal telecomando.
choice
  "PRENDI" -> bia_keys_take
  "LASCIA" -> bia_things_done

@bia_keys_take
set bia_keys_found
sfx item
: Metti in tasca le chiavi di Nyx.
checkpoint
end

@bia_esp32
if bia_esp32_found -> bia_things_done
: Accanto ai banchi, un ESP32 con qualche piedino già saldato.
: Vicino c'è il saldatore. Spento, per fortuna.
CAT: Saldature lucide, a cono. Qualcuno ha avuto un buon maestro.
choice
  "PRENDI" -> bia_esp32_take
  "LASCIA" -> bia_things_done

@bia_esp32_take
set bia_esp32_found
sfx item
: Raccogli ESP32 e saldatore. Il saldatore, dal manico.
checkpoint
end

@bia_switch
if bia_switch_found -> bia_things_done
: Per terra, uno switch di tastiera sfuso. Lo stelo è blu.
CAT: Fa click anche da solo, senza tastiera. Che coraggio.
choice
  "PRENDI" -> bia_switch_take
  "LASCIA" -> bia_things_done

@bia_switch_take
set bia_switch_found
sfx item
: Raccogli lo switch. Fa click.
checkpoint
end

@bia_things_done
end

# Chiamato quando si parla a Bia, anche se sta seguendo Tommi in un'altra stanza.
@bia_return_things
if not postit_drawn -> bia_return_clip
call postit_delivery

@bia_return_clip
if not bia_clip_found -> bia_return_keys
if bia_clip_returned -> bia_return_keys
set bia_clip_returned
BIA: La mia molletta! Mi cadevano i capelli sul libro.
CAT: Tragedia evitata.
BIA: Grazie, Tommi.
checkpoint

@bia_return_keys
if not bia_keys_found -> bia_return_esp32
if bia_keys_returned -> bia_return_esp32
set bia_keys_returned
BIA: Le chiavi di Nyx! Ero già pronta a tornare a piedi.
CAT: Da Zurigo?
BIA: Kind of. Grazie, amore.
checkpoint

@bia_return_esp32
if not bia_esp32_found -> bia_return_switch
if bia_esp32_returned -> bia_return_switch
set bia_esp32_returned
BIA: Il mio ESP32! Lo stavo finendo.
BIA: Le saldature le ho fatte io. Come mi hai insegnato tu.
CAT: Sono quasi dritte.
BIA: Sono dritte.
checkpoint

@bia_return_switch
if not bia_switch_found -> bia_return_end
if bia_switch_returned -> bia_return_end
set bia_switch_returned
BIA: Uno switch! Chissà da quale tastiera è scappato.
CAT: Da una delle tue.
BIA: I guess. Grazie, Tommi.
checkpoint

@bia_return_end
return

@bia_things_finale
if not bia_clip_returned -> bia_return_end
if not bia_keys_returned -> bia_return_end
if not bia_esp32_returned -> bia_return_end
if not bia_switch_returned -> bia_return_end
BIA: Mi hai riportato pure tutte le cose che avevo dimenticato in giro.
EYES: Quattro ricordi e quattro oggetti smarriti. Questo è un trasloco.
BIA: I guess. Però grazie.
return
