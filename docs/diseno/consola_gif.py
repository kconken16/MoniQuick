"""GIF y MP4 horizontales del cambio de entrada. Se dibuja cuadro a cuadro: la pagina expone cuadro(t)."""
import os, subprocess, sys
from playwright.sync_api import sync_playwright
from generar import CSS, escena as cerros
from consola import PC, GAME, T, escena, peek
D = os.path.dirname(os.path.abspath(__file__)); DOC = os.path.dirname(D); FPS, DUR = 25, 8.4
def pagina(S, X):
    m, q = peek(1090, 18, 170); sc = escena("no").replace('<path d="M148 128h604v364H148z" fill="#050506"/>', f'<path d="M148 128h604v364H148z" fill="#050506"/><g id="pc">{PC}</g><g id="ga">{GAME}<g id="road"></g></g>')
    sc = sc.replace('<path d="M180 690', '<path id="ca" d="M180 690').replace('<path d="M650 720', '<path id="cb" d="M650 720')
    return f'''<!doctype html><meta charset="utf-8"><style>{CSS}svg{{display:block;width:100%}}.esc{{position:absolute;inset:0;width:100%;height:100%}}body{{width:1600px;height:800px;background:#0d0a07;color:#fff1dc}}h2{{position:absolute;left:74px;top:62px;width:640px;font:800 92px/.92 F;letter-spacing:-.055em;text-wrap:balance}}.e{{position:absolute;left:730px;top:46px;width:840px}}
.card{{position:absolute;left:74px;top:426px;width:546px;height:250px;border-radius:22px;overflow:hidden;background:#000;box-shadow:0 0 0 1px #ffffff2e,0 30px 60px #0009}}.card img{{position:absolute;left:12px;top:0}}.cb{{position:absolute;left:300px;top:180px;width:232px;height:44px;background:#000;color:#fff1dc;font:600 20.5px/44px F;padding:0 28px 0 0;text-align:right}}.cb.h span{{box-shadow:0 3px #ff3b2f}}.cb svg{{position:absolute;right:9px;top:15px;width:9px}}
.mn{{position:absolute;left:310px;top:652px;width:297px;background:#fff;border-radius:12px;padding:5px;color:#17181c;font:400 19px/32px F;box-shadow:0 10px 30px #0005}}.mn div{{border-radius:8px;padding:0 12px 0 36px;position:relative}}.mn div.s{{background:#e9eaee}}.mn div.k:before{{content:"";position:absolute;left:14px;top:9px;width:6px;height:11px;border:solid #17181c;border-width:0 2px 2px 0;transform:rotate(42deg)}}
#cur{{position:absolute;left:0;top:0;width:34px}}#rg{{position:absolute;width:60px;height:60px;border-radius:50%;border:4px solid #fff}}</style>{cerros("ocre", 1600, 800, .9, .9, .001, 12)}
<h2>{X["h"]}</h2>{m}<div class="e">{sc}</div>{q}<div class="card"><img src="entrada{S}.png"><div class="cb" id="cb0"><span id="port"></span><svg viewBox="0 0 9 15"><path d="M2 2l5.400 5.500L2 13" fill="none" stroke="#ff3b2f" stroke-width="2.800" stroke-linecap="round" stroke-linejoin="round"/></svg></div></div>
<div class="mn" id="mn"><div>DisplayPort</div><div>HDMI</div><div>USB-C</div></div><div id="rg"></div><svg id="cur" viewBox="-2 -2 18 24"><path d="M0 0V17L4 13.400 6.800 19.600 9.600 18.400 6.900 12.400 12.200 12z" fill="#fff" stroke="#120d0f" stroke-width="1.800" stroke-linejoin="round" paint-order="stroke"/></svg>
<script>const $=i=>document.getElementById(i),E=u=>u<0?0:u>1?1:u*u*u*(u*(6*u-15)+10);
const P=[[0,650,560],[.9,650,560],[1.5,540,630],[2.0,540,630],[2.4,470,714],[4.9,470,714],[5.4,540,630],[5.9,540,630],[6.3,470,680],[7.2,470,680],[8.0,650,560],[9,650,560]];
const CL=[1.65,2.55,5.55,6.45];
function cuadro(t){{let i=0;while(P[i+1][0]<t)i++;const[a,x0,y0]=P[i],[b,x1,y1]=P[i+1],e=E((t-a)/(b-a)),x=x0+(x1-x0)*e,y=y0+(y1-y0)*e;$('cur').style.transform=`translate(${{x-4}}px,${{y-4}}px)`;
let r=0;for(const c of CL){{const k=(t-c)/.4;if(k>=0&&k<1){{const s=.3+.9*k;$('rg').style.cssText=`left:${{x-30}}px;top:${{y-30}}px;transform:scale(${{s}});opacity:${{1-k}};border-color:#ff3b2f`;r=1}}}}if(!r)$('rg').style.opacity=0;
const open=(t>1.7&&t<2.62)||(t>5.6&&t<6.52),sel=t>2.62&&t<6.52?1:0;$('mn').style.display=open?'block':'none';[...$('mn').children].forEach((d,n)=>d.className=(n==sel?'k ':'')+(open&&y>657+n*32&&y<=689+n*32?'s':''));$('port').textContent=sel?'HDMI':'DisplayPort';$('cb0').className='cb'+(y>605&&y<652&&x<606?' h':'');
const con=t>3.0&&t<6.52,pc=t<2.62||t>6.9;$('pc').style.opacity=pc?1:0;$('ga').style.opacity=con?1:0;$('ca').setAttribute('stroke',sel?'#00000038':'#ff3b2f');$('cb').setAttribute('stroke',sel?'#ff3b2f':'#00000038');
let h='<path d="M425 372H475L560 492H340z" fill="#241026"/>';for(let n=0;n<4;n++){{const p=((n+t*1.6)%4)/4,q=p*p,y=372+122*q,k=3+26*q,l=3+30*q;h+=`<path d="M${{450-k/2}} ${{y}}h${{k}}l${{k*.12}} ${{l}}h${{-k*1.24}}z" fill="#ffe3a8"/>`}}$('road').innerHTML=h+`<g transform="translate(${{Math.sin(t*2.2)*14}} ${{Math.sin(t*19)*1.2}})"><path d="M392 470l14-40q3-9 13-9h62q10 0 13 9l14 40z" fill="#ff3b2f"/><path d="M412 446l7-17h62l7 17z" fill="#2b1420"/><rect x="386" y="462" width="128" height="22" rx="8" fill="#d2222b"/><rect x="394" y="466" width="24" height="10" rx="5" fill="#ffe3a8"/><rect x="482" y="466" width="24" height="10" rx="5" fill="#ffe3a8"/></g>`}}cuadro(0)</script>'''
if __name__ == "__main__":
    fotos = [float(a) for a in sys.argv[1:]]
    with sync_playwright() as pw:
        b = pw.chromium.launch(executable_path=subprocess.check_output(["which", "google-chrome"], text=True).strip(), args=["--no-sandbox", "--allow-file-access-from-files"]); g = b.new_page(viewport={"width": 1600, "height": 800})
        for S, X in T.items():
            f = f"{D}/_g.html"; open(f, "w").write(pagina(S, X)); g.goto("file://" + f); g.evaluate("document.fonts.ready"); g.wait_for_timeout(300)
            if fotos:
                for t in fotos: g.evaluate(f"cuadro({t})"); g.screenshot(path=f"/tmp/g{S}-{t}.png")
                continue
            v = subprocess.Popen(f"ffmpeg -v error -y -f image2pipe -c:v mjpeg -r {FPS} -i - -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p -c:v libx264 -crf 14 -preset veryfast -color_primaries bt709 -color_trc bt709 -colorspace bt709 -color_range tv -movflags +faststart {DOC}/consola{S}.mp4".split(), stdin=subprocess.PIPE)
            for n in range(round(FPS * DUR)): g.evaluate(f"cuadro({n / FPS})"); v.stdin.write(g.screenshot(type="jpeg", quality=95))
            v.stdin.close(); assert v.wait() == 0
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", f"{DOC}/consola{S}.mp4", "-vf", "scale=in_color_matrix=bt709:in_range=tv:out_range=pc,format=rgb24,split[a][b];[a]palettegen=stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle", f"{DOC}/consola{S}.gif"], check=True)
        b.close(); os.remove(f"{D}/_g.html")
