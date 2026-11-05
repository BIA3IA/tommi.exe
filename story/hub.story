# HUB: STORIA.md §2 (porta, specchio) e §3 (Bia, gatto)

@hub_door
SYSTEM: 0/3 MEMORIE RIPRISTINATE.
CAT: Non si apre.
CAT: Ovviamente.
end

@hub_mirror
SYSTEM: UTENTE: TOMMI
SYSTEM: STATO: RICONOSCIUTO
SYSTEM: SOGGETTO: {shake}[OSCURATO]{/shake}
CAT: Sarà un bug.
end

@bia_hub
if kiss_1 -> bia_hub_help
if bia_met -> bia_hub_kiss_again
set bia_met
BIA: Oh, eccoti.
CAT: Come hai fatto a entrare qui?
BIA: Boh.
CAT: Non è una risposta.
BIA: Kind of.
CAT: ...
BIA: Ciao amore. Vuoi un bacino?
goto bia_hub_kiss

@bia_hub_kiss_again
BIA: Il bacino è ancora qui, eh. Lo vuoi?

@bia_hub_kiss
choice
  "SÌ" -> bia_hub_kiss_yes
  "NON ORA" -> bia_hub_kiss_later

@bia_hub_kiss_yes
set kiss_1
BIA: Mwah. Ora vai, detective.
end

@bia_hub_kiss_later
BIA: Va bene. Te lo tengo da parte.
end

@bia_hub_help
choice
  "SAI COSA STA SUCCEDENDO?" -> bia_hub_knows
  "NIENTE." -> bia_hub_nothing

@bia_hub_knows
BIA: Non lo so.
CAT: Lo sa.
BIA: Forse.
end

@bia_hub_nothing
BIA: Decidi tu.
end

@cat_interact
CAT: Che c'è.
