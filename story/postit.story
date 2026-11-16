# Un regalo facoltativo, senza condizioni sul soggetto o sulla bravura nel disegno.

@postit_quest
special check_postit
if postit_drawn -> postit_offer
BIA: Mi disegni un gatto?
CAT: Finalmente una commissione seria.
BIA: Ho dei post-it rosa. Puoi usare questi.
choice
  "CI PROVO" -> postit_draw
  "DOPO" -> postit_later

@postit_draw
special draw_postit
if not postit_drawn -> postit_later
checkpoint

@postit_offer
BIA: Hai finito?
choice
  "TE LO REGALO" -> postit_give
  "LO TENGO ANCORA UN PO'" -> postit_later

@postit_give
call postit_gift
end

@postit_gift
special check_postit
if not postit_drawn -> postit_missing
special show_postit
BIA: Questo lo tengo.
CAT: Non mi somiglia per niente. {p:400}...Però va bene.
BIA: Grazie, Tommi.
set postit_given
checkpoint
return

@postit_missing
BIA: Il foglio non c'è più. Ne facciamo un altro quando vuoi.
return

@postit_later
BIA: Va bene. I fogli restano qui.
end

# La consegna resta disponibile anche se Bia sta seguendo Tommi in un'altra stanza.
@postit_delivery
if postit_given -> postit_delivery_end
special check_postit
if not postit_drawn -> postit_delivery_end
BIA: Quello è per me?
choice
  "TE LO REGALO" -> postit_delivery_give
  "DOPO" -> postit_delivery_end

@postit_delivery_give
call postit_gift

@postit_delivery_end
return
