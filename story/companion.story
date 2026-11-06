# Companion Mode: STORIA.md §11. Gli occhi li disegna CompanionRoom; qui menu e battute.
# Le battute casuali sono le etichette companion_line_N (N da 1 in su, senza buchi).

@companion_menu
EYES: Sì?
choice
  "PARLA" -> companion_talk
  "BIA" -> companion_bia
  "MEMORIE" -> companion_memories
  "ALTRO…" -> companion_menu_more

@companion_menu_more
choice
  "AUDIO" -> companion_sound
  "RIGIOCA" -> companion_replay
  "CHIUDI" -> companion_close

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

@companion_close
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
