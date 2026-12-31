"""GIF y MP4 horizontales de como reportar un monitor. Las tarjetas reporte-*.png son capturas del programa."""
import os, subprocess, sys
from playwright.sync_api import sync_playwright
from generar import CSS, escena as cerros
from consola import peek
D = os.path.dirname(os.path.abspath(__file__)); DOC = os.path.dirname(D); FPS, DUR = 25, 11.6
T = {"": dict(h="Monitor not responding?", s=["Click <b>Retry</b>", "Click <b>Report monitor</b>", "Sign in to GitHub and send it"], f="Also in the <b>···</b> menu of any monitor", dt="Report a problem", d="Send me your monitor's details so I can look into it and add it to Moni Quick.", q="Open GitHub?", y="Yes", n="No", w="What's wrong? Brand, model and what fails:", b="ASUS ROG Strix XG249CM. It doesn't respond.", ok="Sent. Thank you!"),
     "-es": dict(h="¿Tu monitor no responde?", s=["Pulsa <b>Reintentar</b>", "Pulsa <b>Reportar monitor</b>", "Inicia sesión en GitHub y envíalo"], f="También en el menú <b>···</b> de cada monitor", dt="Reportar un problema", d="Envíame los datos de tu monitor para revisarlo y agregarlo a Moni Quick.", q="¿Abrir GitHub?", y="Sí", n="No", w="¿Qué pasa? Marca, modelo y qué falla:", b="ASUS ROG Strix XG249CM. No responde.", ok="Enviado. ¡Gracias!")}
