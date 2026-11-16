# Finale, nome del gatto ed epilogo.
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
EYES: Allora.
EYES: Il file col tuo nome non era rotto.
EYES: E non eri intrappolato da nessuna parte.
wait 800
EYES: Ho un po' esagerato. Per l'atmosfera.
choice
  "PERCHÉ?" -> finale_why
  "ERA TUTTO FINTO?" -> finale_fake
  "WTF" -> finale_wtf

@finale_why
EYES: Se ti dicevo "dai, giochiamo", rispondevi "dopo".
EYES: E poi avevo paura che te ne andassi. Ma soprattutto la prima.
goto finale_truth

@finale_wtf
EYES: Sì. Giusto.
EYES: Non ne vado fiero. Un pochino sì.
goto finale_truth

@finale_fake
EYES: La cornice sì. Cartongesso.
EYES: I ricordi no. Quelli erano tutti veri.

@finale_truth
EYES: Il fatto è che sono un gatto senza nome.
EYES: E qui dentro un gatto senza nome si resetta. Ogni volta.
if not read_access_log -> finale_needed
EYES: "Magari la prossima volta." L'ho scritto un sacco di volte.

@finale_needed
EYES: Serviva qualcuno che trovasse i pezzi.
EYES: E che si tenesse un disegnino scemo. Tu, per esempio.
if cat_clues < 3 -> finale_pets
EYES: Hai notato pure dove io non c'ero. Leggerissimamente inquietante.
if cat_clues < 6 -> finale_pets
EYES: Tutte le volte. Adesso ti tengo d'occhio anch'io.

@finale_pets
if cat_pets < 5 -> finale_worth
EYES: E mi hai accarezzato. Più volte. Senza chiedere.

@finale_worth
EYES: ...Quindi tenerti vale la pena. I guess.
wait 600
show actor bia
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
call bia_things_finale
BIA: Tommi, in realtà volevo farti un regalo.
BIA: Questa console. Gatto compreso.
EYES: "Gatto compreso." Come le batterie.
BIA: Le batterie non sono comprese.
show image pink_cat_notes 128 40

@finale_drawing
BIA: Lui l'ho preso da lì. Dal post-it.
EYES: Ero quello triste. Adesso sono quello felice. Più o meno.
if not kuromi_kept -> finale_drawing_kept
show image pink_kuromi_note 176 32
BIA: E Kuromi. Tu sei tornato indietro a prenderla.
EYES: Lei almeno non parla.

@finale_drawing_kept
show image pink_cat_notes 128 40
EYES: Per la cronaca, io non sono un disegno.
BIA: Boh.
EYES: Giusto.
show image cat_eyes 176 110
wait 600
EYES: Da questo schermo non esco.
EYES: Però posso restare. Se vuoi.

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
EYES: Ok. Non piango. Non ho le ghiandole.
EYES: Resta un problema: non ho ancora un nome.
BIA: Quello lo scegli tu.
EYES: Aspetta. Il nome me lo dà LUI?
BIA: Sì.
EYES: ...Ho un po' paura.

# La tastiera scrive il nome proposto in {CAT_NAME}; lo stato si salva solo alla conferma.
@finale_name
special name_entry
SYSTEM: NOME PROPOSTO: {CAT_NAME}
EYES: ...Mi vuoi chiamare così?
choice
  "CONFERMA" -> finale_name_ok
  "MODIFICA" -> finale_name

@finale_name_ok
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

# Epilogo.
wait 800
SYSTEM: UTENTE: TOMMI
SYSTEM: COMPANION: {CAT_NAME}
SYSTEM: STATO: A CASA
BIA: Buon compleanno, amore. ♡
BIA: Venticinque. Un quarto di secolo.
EYES: E ti è servito comunque un gatto per aprire una porta.
BIA: Era una porta difficile.
EYES: Io ho un nome da trenta secondi. Quindi è anche il mio compleanno.
BIA: Non funziona così.
EYES: Adesso sì.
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
# Sblocco e fine storia si salvano insieme: spegnendo prima, si riparte dall'HUB e la porta riporta qui.
set companion_unlocked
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
