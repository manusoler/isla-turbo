#!/usr/bin/python3
"""Maqueta la guía de bolsillo en PDF a partir de las capturas del juego."""
from pathlib import Path
import math
import cairo
import gi

gi.require_version("Pango", "1.0")
gi.require_version("PangoCairo", "1.0")
from gi.repository import Pango, PangoCairo

base = Path(__file__).resolve().parents[2]
w, h = 432, 768
output = base / "build" / "Guia-IslaTurbo.pdf"
output.parent.mkdir(exist_ok=True)
doc = cairo.PDFSurface(str(output), w, h)
doc.set_metadata(cairo.PDF_METADATA_TITLE, "Isla Turbo · Guía de bolsillo")
doc.set_metadata(cairo.PDF_METADATA_AUTHOR, "Isla Turbo")
c = cairo.Context(doc)
ink, white, violet = "102745", "ffffff", "b997ff"
yellow, sky, mint = "ffcf2d", "47e5ff", "66f0bb"
paper, sub = "eef6ff", "355374"

def color(hexcode):
    return tuple(int(hexcode[i:i+2],16)/255 for i in (0,2,4))

def rect(x,y,width,height,r,fill):
    if r:
        c.new_sub_path()
        for a,(px,py) in enumerate(((x+width-r,y+r),(x+width-r,y+height-r),(x+r,y+height-r),(x+r,y+r))):
            c.arc(px,py,r,(a-1)*math.pi/2,a*math.pi/2)
        c.close_path()
    else:
        c.rectangle(x,y,width,height)
    if fill:
        c.set_source_rgb(*color(fill))
        c.fill()

def label(x,y,s,size=16,weight=600,paint=ink,limit=400):
    layout=PangoCairo.create_layout(c)
    f=Pango.FontDescription()
    f.set_family("Inter Display, Inter, DejaVu Sans")
    f.set_weight(Pango.Weight(min(Pango.Weight.__enum_values__, key=lambda x: abs(x-weight))))
    f.set_absolute_size(round(Pango.SCALE*size))
    layout.set_font_description(f)
    layout.set_text(s,-1)
    width,height=layout.get_pixel_size()
    if width>limit or y+height>h:
        raise ValueError(f"{s} mide {width} y necesita caber en {limit} a la altura {y}")
    c.move_to(x,y)
    c.set_source_rgb(*color(paint))
    PangoCairo.show_layout(c,layout)
    return width

def shot(img,y,area=None):
    photo=cairo.ImageSurface.create_from_png(str(base / "juego" / "guia" / (img+".png")))
    x=18
    left,top,pw,ph=area or (0,0,photo.get_width(),photo.get_height())
    factor=(w-2*x)/pw
    height=factor*ph
    c.save()
    rect(x-2,y-2,w-2*x+4,height+4,16,white)
    rect(x,y,w-2*x,height,14,None)
    c.clip()
    c.translate(x,y)
    c.scale(factor,factor)
    c.set_source_surface(photo,-left,-top)
    c.get_source().set_filter(cairo.FILTER_BEST)
    c.paint()
    c.restore()

def header(n,title,accent,bottom=228):
    rect(0,0,w,h,0,paper)
    rect(0,0,w,bottom,0,ink)
    c.save()
    c.translate(24,18)
    c.transform(cairo.Matrix(1,0,-0.13,1,0,0))
    left=label(0,0,"ISLA",21,950,white)
    label(left+3,0,"TURBO",21,950,yellow)
    c.restore()
    for i in range(6):
        rect(w-154+22*i,26,18,7,3.5,accent if i==n-1 else "385475")
    label(21,51,title,37,900,white,393)

def step(y,n,title,description,accent):
    rect(22,y+1,36,36,18,accent)
    label(34,y+6,str(n),20,900)
    label(70,y-2,title,21,850,ink,344)
    label(70,y+27,description,17,550,sub,344)

def footer(hint,accent):
    rect(16,675,400,77,16,ink)
    rect(29,692,5,43,2.5,accent)
    label(46,691,hint,16,650,white,356)
    c.show_page()

