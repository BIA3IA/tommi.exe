# Logo PoliNetwork

`Logo.svg` è il logo fornito da Bia, scaricato da
[PoliNetworkOrg/Logo](https://github.com/PoliNetworkOrg/Logo/blob/master/Logo.svg).
L'originale viene conservato senza ridisegnarlo.

L'adesivo da 16×16 px è usato sulla panca dell'HUB, sul carrello della Biblioteca,
sul cartellone della Stazione, sul poster dell'Aula e sull'armadio FARORE.
Ogni supporto era già interattivo: i relativi script contengono le battute su
PoliNetwork e sul video «Entra nel team IT di PoliNetwork. Link in bio!».

Per rigenerarlo serve `rsvg-convert`, oltre all'ambiente Python già usato dai prop:

```sh
uv run --project tools python art_src/polinetwork/process.py
uv run --project tools python tools/build_assets.py
```

La conversione mantiene quattro colori e trasparenza netta, senza sfumature alfa.
Non modifica le mappe, le collisioni o le aree d'interazione.
