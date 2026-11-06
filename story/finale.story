# Finale, nome del gatto, epilogo: STORIA.md §8, §9, §10
# Nel finale il gatto è solo due occhi nel buio: parla come EYES, senza ritratto.

@finale
music stop
fade out
room VOID center
hide actor tommi
hide actor bia
show image cat_eyes 176 110
fade in
wait 1200
EYES: Non è mai mancato nessun file.
EYES: Nessuno ti ha rubato il nome.
EYES: E non sei mai stato intrappolato qui.
wait 800
EYES: Quella parte me la sono inventata.
choice
  "PERCHÉ?" -> finale_why
  "HAI MENTITO." -> finale_lied
  "WTF" -> finale_wtf

@finale_why
EYES: Perché avevo paura che te ne andassi.
goto finale_truth

@finale_wtf
EYES: ...Giusto.
EYES: Sì. Ho mentito.
EYES: Non ne vado fiero.
goto finale_truth

@finale_lied
EYES: Sì.
EYES: Non ne vado fiero.

@finale_truth
EYES: Sono stato fatto per restare qui.
EYES: Ma nessuno mi ha mai finito.
EYES: Non ho un nome.
EYES: E senza un nome, questo posto si resetta.
EYES: Ogni volta.
if not read_access_log -> finale_needed
EYES: "Magari la prossima volta."
EYES: L'ho scritto un sacco di volte.

@finale_needed
EYES: Mi serviva qualcuno che trovasse i pezzi.
EYES: Qualcuno che notasse i dettagli.
EYES: Qualcuno che si tenesse un disegnino scemo.
EYES: Qualcuno che tornasse anche dopo che gli avevo mentito.
if cat_clues < 3 -> finale_pets
EYES: Qualcuno che notasse gli spazi vuoti che facevo finta di non vedere.
if cat_clues < 6 -> finale_pets
EYES: Tutti quanti. Leggerissimamente terrificante.

@finale_pets
if cat_pets < 5 -> finale_worth
EYES: Qualcuno che accarezzasse un gatto maleducato. Più volte.

@finale_worth
EYES: Tu l'hai fatto.
EYES: ...Quindi tenerti ne vale la pena. I guess.
wait 600
show actor bia
walk bia to tommi
BIA: Non dovevi spaventarlo così tanto.
EYES: Il copione l'hai approvato tu.
BIA: Kind of.
EYES: AVEVI DETTO CHE ANDAVA BENE.
BIA: I guess.
EYES: Non posso lavorare in queste condizioni.
if not trusted_bia -> finale_doubted
BIA: Grazie per esserti fidato di me, là dentro.
goto finale_gift

@finale_doubted
BIA: E hai fatto bene a dubitare. Un pochino.

@finale_gift
BIA: Tommi, in realtà volevo farti un regalo.
BIA: Qualcosa che potessi tenere sulla scrivania.
BIA: Una cosa un po' strana.
BIA: Kind of come noi.
EYES: Ti prego, non farla diventare una cosa sentimentale.
BIA: Decidi tu.
EYES: ...
show image pink_cat_notes 128 40

@finale_drawing
BIA: Ti ricordi i gattini che ti avevo disegnato?
BIA: Quello triste e poi quello felice. Sui post-it rosa.
if not kuromi_kept -> finale_drawing_kept
show image pink_kuromi_note 176 32
BIA: E Kuromi. Non mi piaceva, volevo lasciarla lì.
BIA: Tu sei tornato indietro a prenderla.
EYES: Anche qui.

@finale_drawing_kept
show image pink_cat_notes 128 40
BIA: Mi piaceva che li avessi tenuti.
BIA: Quindi ne ho fatto uno che potesse restare con te.
EYES: Tecnicamente, io non sono il disegno.
BIA: Boh.
EYES: Giusto.
show image cat_eyes 176 110
wait 600
EYES: Non posso uscire da questo schermo.
EYES: Però posso restare qui.
EYES: Se vuoi.

@finale_keep
EYES: ...Mi tieni con te?
choice
  "SÌ" -> finale_kept
  "NON ANCORA" -> finale_not_yet
  "I GUESS" -> finale_kept_guess

@finale_not_yet
EYES: Ok.
EYES: Aspetto.
EYES: Sono bravo ad aspettare.
wait 1500
goto finale_keep

@finale_kept_guess
EYES: ...Vale.
EYES: Lo conto come un sì.

@finale_kept
EYES: ...Davvero?
EYES: Mh.
EYES: Non me l'aspettavo.
EYES: C'è solo un problema.
EYES: Non ho ancora un nome.
BIA: Quello lo scegli tu.
EYES: Aspetta. Il nome me lo dà LUI?
BIA: Sì.
EYES: ...Mi sembra giusto.

# §9: la tastiera scrive il nome proposto in {CAT_NAME}; lo stato si salva solo alla conferma.
@finale_name
special name_entry
SYSTEM: NOME PROPOSTO: {CAT_NAME}
EYES: ...Mi vuoi chiamare così?
choice
  "CONFERMA" -> finale_name_ok
  "MODIFICA" -> finale_name

@finale_name_ok
set companion_unlocked
checkpoint
SYSTEM: NOME REGISTRATO: {CAT_NAME}
SYSTEM: IDENTITÀ COMPLETA.
SYSTEM: CASA ASSEGNATA.
if not station_ticket -> finale_named
SYSTEM: BIGLIETTO CONVALIDATO. PASSEGGERO: {CAT_NAME}.
EYES: Hai tenuto il biglietto.
EYES: Ma certo che hai tenuto il biglietto.

@finale_named
EYES: {CAT_NAME}.
EYES: ...
EYES: Mi piace.
EYES: Non farne una cosa strana.
BIA: È bellissimo.
EYES: Lo diresti di qualsiasi cosa.
BIA: Forse.

# §10 Epilogo
wait 800
SYSTEM: UTENTE: TOMMI
SYSTEM: COMPANION: {CAT_NAME}
SYSTEM: STATO: A CASA
BIA: Buon compleanno, amore. ♡
BIA: Venticinque. Un quarto di secolo.
EYES: E ti è servito comunque un gatto per aprire una porta.
BIA: Era una porta difficile.
BIA: Spero che questa piccola cosa ti faccia sorridere.
BIA: Anche quando non sono lì con te.
EYES: È dolce da far schifo.
BIA: Vuoi un bacino anche tu?
EYES: ...
EYES: Kind of.
sfx kiss
if not kiss_1 -> finale_credits
if not kiss_2 -> finale_credits
if not kiss_3 -> finale_credits
SYSTEM: SEGRETO TROVATO — TUTTI I BACINI RACCOLTI.
sfx kiss
BIA: Questo è bonus.
EYES: Esistono i bacini BONUS?
BIA: Decidi tu.
EYES: Mi pento di aver imparato a parlare.

@finale_credits
set story_completed
clear replay_active
checkpoint
special birthday
hide actor bia
hide image
wait 1200
show image cat_eyes_half 176 110
wait 400
show image cat_eyes 176 110
wait 600
EYES: Be'.
EYES: Quindi adesso siamo coinquilini. I guess.
special companion
end

@finale_bia
BIA: Ciao amore.
