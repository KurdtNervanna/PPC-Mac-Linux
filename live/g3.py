# The words under a G3's letters, for the discs that can't start one yet: g3.py PICTURE FONT OUT (build/disc.sh, system/disc.sh)
import sys; from PIL import Image, ImageDraw, ImageFont
i = Image.open(sys.argv[1]); d = ImageDraw.Draw(i)
for y, size, c, t in ((522, 28, (186, 191, 202), "This disc can't start a G3 yet"), (566, 20, (118, 124, 138), "It is for Macs with a G4 or a G5.  Esc: the menu")):
    f = ImageFont.truetype(sys.argv[2], size); d.text(((1024 - d.textlength(t, font=f)) / 2, y), t, font=f, fill=c)
i.save(sys.argv[3], optimize=True)
