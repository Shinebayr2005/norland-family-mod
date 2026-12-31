"""Draws the trait icons (128x128, transparent): a home with a newborn's face.
born: green home; garrison: steel-blue home with a sword; two: home in the colours of two peoples.
veteran: an old warrior's bearded face before a shield.
orphan: a grey-violet home with a child's sad face and a tear.
family: a red heart with father, mother and child in front of it.
Original drawings in the game's icon style: flat colour, darker rim of the same hue, dark outer line.
usage: python origin_icons.py born|garrison|two|veteran|orphan|family out.png   (needs Pillow)"""
import sys
from PIL import Image, ImageDraw
S = 8; KIND = sys.argv[1]
im = Image.new('RGBA', (128*S, 128*S)); D = ImageDraw.Draw(im)
DARK = (36, 36, 36, 255)
def grow(shapes, r, col):
    for kind, p in shapes:
        q = [(x*S, y*S) for x, y in p] if kind == 'poly' else p
        if kind == 'poly':
            D.polygon(q, fill=col)
            if r > 0:
                D.line(q+q[:2], fill=col, width=int(2*r*S), joint='curve')
                for x, y in q: D.ellipse([x-r*S, y-r*S, x+r*S, y+r*S], fill=col)
        else:
            x, y, rad = p; D.ellipse([(x-rad-r)*S, (y-rad-r)*S, (x+rad+r)*S, (y+rad+r)*S], fill=col)
def layered(shapes, main, rim, a=6.2, b=4.0, c=1.6):
    grow(shapes, a, DARK); grow(shapes, b, rim); grow(shapes, c, main)
if KIND == 'veteran':
    shield = [('poly', [(28, 26), (64, 18), (100, 26), (98, 66), (86, 90), (64, 108), (42, 90), (30, 66)])]
    layered(shield, (126, 156, 184, 255), (58, 84, 112, 255))
    beard = [('poly', [(42, 60), (86, 60), (84, 84), (64, 104), (44, 84)]), ('c', (64, 52, 23))]
    grow(beard, 3.4, DARK); grow(beard, 1, (138, 142, 148, 255)); grow(beard, -1, (222, 224, 226, 255))
    grow([('c', (64, 57, 17))], 1.4, (160, 124, 36, 255)); grow([('c', (64, 57, 17))], 0, (229, 194, 112, 255))
    grow([('poly', [(50, 68), (64, 63), (78, 68), (80, 80), (64, 86), (48, 80)])], 1, (222, 224, 226, 255))
    for s in (-1, 1):
        D.ellipse([(64+s*7-2.4)*S, 55*S, (64+s*7+2.4)*S, 60*S], fill=(60, 44, 18, 255))
        D.line([((64+s*3)*S, 52*S), ((64+s*12)*S, 50*S)], fill=(150, 154, 160, 255), width=int(3*S))
    D.arc([57*S, 66*S, 71*S, 76*S], 20, 160, fill=(92, 68, 24, 255), width=int(2.2*S))
    im.resize((128, 128), Image.LANCZOS).save(sys.argv[2], optimize=True); sys.exit()
if KIND == 'family':
    layered([('c', (46, 46, 21)), ('c', (82, 46, 21)), ('poly', [(27, 56), (101, 56), (64, 100)])], (198, 84, 78, 255), (124, 40, 40, 255))
    def head(x, y, r, hair, long):
        hh = [('c', (x, y-2, r+2))] + ([('poly', [(x-r-1, y-2), (x+r+1, y-2), (x+r+2, y+r+3), (x-r-2, y+r+3)])] if long else [])
        body = [('poly', [(x-r*.9, y+r+5), (x+r*.9, y+r+5), (x+r*1.25, 106), (x-r*1.25, 106)])]
        grow(body+hh, 3.4, DARK); grow(body, 0, (92, 122, 156, 255) if not long else (150, 104, 150, 255)); grow(hh, 0, hair)
        grow([('c', (x, y+2, r-1.5))], 0, (229, 194, 112, 255))
        for s in (-1, 1): D.ellipse([(x+s*r*.4-1.7)*S, y*S, (x+s*r*.4+1.7)*S, (y+4)*S], fill=(60, 44, 18, 255))
        D.arc([(x-r*.4)*S, (y+3)*S, (x+r*.4)*S, (y+r*.7)*S], 20, 160, fill=(92, 68, 24, 255), width=int(1.8*S))
    head(40, 62, 15, (110, 74, 40, 255), False); head(88, 64, 14, (166, 92, 44, 255), True); head(64, 84, 11, (160, 124, 36, 255), False)
    im.resize((128, 128), Image.LANCZOS).save(sys.argv[2], optimize=True); sys.exit()
