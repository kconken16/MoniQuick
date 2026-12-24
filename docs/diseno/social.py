"""Imagen para la vista previa del enlace (Settings > Social preview, 1280x640). Lo importante cabe en el cuadrado central."""
import os, subprocess
from generar import CSS, PATA, mascota
D = os.path.dirname(os.path.abspath(__file__)); DOC = os.path.dirname(D)
html = f'''<!doctype html><meta charset="utf-8"><title>Moni Quick</title><style>{CSS}svg{{display:block;width:100%}}body{{width:1280px;height:640px;background:#ffcabf;color:#1d0f12}}
body:before{{content:"";position:absolute;inset:0;background:radial-gradient(circle,#f0705f 2.500px,transparent 3px) 0 0/28px 28px;opacity:.4;-webkit-mask:radial-gradient(circle at 50% 45%,transparent 22%,#000 75%)}}
.w{{position:absolute;top:120px;width:330px;border-radius:22px;overflow:hidden;background:#000;box-shadow:0 0 0 6px #17181c,0 20px 50px #7a1a2055}}.w img{{display:block;width:100%}}
.m{{position:absolute;left:478px;top:34px;width:324px}}h1{{position:absolute;left:320px;width:640px;top:374px;text-align:center;font:800 118px/.95 F;letter-spacing:-.06em;white-space:nowrap}}h1 i{{font-style:normal;color:#dc232c}}p{{position:absolute;left:320px;width:640px;top:512px;text-align:center;font:600 34px/1.2 F}}</style>
<div class="w" style="left:-60px"><img src="movil-monitores.png"></div><div class="w" style="right:-60px"><img src="movil-crosshair.png"></div>
<div class="m">{mascota("feliz")}</div><h1>Moni <i>Quick</i></h1><p>All your monitors, in a single app.</p>'''
open(f"{D}/social.html", "w").write(html)
subprocess.run(["google-chrome", "--headless=new", "--no-sandbox", "--disable-gpu", "--hide-scrollbars", "--allow-file-access-from-files", "--virtual-time-budget=3000", "--window-size=1280,740", "--screenshot=/tmp/social.png", f"file://{D}/social.html"], check=True, stderr=subprocess.DEVNULL)
subprocess.run(["convert", "/tmp/social.png", "-strip", "-crop", "1280x640+0+0", "+repage", f"{DOC}/social.png"], check=True)
