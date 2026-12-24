"""Genera los banners, las insignias y el logo en ingles (nombre normal) y en espanol (-es). Despues los fotografia con Chrome.
Uso: python3 docs/diseno/generar.py   (necesita google-chrome)"""
import os, subprocess
D = os.path.dirname(os.path.abspath(__file__)); DOC = os.path.dirname(D); n = 0

def mascota(animo="feliz", cuerpo=False):
    """Moni: un monitor con orejas de gato. animo: feliz, foco, sueno"""
    global n; n += 1; i, h, s = f"i{n}", f"h{n}", f"s{n}"
    if animo == "sueno":
        ojo = lambda x, m: f'<g transform="translate({x},288) scale({m},1)" fill="none" stroke="#1a0d14" stroke-width="13" stroke-linecap="round"><path d="M-46 -4 Q0 34 46 -6"/><path d="M46 -6 L60 -14 M30 8 L42 18"/></g>'
        boca = '<ellipse cx="256" cy="346" rx="10" ry="12" fill="#7a1a24"/>'
    else:
        ojo = lambda x, m: f'''<g transform="translate({x},276) scale({m},1)"><ellipse rx="40" ry="54" fill="#1a0d14"/><ellipse cy="10" rx="31" ry="42" fill="url(#{i})"/><ellipse cy="8" rx="13" ry="20" fill="#2a0710"/>
<circle cx="{-13 * m}" cy="-20" r="15" fill="#fff"/><circle cx="{14 * m}" cy="26" r="8" fill="#fff" opacity=".9"/><path d="M-50 -30 Q-10 -74 52 -44 L62 -56" fill="none" stroke="#1a0d14" stroke-width="13" stroke-linecap="round" stroke-linejoin="round"/></g>'''
        boca = '<path d="M228 330 Q256 344 284 330 Q282 374 256 374 Q230 374 228 330z" fill="#8f1b28" stroke="#7a1a24" stroke-width="6" stroke-linejoin="round"/><path d="M240 362 Q256 350 272 362 Q264 372 256 372 Q248 372 240 362z" fill="#ff8f86"/><path d="M233 333 L243 346 L250 337z" fill="#fff"/>' if animo == "feliz" else '<path d="M240 346 Q256 352 272 344" fill="none" stroke="#7a1a24" stroke-width="9" stroke-linecap="round"/>'
    gafas = '<g fill="none" stroke="#22252c" stroke-width="10"><rect x="100" y="222" width="126" height="112" rx="40" fill="#fff" fill-opacity=".16"/><rect x="286" y="222" width="126" height="112" rx="40" fill="#fff" fill-opacity=".16"/><path d="M226 268 Q256 252 286 268"/></g>' if animo == "foco" else ""
    base = "" if cuerpo else '<path d="M206 400 h100 l14 56 h-128z" fill="#2b2e35"/><rect x="146" y="450" width="220" height="30" rx="15" fill="#3b3f48"/>'
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="24 0 464 {420 if cuerpo else 490}"><defs>
<linearGradient id="{i}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#8f1220"/><stop offset=".55" stop-color="#ff3b2f"/><stop offset="1" stop-color="#ffb27a"/></linearGradient>
<linearGradient id="{h}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff5a4a"/><stop offset="1" stop-color="#c81e2e"/></linearGradient><clipPath id="{s}"><rect x="66" y="116" width="380" height="270" rx="40"/></clipPath></defs>
{base}<path d="M70 150 L84 26 Q88 12 101 20 L206 104z" fill="url(#{h})"/><path d="M442 150 L428 26 Q424 12 411 20 L306 104z" fill="url(#{h})"/><path d="M98 112 L104 62 L150 100z M414 112 L408 62 L362 100z" fill="#ffd3c9"/>
<rect x="40" y="90" width="432" height="322" rx="62" fill="#1b1d22"/><rect x="43" y="93" width="426" height="316" rx="59" fill="none" stroke="#4a4f5a" stroke-width="6"/><rect x="66" y="116" width="380" height="270" rx="40" fill="#ffe9e0"/>
<g clip-path="url(#{s})"><ellipse cx="112" cy="338" rx="30" ry="15" fill="#ff8f86" opacity=".75"/><ellipse cx="400" cy="338" rx="30" ry="15" fill="#ff8f86" opacity=".75"/>{ojo(164, -1)}{ojo(348, 1)}{boca}{gafas}
<path d="M56 100 H456 V270 Q436 236 428 176 Q408 222 372 212 Q352 204 346 170 Q320 226 280 216 Q258 206 254 168 Q226 224 182 214 Q160 206 158 174 Q136 222 96 206 Q88 240 56 276z" fill="url(#{h})"/><path d="M120 142 Q250 116 392 146" fill="none" stroke="#ffb3a6" stroke-width="12" stroke-linecap="round" opacity=".75"/></g></svg>'''
PATA = '<svg viewBox="0 0 120 100"><path d="M10 100 V52 Q10 6 60 6 Q110 6 110 52 V70 Q110 96 84 96 H36 Q10 96 10 70z" fill="#d92b33"/><path d="M42 66 V92 M78 66 V92" stroke="#9c1622" stroke-width="7" stroke-linecap="round"/><path d="M28 34 Q40 18 62 18" fill="none" stroke="#ff9f92" stroke-width="8" stroke-linecap="round"/></svg>'
CSS = "".join(f"@font-face{{font-family:F;font-weight:{w};src:url(figtree-latin-{w}-normal.woff2)}}" for w in (400, 600, 800)) + "*{box-sizing:border-box;margin:0}body{font-family:F;overflow:hidden;position:relative}"

def paginas(X, S):
    banner = f'''<!doctype html><meta charset="utf-8"><title>Moni Quick</title><style>{CSS}