# home: chimney, roof and walls in one silhouette
home = [('poly', [(32, 58), (60, 30), (88, 58), (82, 60), (82, 98), (38, 98), (38, 60)]), ('poly', [(77, 34), (84, 34), (84, 52), (77, 46)])]
COL = {'born': ((124, 178, 96, 255), (62, 106, 48, 255)), 'garrison': ((126, 156, 184, 255), (58, 84, 112, 255)), 'two': ((124, 178, 96, 255), (62, 106, 48, 255)), 'orphan': ((150, 138, 172, 255), (86, 74, 112, 255))}
main, rim = COL[KIND]
if KIND == 'garrison': # sword behind the roof
    blade = [('poly', [(18, 26), (22, 22), (30, 24), (62, 56), (56, 62), (24, 32)])]
    layered(blade, (206, 212, 216, 255), (110, 118, 126, 255), 5.2, 3.2, .8)
layered(home, main, rim)
if KIND == 'two': # right half in the second colour
    left = im.copy(); layered(home, (206, 140, 74, 255), (132, 78, 30, 255)); im.paste(left.crop((0, 0, 60*S, 128*S)), (0, 0))
    D.line([(60*S, 27*S), (60*S, 101*S)], fill=DARK, width=int(2.4*S))
if KIND != 'two':
    D.rounded_rectangle([44*S, 62*S, 58*S, 76*S], S, fill=rim); D.rounded_rectangle([46*S, 64*S, 56*S, 74*S], S//2, fill=DARK)
# newborn's face with one curl
X, Y, R = 86, 84, 21
curl = [('poly', [(X-3, Y-R+2), (X-5, Y-R-4), (X-1, Y-R-7), (X+4, Y-R-3), (X+4, Y-R+2)])]
grow(curl, 3.4, DARK); face = [('c', (X, Y, R))]; grow(face, 3.6, DARK); grow(curl, 1, (160, 124, 36, 255)); grow(face, 0, (160, 124, 36, 255)); grow(face, -2, (229, 194, 112, 255))
for s in (-1, 1):
    if KIND == 'orphan':
        D.ellipse([(X+s*8-2.3)*S, (Y-4)*S, (X+s*8+2.3)*S, (Y+1)*S], fill=(60, 44, 18, 255)); D.line([((X+s*4)*S, (Y-9)*S), ((X+s*12)*S, (Y-6)*S)], fill=(92, 68, 24, 255), width=int(2.2*S)); continue
    D.arc([(X+s*9-4.5)*S, (Y-6)*S, (X+s*9+4.5)*S, (Y+2)*S], 195, 345, fill=(92, 68, 24, 255), width=int(2.2*S))
    D.ellipse([(X+s*13-3.5)*S, (Y+1)*S, (X+s*13+3.5)*S, (Y+8)*S], fill=(235, 160, 149, 255))
if KIND == 'orphan':
    D.arc([(X-6)*S, (Y+7)*S, (X+6)*S, (Y+17)*S], 200, 340, fill=(92, 68, 24, 255), width=int(2.4*S))
    tear = [('c', (X-9, Y+9, 3.2)), ('poly', [(X-9, Y+2), (X-12, Y+8), (X-6, Y+8)])]
    grow(tear, 1.2, (48, 86, 120, 255)); grow(tear, 0, (140, 196, 232, 255))
else: D.arc([(X-6)*S, (Y)*S, (X+6)*S, (Y+11)*S], 20, 160, fill=(92, 68, 24, 255), width=int(2.4*S))
im.resize((128, 128), Image.LANCZOS).save(sys.argv[2], optimize=True)
