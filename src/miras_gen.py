"""Genera miras.h, la galeria de Moni Quick. Todas las miras son propias. Cada una: categoria, nombre en español, nombre en ingles y codigo."""
DW = 33
def dib(txt, color, extra=""):
    """Dibujo en texto -> capa w. # es un pixel; se centra en la cuadricula"""
    f = [l for l in txt.strip("\n").split("\n")]; w = max(map(len, f)); ox = DW // 2 - w // 2; oy = DW // 2 - len(f) // 2
    b = [[0] * DW for _ in range(DW)]
    for y, l in enumerate(f):
        for x, c in enumerate(l):
            if c == "#": b[y + oy][x + ox] = 1
    b = sum(b, []); h = "".join("0123456789ABCDEF"[sum(8 >> j for j in range(4) if i + j < len(b) and b[i + j])] for i in range(0, len(b), 4)).rstrip("0")
    z = ""; i = 0
    while i < len(h):
        j = i
        while j < len(h) and h[j] == "0": j += 1
        if j - i > 3: z += f"Z{j-i}."; i = j
        else: z += h[i]; i += 1
    return f"w:c{color}{extra},w{z}"
G = [
 # P precision
 ("P","Clásica","Classic","c:"), ("P","Aguja","Needle","c:l5,t1,g3,cFF2D2D"), ("P","Compacta","Compact","c:l3,g2,c00FFFF"), ("P","Brasa","Ember","c:l4,g0,cFF3B2F"),
 ("P","Menta","Mint","c:l6,g3,b0,c7CFFC4"), ("P","Nieve","Snow","c:l5,g2,cFFFFFF"), ("P","Centinela","Sentry","c:l6,g4,cFFE14D|d:cFFE14D,z2"), ("P","Faro","Beacon","c:l5,g5,cFFFFFF|d:cFF2D2D"),
 ("P","Balcón","Balcony","c:l6,g3,s14,c00FFFF"), ("P","Trípode","Tripod","c:l7,t2,g3,s14,cFF9F1A|d:z2,cFFFFFF"), ("P","Larga","Longline","c:l18,t1,g5,cFFFFFF"), ("P","Doble paso","Two step","c:l4,g3,cFF3DF2|c:l3,g12,cFFFFFF,p55"),
 ("P","Horizonte","Horizon","c:l12,t2,g5,v4,c00FF66"), ("P","Fantasma","Ghost","c:l6,g3,b0,cFFFFFF,p45"), ("P","Bloque","Block","c:l4,t4,g3,cFFFF00"), ("P","Equis","Ex","c:l7,g3,r45,cFF2D2D"),
 # S escopeta
 ("S","Cuatro arcos","Four arcs","k:z13,a4,h36,cFF2D2D|d:z2,c00FF66"), ("S","Marco","Frame","r:z13,l6,c00FFFF|d:z2,cFFFFFF"), ("S","Campana","Bell","k:z16,t2,a3,h44,r30,cFFE14D|d:z2,cFFE14D"), ("S","Diana","Bullseye","k:z18,t1,cFFFFFF,p60|k:z9,cFF2D2D|d:z2,cFFFFFF"),
 ("S","Paréntesis","Parens","k:z13,a2,h95,r90,cFF9F1A|d:cFF9F1A"), ("S","Puertas","Gates","c:l3,v9,t3,g10,s10,c00FF66|d:z2,cFFFFFF"), ("S","Radar","Radar","k:z15,a4,h20,cB38CFF|c:l4,t2,g13,cFFFFFF"),
 # D punto
 ("D","Punto","Dot","d:z4,f1"), ("D","Pixel","Pixel","d:z2,cFFFFFF"), ("D","Láser","Laser","d:z4,f1,cFF2D2D"), ("D","Cian","Cyan","d:z4,c00FFFF"), ("D","Rombo","Diamond","d:z8,f2,cFFE14D"), ("D","Ojo","Eye","d:z3,cFF2D2D|k:z6,t1,cFFFFFF"),
 # O circulo
 ("O","Aro","Ring","k:z9,c00FF66"), ("O","Aro y punto","Ring and dot","k:z11,cFFFFFF|d:cFF2D2D"), ("O","Órbita","Orbit","k:z9,t1,cFFFFFF|k:z14,t2,a3,h70,c00FFFF|d:z2,c00FFFF"), ("O","Segmentos","Segments","k:z12,t3,a8,h16,cFF9F1A"), ("O","Ancla","Anchor","k:z8,c00FFFF|c:l6,g8,c00FFFF"), ("O","Luna","Moon","k:z10,t3,a1,cB9CBFF|d:z3,f1,cFFE9A8"),
]
gato = """
##.......##
###.....###
###########
#.........#
#.##...##.#
#.........#
#....#....#
#...#.#...#
.#########.
"""
corazon = """
.##...##.
####.####
#########
#########
.#######.
..#####..
...###...
....#....
"""
hueco = """
.##...##.
#..#.#..#
#...#...#
#.......#
.#.....#.
..#...#..
...#.#...
....#....
"""
huella = """
...##.##...
...##.##...
##.......##
##..###..##
...#####...
..#######..
..#######..
...##.##...
"""
estrella = """
.....#.....
.....#.....
....###....
###########
.#########.
..#######..
..#######..
.####.####.
.##.....##.
"""
cara = """
..#####..
.#.....#.
#.#...#.#
#.......#
#.#...#.#
#..###..#
.#.....#.
..#####..
"""
corona = """
#....#....#
##..###..##
###########
###########
.#########.
...........
.#########.
"""
rayo = """
....###
...###.
..###..
.#####.
...###.
..###..
.###...
.##....
.#.....
"""
flor = """
...###...
...###...
.##...##.
###...###
###...###
.##...##.
...###...
...###...
"""
G += [("F","Gata","Cat",dib(gato,"FF9F1A")), ("F","Corazón","Heart",dib(corazon,"FF2D6B")), ("F","Corazón hueco","Open heart",dib(hueco,"FF7DB0")), ("F","Huella","Paw",dib(huella,"FFFFFF")), ("F","Estrella","Star",dib(estrella,"FFE14D")),
 ("F","Carita","Smiley",dib(cara,"FFFF00")), ("F","Corona","Crown",dib(corona,"FFC83D")), ("F","Rayo","Bolt",dib(rayo,"6EE7FF")), ("F","Flor","Flower",dib(flor,"FF8AD8")+"|d:z3,cFFE14D"), ("F","Reloj","Clockwork","k:z12,t1,cFFFFFF|c:l3,t1,g8,cFFFFFF|c:l3,t1,g8,r45,cFFFFFF,p55|d:z2,cFF2D2D")]
with open("miras.h", "w", encoding="utf-8") as f:
    f.write("// Hecho por miras_gen.py\n#pragma once\nstruct Preset { wchar_t cat; const wchar_t *es, *en, *code; };\nstatic const Preset GALLERY[] = {\n")
    for c, a, b, k in G: f.write(f'    {{L\'{c}\', L"{a}", L"{b}", L"MQ1|{k}"}},\n')
    f.write("};\n")
print(len(G))
