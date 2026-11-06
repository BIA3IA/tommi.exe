# G5 / GPU

Originale generato con la skill imagegen (tool integrato).
Asset: 224×176, posizione (128, 24), opaco, palette di 32 colori
(17 colori RGB565 distinti dopo la conversione).

Rigenerazione dell’asset dall’originale, dalla radice del repository:

```sh
uv run --project tools python - <<'PYTHON'
from PIL import Image
im = Image.open("art_src/g5/g5_gpus.png").convert("RGB")
im = im.resize((224, 176), Image.Resampling.NEAREST)
im.quantize(colors=32, dither=Image.Dither.NONE).save("assets/images/g5_gpus.png")
PYTHON
```

Prompt originale:

Use case: illustration-story. Original pixel art game illustration, wide 5:4 composition intended to downsample to 224x176 pixels. A generic unbranded brushed aluminium early-2000s tower computer with perforated front grille and upper/lower carry handles, Power Mac G5 inspired but absolutely no Apple logo or branding. Beside the tower a comically tall precariously wobbly stack of exactly FOUR separate green graphics cards, each with one distinct black cooling fan, gold connector edge, metal bracket, alternating tilts. Stack taller than tower. A small squat CRT monitor at bottom right reads exactly NO SIGNAL in large crisp pale mint pixel letters on black screen. Entire scene fits inside frame with a little margin. Dark navy solid background, limited 24-color palette, crisp chunky pixel clusters, no antialiasing, no gradients, no photorealism, humorous affectionate retro adventure game inventory illustration. Cool silver tower, green cards, amber accents. Clear separated silhouettes, legible at tiny scale. No extra text or watermark.
