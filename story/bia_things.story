# Piccole cose dimenticate: facoltative, senza effetti sugli enigmi.

@bia_glasses
if bia_glasses_found -> bia_things_done
: Sul tappeto, un paio di occhiali viola. Una stanghetta è rimasta aperta.
CAT: Qualcuno sta leggendo senza vedere. Abbiamo una sospettata.
choice
  "PRENDI" -> bia_glasses_take
  "LASCIA" -> bia_things_done

@bia_glasses_take
set bia_glasses_found
sfx item
: Raccogli gli occhiali di Bia. Meglio ridarglieli.
checkpoint
end

@bia_charger
if bia_charger_found -> bia_things_done
: Un caricabatterie chiaro, col cavo arrotolato male. Ha un adesivo viola.
CAT: Un altro reperto del mercatino?
: Sull'adesivo c'è scritto BIA.
choice
  "PRENDI" -> bia_charger_take
  "LASCIA" -> bia_things_done

@bia_charger_take
set bia_charger_found
sfx item
: Metti da parte il caricabatterie di Bia.
checkpoint
end

@bia_bottle
if bia_bottle_found -> bia_things_done
: Una borraccia azzurra accanto ai banchi. Sul fianco, un piccolo cuore viola.
CAT: Studiare, parlare, dimenticare di bere. Programma del corso.
choice
  "PRENDI" -> bia_bottle_take
  "LASCIA" -> bia_things_done

@bia_bottle_take
set bia_bottle_found
sfx item
: Raccogli la borraccia di Bia.
checkpoint
end

@bia_card
if bia_card_found -> bia_things_done
: Una tessera con un laccetto viola. La foto è di Bia.
CAT: Entità non autorizzata. Documento abbandonato autorizzatissimo.
choice
  "PRENDI" -> bia_card_take
  "LASCIA" -> bia_things_done

@bia_card_take
set bia_card_found
sfx item
: Raccogli la tessera. Questa conviene non lasciarla qui.
checkpoint
end

@bia_things_done
end

# Chiamato quando si parla a Bia, anche se sta seguendo Tommi in un'altra stanza.
@bia_return_things
if not bia_glasses_found -> bia_return_charger
if bia_glasses_returned -> bia_return_charger
set bia_glasses_returned
BIA: I miei occhiali! Li stavo cercando.
CAT: Con cosa?
BIA: Grazie, Tommi. Kind of mi servivano.
checkpoint

@bia_return_charger
if not bia_charger_found -> bia_return_bottle
if bia_charger_returned -> bia_return_bottle
set bia_charger_returned
BIA: Ah. Il caricabatterie era lì?
CAT: C'era anche scritto il tuo nome. Era più organizzato di te.
BIA: Boh. Adesso lo tengo io. Grazie.
checkpoint

@bia_return_bottle
if not bia_bottle_found -> bia_return_card
if bia_bottle_returned -> bia_return_card
set bia_bottle_returned
BIA: La borraccia! Avevo sete, infatti.
CAT: Un indizio sottile.
BIA: Grazie, amore.
checkpoint

@bia_return_card
if not bia_card_found -> bia_return_end
if bia_card_returned -> bia_return_end
set bia_card_returned
BIA: La tessera. L'avevo cercata in tutte le tasche.
CAT: Ti manca la tasca "sul pavimento dell'Osservatore".
BIA: Quella non ce l'ho ancora. Grazie, Tommi.
checkpoint

@bia_return_end
return

@bia_things_finale
if not bia_glasses_returned -> bia_return_end
if not bia_charger_returned -> bia_return_end
if not bia_bottle_returned -> bia_return_end
if not bia_card_returned -> bia_return_end
BIA: Mi hai riportato pure tutte le cose che avevo dimenticato in giro.
EYES: Quattro ricordi e quattro oggetti smarriti. Questo è un trasloco.
BIA: I guess. Però grazie.
return