header(1,"¡A conducir!",yellow)
shot("conducir",113)
step(357,1,"Mantén pulsado Gas","Toca las flechas para girar. Si sueltas\nlos botones, el coche frena solo.",mint)
step(459,2,"Gira con un dedo","Mantén pulsada una flecha. El coche\navanza despacio mientras gira.",sky)
step(561,3,"Prueba la marcha atrás","Mantén pulsado Freno. Si te atascas,\ntoca Pausa y después Recolocar.",yellow)
footer("Para correr, entra en Pausa → Circuito.\nMantén Gas y el coche te ayuda a girar.",yellow)

header(2,"Aventura a pie",sky)
shot("laser",113)
step(357,1,"Baja del coche","Al empezar, toca Bajar. Empuja el círculo\nazul hacia arriba durante un segundo.",yellow)
step(459,2,"Recoge la pistola láser","Pasa por encima del arma. Mantén\npulsado Láser y el piloto apunta solo.",sky)
step(561,3,"Busca la espada láser","Sigue el símbolo rosa hasta el cruce.\nUsa Cambiar para elegir tu arma.", "ff99d5")
footer("Pulsa Subir junto al coche. Si está lejos,\ntoca Volver y regresarás al instante.",sky)

header(3,"Misiones y premios",mint)
shot("misiones",113)
label(23,351,"Toca la barra de arriba y elige un color.\nDerrota a los monstruos a pie.",18,600,ink,388)

def mission(y,num,what,reward,tint):
    rect(18,y,396,69,14,white)
    rect(30,y+11,47,47,23.5,tint)
    label(46 if num!=10 else 40,y+20,str(num),23,900)
    label(92,y+9,what,19,850,ink,310)
    label(92,y+35,reward,17,550,sub,310)

mission(416,5,"Verdes","Láser doble y traje de Dragón","9bf35a")
mission(498,10,"Morados","Espada gigante y Maga lunar",violet)
mission(580,7,"Naranjas","Botas turbo y traje de Robot","ffab50")
footer("Los monstruos vuelven a aparecer. Para\npasear sin ellos, desactiva Monstruos.",mint)

header(4,"Los clásicos",violet,323)
shot("personajes",112,(31,82,849,452))
shot("personajes",337,(880,82,849,452))
label(22,562,"Empiezas con Piloto",21,850,ink,390)
label(22,594,"Reúne 3 estrellas para Panda y 12 para Tiburón.\nCompleta una vuelta para conseguir a Astro\ny las tres misiones para ser Piloto de oro.",17,550,sub,392)
footer("Hay ocho clásicos y seis héroes. El juego\nguarda los trajes ganados en el móvil.",violet)

header(5,"Los seis héroes",yellow,157)
group=cairo.ImageSurface.create_from_png(str(base / "juego/guia/heroes.png"))
def hero(i,name,goal,tint):
    y = 114+i*92
    rect(17,y,398,82,20,white)
    rect(23,y+5,72,72,18,tint)
    c.save()
    rect(26,y+8,66,66,15,None)
    c.clip()
    c.translate(26,y+8)
    c.scale(66/224,66/224)
    c.set_source_surface(group,112-(206+i*235),-113)
    c.get_source().set_filter(cairo.FILTER_BEST)
    c.paint()
    c.restore()
    label(109,y+12,name,22,850,ink,292)
    label(109,y+44,goal,17,550,sub,292)

hero(0,"Pipo","Recoge tu primera estrella.","b4e846")
hero(1,"Vera Prisma","Encuentra la pistola y la espada.",sky)
hero(2,"Ónix","Derrota a 3 naranjas.","ff995a")
hero(3,"Luma","Recoge 6 estrellas.","ffaad4")
hero(4,"DJ Pico","Derrota a 3 morados.",violet)
hero(5,"Rai","Derrota a 15 de cualquier color.",yellow)
footer("Las estrellas se pueden recoger en coche\no a pie. Usa las armas solo a pie.",yellow)

header(6,"Elige tu traje",mint)
shot("pipo",113)
step(357,1,"Abre el vestuario","Toca Trajes en el inicio o entra en\nPausa y pulsa Trajes durante el paseo.",mint)
step(459,2,"Toca un retrato","Arrastra el personaje para darle la\nvuelta. Un candado indica qué te falta.",sky)
step(561,3,"Pulsa Elegir","Vuelve al juego y baja del coche para\nestrenar tu nuevo traje.",yellow)
footer("La marca verde indica qué traje llevas.\nEl borde amarillo señala el que miras.",mint)
doc.finish()
output.replace(base / output.name)