def pagina(S, X):
    m, q = peek(765, 5, 160); st = "".join(f'<li id="s{i}"><i><u>{i+1}</u><svg viewBox="0 0 24 24"><path d="M5 12.500l5 5 9-10" fill="none" stroke="#fff" stroke-width="3.500" stroke-linecap="round" stroke-linejoin="round"/></svg></i><span>{s}</span></li>' for i, s in enumerate(X["s"]))
    return f'''<!doctype html><meta charset="utf-8"><style>{CSS}svg{{display:block;width:100%}}.esc{{position:absolute;inset:0;width:100%;height:100%}}body{{width:1600px;height:800px;background:#06090b;color:#fff1dc}}h2{{position:absolute;left:74px;top:70px;width:520px;font:800 86px/.93 F;letter-spacing:-.055em}}
ul{{position:absolute;left:74px;top:366px;list-style:none;padding:0;width:510px}}li{{display:flex;align-items:center;gap:20px;font:400 31px/1.2 F;height:88px;opacity:.5}}li b,.f b{{font-weight:800}}li i{{flex:none;width:56px;height:56px;border-radius:50%;background:#ff3b2f;color:#fff;font:800 28px/56px F;text-align:center;position:relative}}li u{{text-decoration:none}}li svg{{position:absolute;left:12px;top:12px;width:32px;display:none}}li.a{{opacity:1}}li.a i{{background:#e0262f}}li.d{{opacity:1}}li.d i{{background:#1f8a4c}}li.d u{{display:none}}li.d svg{{display:block}}.f{{position:absolute;left:74px;top:662px;width:510px;font:600 25px/1.3 F}}
.k{{position:absolute;left:618px;top:128px;width:546px;height:640px;border-radius:24px;overflow:hidden;background:#000;box-shadow:0 0 0 1px #ffffff2e}}.k img{{position:absolute;left:12px;top:0}}
#dl{{position:absolute;left:760px;top:330px;width:470px;border-radius:12px;background:#fff;color:#17181c;box-shadow:0 18px 50px #0007;font:400 22px/1.35 F;overflow:hidden}}#dl p{{padding:0 26px}}#dl .t{{font:600 19px/1 F;padding:18px 26px}}#dl .b{{background:#f0f1f4;padding:16px 26px;display:flex;gap:12px;justify-content:flex-end;margin-top:22px}}#dl .b span{{width:112px;text-align:center;border-radius:7px;font:600 19px/42px F;background:#fff;box-shadow:inset 0 0 0 1px #c9ccd3}}#dl .b .y{{background:#1f5fd0;color:#fff;box-shadow:none}}
#br{{position:absolute;left:935px;top:120px;width:615px;height:560px;border-radius:18px;background:#fff;color:#1c2230;overflow:hidden;box-shadow:0 30px 70px #000a;font:400 20px/1.4 F}}#br .u{{background:#17181c;padding:12px 16px 18px;display:flex;gap:9px;align-items:center}}#br .u i{{width:13px;height:13px;border-radius:50%;background:#4a4d57}}#br .u span{{flex:1;margin-left:10px;background:#2a2d34;color:#d5d8df;border-radius:10px;font:400 18px/36px F;padding:0 16px}}
.in{{margin:0 28px;border:2px solid #ccd2dd;border-radius:10px;padding:11px 16px}}.in.b{{height:286px;margin-top:16px}}.in pre{{margin:14px 0 0;background:#eef1f6;border-radius:8px;padding:11px 14px;font:400 16.500px/1.42 ui-monospace,"DejaVu Sans Mono",monospace}}.in .z{{color:#5b6474}}.go{{position:absolute;right:28px;bottom:24px;width:132px;border-radius:9px;background:#1f8a4c;color:#fff;font:600 21px/48px F;text-align:center}}
#ok{{position:absolute;left:0;right:0;top:66px;bottom:0;background:#fff;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:24px;font:800 42px/1 F;letter-spacing:-.03em}}#ok i{{width:120px;height:120px;border-radius:50%;background:#1f8a4c;padding:26px}}
#cur{{position:absolute;left:0;top:0;width:36px}}#rg{{position:absolute;width:64px;height:64px;border-radius:50%;border:5px solid #ff3b2f}}#hl{{position:absolute;border-radius:16px;box-shadow:0 0 0 5px #ff3b2f}}</style>{cerros("agua", 1600, 800, .9, .9, .001, 10)}
<h2>{X["h"]}</h2><ul>{st}</ul><p class="f">{X["f"]}</p>{m}<div class="k"><img id="i1" src="reporte-1{S}.png"><img id="i2" src="reporte-2{S}.png"><img id="i3" src="reporte-3{S}.png"></div>{q}
<div id="dl"><div class="t">{X["dt"]}</div><p>{X["d"]}</p><p style="margin-top:14px">{X["q"]}</p><div class="b"><span class="y">{X["y"]}</span><span>{X["n"]}</span></div></div>
<div id="br"><div class="u"><i></i><i></i><i></i><span>github.com/kconken16/MoniQuick/issues/new</span></div><div style="height:20px"></div><div class="in">[Monitor] XG249CM (AUS24B0): no response</div><div class="in b"><div class="z">{X["w"]}</div><div id="ty" style="min-height:28px;font-weight:600"></div><pre>Moni Quick 2.5.0-beta
Monitor: XG249CM (AUS24B0)
Connection: DisplayPort / USB-C
Mode: 1920x1080 270 Hz
DDC/CI: no response</pre></div><div class="go">Create</div><div id="ok"><i><svg viewBox="0 0 24 24"><path d="M5 12.500l5 5 9-10" fill="none" stroke="#fff" stroke-width="3.500" stroke-linecap="round" stroke-linejoin="round"/></svg></i>{X["ok"]}</div></div>
<div id="hl"></div><div id="rg"></div><svg id="cur" viewBox="-2 -2 18 24"><path d="M0 0V17L4 13.400 6.800 19.600 9.600 18.400 6.900 12.400 12.200 12z" fill="#fff" stroke="#120d0f" stroke-width="1.800" stroke-linejoin="round" paint-order="stroke"/></svg>
<script>const $=i=>document.getElementById(i),E=u=>u<0?0:u>1?1:u*u*u*(u*(6*u-15)+10),TX={X["b"]!r};
const P=[[0,1290,640],[.7,1290,640],[1.5,750,568],[3.2,750,568],[4.2,770,718],[4.9,770,718],[5.7,1035,YY],[6.3,1035,YY],[7.0,1300,560],[8.3,1300,560],[9.0,1440,634],[11,1440,634],[12,1440,634]],CL=[1.65,4.4,6.1,9.2];
function cuadro(t){{let i=0;while(P[i+1][0]<t)i++;const[a,x0,y0]=P[i],[b,x1,y1]=P[i+1],e=E((t-a)/(b-a)),x=x0+(x1-x0)*e,y=y0+(y1-y0)*e;$('cur').style.transform=`translate(${{x-4}}px,${{y-4}}px)`;
let r=0;for(const c of CL){{const k=(t-c)/.4;if(k>=0&&k<1){{$('rg').style.cssText=`left:${{x-32}}px;top:${{y-32}}px;transform:scale(${{.3+.9*k}});opacity:${{1-k}}`;r=1}}}}if(!r)$('rg').style.opacity=0;
$('i1').style.opacity=t<1.75?1:0;$('i2').style.opacity=t>=1.75&&t<2.7?1:0;$('i3').style.opacity=t>=2.7?1:0;
const pulse=.55+.45*Math.sin(t*7);$('hl').style.cssText=t<1.65?`left:634px;top:532px;width:190px;height:64px;border-radius:9px;opacity:${{pulse}}`:t>2.8&&t<4.4?`left:634px;top:682px;width:{ '221' if S else '202' }px;height:64px;border-radius:9px;opacity:${{pulse}}`:'opacity:0';
$('dl').style.opacity=t>4.55&&t<6.25?1:0;const s=E((t-6.25)/.5);$('br').style.transform=`translateX(${{(1-s)*760}}px)`;$('ty').textContent=TX.slice(0,Math.max(0,Math.round((t-7.1)/1.2*TX.length)));$('ok').style.opacity=t>9.35?1:0;
const st=t<1.75?0:t<6.25?1:t<9.35?2:3;[0,1,2].forEach(n=>$('s'+n).className=n<st?'d':n==st?'a':'')}}
const yb=document.querySelector('#dl .y').getBoundingClientRect(),yx=yb.left+60,yy=yb.top+24;for(const p of P)if(p[1]==1035){{p[1]=yx;p[2]=yy}}cuadro(0)</script>'''.replace("YY", "0")
if __name__ == "__main__":
    fotos = [float(a) for a in sys.argv[1:]]
    with sync_playwright() as pw:
        b = pw.chromium.launch(executable_path=subprocess.check_output(["which", "google-chrome"], text=True).strip(), args=["--no-sandbox", "--allow-file-access-from-files"]); g = b.new_page(viewport={"width": 1600, "height": 800})
        for S, X in T.items():
            f = f"{D}/_g.html"; open(f, "w").write(pagina(S, X)); g.goto("file://" + f); g.evaluate("document.fonts.ready"); g.wait_for_timeout(300)
            if fotos:
                for t in fotos: g.evaluate(f"cuadro({t})"); g.screenshot(path=f"/tmp/q{S}-{t}.png")
                continue
            v = subprocess.Popen(f"ffmpeg -v error -y -f image2pipe -c:v mjpeg -r {FPS} -i - -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p -c:v libx264 -crf 14 -preset veryfast -color_primaries bt709 -color_trc bt709 -colorspace bt709 -color_range tv -movflags +faststart {DOC}/reporte{S}.mp4".split(), stdin=subprocess.PIPE)
            for n in range(round(FPS * DUR)): g.evaluate(f"cuadro({n / FPS})"); v.stdin.write(g.screenshot(type="jpeg", quality=95))
            v.stdin.close(); assert v.wait() == 0
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", f"{DOC}/reporte{S}.mp4", "-vf", "scale=in_color_matrix=bt709:in_range=tv:out_range=pc,format=rgb24,split[a][b];[a]palettegen=stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle", f"{DOC}/reporte{S}.gif"], check=True)
        b.close(); os.remove(f"{D}/_g.html")
