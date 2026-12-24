"""Historias verticales (1080x1920) para WhatsApp e Instagram. Usa las capturas movil-*.png."""
import os, subprocess
from generar import CSS, PATA, mascota
D = os.path.dirname(os.path.abspath(__file__)); DOC = os.path.dirname(D)
T = {"": ("Got one<br>monitor?<br><i>Or three?</i>", "I made Moni Quick: brightness, color and crosshair in one free Windows app. Get it on my GitHub:"),
     "-es": ("¿Tienes un<br>monitor?<br><i>¿O varios?</i>", "Hice Moni Quick: brillo, color y crosshair, gratis para Windows. Pásate por mi GitHub:")}
for S, (h, p) in T.items():
    html = f"""<!doctype html><meta charset="utf-8"><title>Moni Quick</title><style>{CSS}
body{{width:1080px;height:1920px;background:#ffcabf;color:#1d0f12}}body:before{{content:"";position:absolute;inset:0;background:radial-gradient(circle,#f0705f 3px,transparent 3.6px) 0 0/34px 34px;opacity:.45;-webkit-mask:linear-gradient(215deg,#000,transparent 46%)}}
.t{{position:absolute;left:72px;top:176px;width:936px}}h2{{font:800 142px/.93 F;letter-spacing:-.055em}}h2 i{{font-style:normal;color:#dc232c}}p{{font:600 38px/1.32 F;margin-top:34px;width:900px}}
.u{{display:inline-block;margin-top:32px;background:#1d0f12;color:#fff;font:800 42px/1 F;letter-spacing:-.02em;padding:25px 34px 27px;border-radius:22px}}
.w{{position:absolute;border-radius:26px;overflow:hidden;background:#000;box-shadow:0 0 0 7px #17181c,0 24px 60px #7a1a2059}}.w img{{display:block;width:100%}}
.a{{left:22px;top:1208px;width:316px}}.c{{right:22px;top:1208px;width:316px}}.b{{left:326px;top:1088px;width:428px}}
.m{{position:absolute;left:480px;top:893px;width:220px}}.m svg,.q svg{{display:block;width:100%}}.q{{position:absolute;top:1062px;width:50px}}
</style><div class="t"><h2>{h}</h2><p>{p}</p><div class="u">github.com/kconken16/MoniQuick</div></div>
<div class="w a"><img src="movil-crosshair{S}.png"></div><div class="w c"><img src="movil-ajustes{S}.png"></div><div class="m">{mascota("feliz", True)}</div><div class="w b"><img src="movil-monitores{S}.png"></div>
<div class="q" style="left:484px">{PATA}</div><div class="q" style="left:646px">{PATA}</div>"""
    n = f"historia{S}"; open(f"{D}/{n}.html", "w").write(html)
    subprocess.run(["google-chrome", "--headless=new", "--no-sandbox", "--disable-gpu", "--hide-scrollbars", "--allow-file-access-from-files", "--virtual-time-budget=3000", "--window-size=1080,2020", f"--screenshot=/tmp/{n}.png", f"file://{D}/{n}.html"], check=True, stderr=subprocess.DEVNULL)
    subprocess.run(["convert", f"/tmp/{n}.png", "-strip", "-crop", "1080x1920+0+0", "+repage", f"{DOC}/{n}.png"], check=True)