body{{width:1600px;height:820px;background:#ffc9bb;color:#1f0d10}}
.p{{position:absolute;inset:0;background:radial-gradient(#ff8f7d 3.2px,transparent 3.6px) 0 0/26px 26px;-webkit-mask:linear-gradient(200deg,#000,transparent 52%)}}
.v{{position:absolute;left:70px;top:372px;width:850px;transform:rotate(-3deg);border-radius:22px;box-shadow:0 0 0 10px #17181c,0 40px 70px -18px #7a1a24b0;height:640px;overflow:hidden;background:#000}}.v img{{width:100%;display:block}}
.m{{position:absolute;left:282px;top:12px;width:420px;transform:rotate(-3deg)}}.m svg,.q svg{{display:block;width:100%}}
.q{{position:absolute;width:84px;transform:rotate(-3deg)}}
.t{{position:absolute;left:986px;top:196px}}h1{{font:800 172px/.86 F;letter-spacing:-.05em}}h1 i{{font-style:normal;color:#e0262f}}
.s{{margin-top:34px;font:600 35px/1.25 F;letter-spacing:-.01em;color:#4a1c21}}
.b{{display:inline-block;margin-top:34px;background:#1f0d10;color:#ffc9bb;font:800 34px/1 F;padding:15px 24px 17px;border-radius:18px}}
</style><div class="p"></div><div class="m">{mascota("feliz", True)}</div><div class="v"><img src="../monitores{S}.png"></div><div class="q" style="left:296px;top:326px">{PATA}</div><div class="q" style="left:596px;top:310px">{PATA}</div>
<div class="t"><h1>Moni<br><i>Quick</i></h1><p class="s">{X["lema"]}</p><span class="b">2.3 beta</span></div>'''

    def modo(cls, animo, nombre, nits, txt): return f'<section class="{cls}"><div class="m">{mascota(animo)}</div><h2>{nombre}</h2><b>{nits} nits</b><p>{txt}</p></section>'
    modos = f'''<!doctype html><meta charset="utf-8"><title>{X["modos"]}</title><style>{CSS}
body{{width:1600px;height:630px;display:flex}}section{{flex:1;padding:44px 48px;position:relative}}.m{{width:330px;margin:0 auto 26px}}.m svg{{display:block;width:100%}}
h2{{font:800 68px/1 F;letter-spacing:-.04em}}b{{font:800 30px/1 F;display:block;margin:12px 0 14px}}p{{font:400 28px/1.35 F}}
.d{{background:#ffe08a;color:#3a2500}}.d b{{color:#a34b00}}.t{{background:#ffc9bb;color:#2b0f13}}.t b{{color:#c21f29}}.n{{background:#2a1230;color:#ffe9e0}}.n b{{color:#ffab6b}}
</style>{modo("d", "feliz", *X["dia"])}{modo("t", "foco", *X["trabajo"])}{modo("n", "sueno", *X["noche"])}'''

    TEMA = CSS + """body{width:1600px;height:800px}.w{position:absolute;width:1010px;height:753px;border-radius:20px;overflow:hidden}.w img{width:100%;display:block}
.m{position:absolute}.m svg,.q svg{display:block;width:100%}.q{position:absolute;width:84px}.t{position:absolute;width:420px}h2{font:800 104px/.9 F;letter-spacing:-.05em}p{font:400 31px/1.35 F;margin-top:26px}"""
    oled = f"""<!doctype html><meta charset="utf-8"><title>OLED</title><style>{TEMA}
body{{background:#000;color:#fff}}.w{{left:76px;top:290px;border:1.5px solid #33363e}}.m{{left:640px;top:14px;width:330px}}.t{{left:1146px;top:290px}}h2 i{{font-style:normal;color:#ff3b2f}}p{{color:#c3c7cf}}
</style><div class="m">{mascota("feliz", True)}</div><div class="w"><img src="ventana-oled{S}.png"></div><div class="q" style="left:652px;top:258px;width:72px">{PATA}</div><div class="q" style="left:884px;top:258px;width:72px">{PATA}</div><div class="t"><h2>{X["oled"]}</h2><p>{X["oled_t"]}</p></div>"""
    cristal = f"""<!doctype html><meta charset="utf-8"><title>{X["cristal"]}</title><style>{TEMA}
body{{background:linear-gradient(115deg,#ff7a45 0%,#ff4f6d 34%,#a03bd6 68%,#3157e8 100%);color:#fff}}
.o{{position:absolute;border-radius:50%}}.w{{left:514px;top:70px;border:1.5px solid #ffffff4d;-webkit-backdrop-filter:blur(26px);backdrop-filter:blur(26px);box-shadow:0 34px 80px -20px #1a0730b0}}.m{{left:300px;top:292px;width:520px;transform:rotate(-6deg)}}.t{{left:70px;top:84px;width:400px}}p{{font-weight:600}}
</style><div class="o" style="left:1080px;top:-120px;width:420px;height:420px;background:#ffd15c"></div><div class="o" style="left:1220px;top:430px;width:560px;height:560px;background:#24c8e8"></div><div class="o" style="left:760px;top:-160px;width:300px;height:300px;background:#ff2f6e"></div>
<div class="m">{mascota("feliz")}</div><div class="w"><img src="ventana-cristal{S}.png"></div><div class="t"><h2>{X["cristal"]}</h2><p>{X["cristal_t"]}</p></div>"""
    nativo = f"""<!doctype html><meta charset="utf-8"><title>Crosshair</title><style>{CSS}
body{{width:1600px;height:800px;background:#c91f2b;color:#ffe9e0}}h2{{font:800 100px/.92 F;letter-spacing:-.05em;color:#fff}}.t{{position:absolute;left:74px;top:70px;width:760px}}.t p{{font:600 32px/1.32 F;margin-top:26px;width:640px}}
.w{{position:absolute;left:74px;top:520px;width:800px;height:420px;border-radius:20px;overflow:hidden;background:#000;box-shadow:0 0 0 8px #17181c}}.w img{{position:absolute;left:-6px;top:-58px;width:1260px}}
.s{{position:absolute;left:918px;top:150px;width:612px;height:404px;border-radius:26px;background:#17181c;padding:18px}}.s div{{height:100%;border-radius:12px;overflow:hidden}}.s svg{{display:block;width:100%;height:100%}}
.c{{position:absolute;left:1174px;top:554px;width:100px;height:84px;background:#101114}}.f{{position:absolute;left:1064px;top:634px;width:320px;height:26px;border-radius:13px;background:#17181c}}
.m{{position:absolute;left:1312px;top:424px;width:250px}}.m svg{{display:block;width:100%}}.n{{position:absolute;left:918px;top:712px;width:612px;text-align:center;font:600 25px/1.3 F}}
</style><div class="t"><h2>{X["nat"]}</h2><p>{X["nat_t"]}</p></div><div class="w"><img src="ventana-nativo{S}.png"></div>
<div class="c"></div><div class="f"></div><div class="s"><div><svg viewBox="0 0 576 368" preserveAspectRatio="xMidYMid slice"><path d="M0 0h576v368H0z" fill="#ffb27a"/><circle cx="430" cy="96" r="44" fill="#ffe9e0"/><path d="M0 220 L96 128 L170 196 L268 96 L392 214 L470 150 L576 232 V368 H0z" fill="#8a2742"/><path d="M0 262 Q150 214 300 260 T576 256 V368 H0z" fill="#3a1230"/>
<g stroke="#0b0b0d" stroke-width="13" stroke-linecap="square"><path d="M288 144 v18 M288 206 v18 M248 184 h18 M310 184 h18"/></g><g stroke="#2bff88" stroke-width="6" stroke-linecap="square"><path d="M288 144 v18 M288 206 v18 M248 184 h18 M310 184 h18"/></g></svg></div></div>
<div class="m">{mascota("feliz")}</div><p class="n">{X["nat_n"]}</p>"""

    return (("banner", banner, 1600, 820), ("modos", modos, 1600, 630), ("tema-oled", oled, 1600, 800), ("tema-cristal", cristal, 1600, 800), ("crosshair-nativo", nativo, 1600, 800))

TEXTOS = {
    "": dict(lema="All your monitors,<br>in a single app.", modos="Modes", dia=("Day", 200, "Bright, with neutral color."), trabajo=("Work", 120, "Easy on the eyes for hours of reading."), noche=("Night", 50, "Dim and warm, with less blue light."),
        oled="OLED<br><i>Black</i>", oled_t="A pure black background for OLED screens and dark rooms.", cristal="Glass", cristal_t="See-through, with your wallpaper blurred behind it. You choose how much shows.",
        nat="The crosshair lives in your monitor.", nat_t="Pick its style and position from your PC. Close Moni Quick and it stays there.", nat_n="For ASUS ROG monitors with a built-in crosshair",
        ins=(("b-version", "tag", "version", "2.3.0 beta", "#c21f29"), ("b-windows", "win", "Windows", "10 and 11"), ("b-peso", "peso", "one .exe", "0.8 MB"), ("b-codigo", "cod", "C++", "17"), ("b-red", "red", "internet", "not used")), kofi="Buy me a coffee", kofi_a="Buy me a coffee on Ko-fi"),
    "-es": dict(lema="Todos tus monitores,<br>desde un solo programa.", modos="Modos", dia=("Día", 200, "Brillante y con el color neutro."), trabajo=("Trabajo", 120, "Cómodo para pasar horas leyendo."), noche=("Noche", 50, "Tenue y cálido, menos luz azul."),
        oled="Negro<br><i>OLED</i>", oled_t="Fondo negro puro, para pantallas OLED y cuartos oscuros.", cristal="Cristal", cristal_t="Transparente, con tu fondo desenfocado detrás. Tú eliges cuánto se ve.",
        nat="El crosshair vive<br>en tu propio<br>monitor.", nat_t="Elige su estilo y su posición desde la PC. Cierras Moni Quick y sigue ahí.", nat_n="Para monitores ASUS ROG con crosshair integrado",
        ins=(("b-version", "tag", "versión", "2.3.0 beta", "#c21f29"), ("b-windows", "win", "Windows", "10 y 11"), ("b-peso", "peso", "un .exe", "0.8 MB"), ("b-codigo", "cod", "C++", "17"), ("b-red", "red", "internet", "no usa")), kofi="Invítame un café", kofi_a="Invítame un café en Ko-fi")}

ICO = {"win": '<path d="M9 9h5v5H9zM15 9h5v5h-5zM9 15h5v5H9zM15 15h5v5h-5z" fill="#fff"/>', "tag": '<path d="M9 9h6l6 6-6 6-6-6z" fill="none" stroke="#fff" stroke-width="1.7" stroke-linejoin="round"/><circle cx="12" cy="12" r="1.2" fill="#fff"/>',
       "peso": '<path d="M14.500 8v9m-4-3.500 4 4 4-4M9 21h11" fill="none" stroke="#fff" stroke-width="1.800" stroke-linecap="round" stroke-linejoin="round"/>', "cod": '<path d="M12 10l-4 4.500 4 4.500M17 10l4 4.500-4 4.500" fill="none" stroke="#fff" stroke-width="1.800" stroke-linecap="round" stroke-linejoin="round"/>',
       "red": '<path d="M9 15a5.500 5.500 0 0 1 11 0M11.500 18a3 3 0 0 1 6 0M8 9l13 12" fill="none" stroke="#fff" stroke-width="1.700" stroke-linecap="round"/>'}
def insignia(f, ic, a, b, col="#3a2328"):
    wa, wb = 30 + round(sum({"W":13,"w":10,"C":10,"+":9,"i":4,"l":4,"t":5.500,".":4,"r":5.500," ":4}.get(c, 8) for c in a)) + 11, round(len(b) * 7.4) + 22; F = 'font-family="Segoe UI,Helvetica,Arial,sans-serif" font-size="13" font-weight="600" fill="#fff"'
    open(f"{DOC}/{f}.svg", "w").write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{wa + wb}" height="30" role="img" aria-label="{a}: {b}"><clipPath id="c"><rect width="{wa + wb}" height="30" rx="8"/></clipPath><g clip-path="url(#c)"><path d="M0 0h{wa}v30H0z" fill="#1f1417"/><path d="M{wa} 0h{wb}v30h-{wb}z" fill="{col}"/></g>{ICO[ic]}<text x="30" y="19.500" {F}>{a}</text><text x="{wa + wb / 2}" y="19.500" text-anchor="middle" {F}>{b}</text></svg>')

if __name__ == "__main__":
    open(f"{DOC}/logo.svg", "w").write(mascota("feliz"))
    for S, X in TEXTOS.items():
        for a in X["ins"]: insignia(a[0] + S, *a[1:])
        open(f"{DOC}/kofi{S}.svg", "w").write(f'<svg xmlns="http://www.w3.org/2000/svg" width="236" height="48" role="img" aria-label="{X["kofi_a"]}"><rect width="236" height="48" rx="14" fill="#e0262f"/><g transform="translate(18 12)"><path d="M1 4h19v11a6 6 0 0 1-6 6H7a6 6 0 0 1-6-6z" fill="#fff"/><path d="M20 7h2.500a4 4 0 0 1 0 8H20" fill="none" stroke="#fff" stroke-width="2.600"/><path d="M10.500 17l-4.200-4.200a2.500 2.500 0 0 1 4.200-2.600 2.500 2.500 0 0 1 4.200 2.600z" fill="#e0262f"/></g><text x="56" y="30" font-family="Segoe UI,Helvetica,Arial,sans-serif" font-size="17" font-weight="700" fill="#fff">{X["kofi"]}</text></svg>')
        for nom, html, w, h in paginas(X, S):
            nom += S
            open(f"{D}/{nom}.html", "w").write(html)
            subprocess.run(["google-chrome", "--headless=new", "--no-sandbox", "--disable-gpu", "--hide-scrollbars", "--allow-file-access-from-files", "--virtual-time-budget=3000", f"--window-size={w},{h + 150}", f"--screenshot=/tmp/{nom}.png", f"file://{D}/{nom}.html"], capture_output=True, check=True)
            subprocess.run(["convert", f"/tmp/{nom}.png", "-strip", "-crop", f"{w}x{h}+0+0", "+repage", f"{DOC}/{nom}.png"], check=True)
