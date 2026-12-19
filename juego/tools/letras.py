"""Convierte glifos y el rótulo en una máscara para OpenGL. Solo es necesario al cambiar el diseño."""
from pathlib import Path
import zlib, subprocess, os
from PIL import Image, ImageDraw, ImageFont

out = Path(__file__).resolve().parents[1] / 'datos'
def font(family, size):
    path = subprocess.check_output(['fc-match','-f','%{file}',family]).decode()
    return ImageFont.truetype(path, size)

img = Image.new("L",(2048,1024),0)
draw = ImageDraw.Draw(img)
f = font('Inter Display:style=Black',72)
print(f.getname())
glyphs = ['{}'] * 256
x=y=line=4
for code in list(range(32,127))+[ord(c) for c in '¡¿ÁÉÍÓÚÜÑáéíóúüñ·º']:
    c=chr(code)
    l,t,r,b=draw.textbbox((0,0),c,font=f,anchor="ls")
    w=r-l+4; h=b-t+4
    if x+w>=img.width: x=4; y+=line+6; line=0
    draw.text((x-l+2,y-t+2),c,255,font=f,anchor="ls")
    glyphs[code]='{%d,%d,%d,%d,%d,%d,%.4ff}'%(x,y,w,h,l-2,t-2,f.getlength(c))
    x+=w+6; line=max(line,h)
y+=line+5
# Capas de las dos palabras del logotipo. El color y la inclinación los pone el juego.
title=font('Inter Display:style=Black',192)
x=4
line=0
art=[]
for stroke in (14,0):
    for word in ('ISLA','TURBO'):
        l,t,r,b = draw.textbbox((0,0),word,font=title,anchor='ls',stroke_width=16)
        w=r-l+4; h=b-t+4
        if x+w>=img.width: x=4; y+=line+6; line=0
        draw.text((x-l+2,y-t+2),word,255,font=title,anchor='ls',stroke_width=stroke,stroke_fill=255)
        art.append('{%d,%d,%d,%d,0,0,0}'%(x,y,w,h))
        x+=w+6; line=max(line,h)
assert y+line<1024, y+line
print("Rótulo:", art, y+line)
data = zlib.compress(img.tobytes(),9)
(out/'glifos.z').write_bytes(data)
(out/'glifos.h').write_text('// Generado por tools/letras.py\nstruct Glyph { short x,y,w,h,l,t; float adv; };\nstatic const Glyph glyph[256]={\n'+',\n'.join(glyphs)+'\n};\nstatic const Glyph title[] = {'+','.join(art)+'};\n')
