import cairosvg,io
from PIL import Image
def svg(small):
    eye=lambda x,m:f'''<g transform="translate({x},276) scale({m},1)">
 <ellipse cx="0" cy="0" rx="{46 if small else 40}" ry="{60 if small else 54}" fill="#1a0d14"/>
 <ellipse cx="0" cy="10" rx="{36 if small else 31}" ry="{46 if small else 42}" fill="url(#iris)"/>
 {'' if small else '<ellipse cx="0" cy="8" rx="13" ry="20" fill="#2a0710"/>'}
 <circle cx="-13" cy="-20" r="{19 if small else 15}" fill="#fff"/>{'' if small else '<circle cx="14" cy="26" r="8" fill="#fff" opacity=".9"/>'}
 <path d="M-50 -30 Q-10 -74 52 -44 L62 -56" fill="none" stroke="#1a0d14" stroke-width="{17 if small else 13}" stroke-linecap="round" stroke-linejoin="round"/></g>'''
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512"><defs>
<linearGradient id="iris" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#8f1220"/><stop offset=".55" stop-color="#ff3b2f"/><stop offset="1" stop-color="#ffb27a"/></linearGradient>
<linearGradient id="hair" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff5a4a"/><stop offset="1" stop-color="#c81e2e"/></linearGradient>
<clipPath id="scr"><rect x="66" y="116" width="380" height="270" rx="40"/></clipPath></defs>
<path d="M206 400 h100 l14 56 h-128z" fill="#2b2e35"/><rect x="146" y="450" width="220" height="30" rx="15" fill="#3b3f48"/>
<path d="M70 150 L84 26 Q88 12 101 20 L206 104z" fill="url(#hair)"/><path d="M442 150 L428 26 Q424 12 411 20 L306 104z" fill="url(#hair)"/>
<path d="M98 112 L104 62 L150 100z" fill="#ffd3c9"/><path d="M414 112 L408 62 L362 100z" fill="#ffd3c9"/>
<rect x="40" y="90" width="432" height="322" rx="62" fill="#1b1d22"/><rect x="40" y="90" width="432" height="322" rx="62" fill="none" stroke="#4a4f5a" stroke-width="7"/>
<rect x="66" y="116" width="380" height="270" rx="40" fill="#ffe9e0"/>
<g clip-path="url(#scr)">
{'' if small else '<ellipse cx="112" cy="334" rx="30" ry="15" fill="#ff8f86" opacity=".75"/><ellipse cx="400" cy="334" rx="30" ry="15" fill="#ff8f86" opacity=".75"/>'}
{eye(164,-1)}{eye(348,1)}
<path d="{'M226 340 Q256 372 286 340' if small else 'M232 338 Q244 354 256 340 Q268 354 280 338'}" fill="none" stroke="#7a1a24" stroke-width="{15 if small else 9}" stroke-linecap="round" stroke-linejoin="round"/>
<path d="M56 100 H456 V270 Q436 236 428 176 Q408 222 372 212 Q352 204 346 170 Q320 226 280 216 Q258 206 254 168 Q226 224 182 214 Q160 206 158 174 Q136 222 96 206 Q88 240 56 276z" fill="url(#hair)"/>
{'' if small else '<path d="M120 142 Q250 116 392 146" fill="none" stroke="#ffb3a6" stroke-width="12" stroke-linecap="round" opacity=".75"/>'}
</g></svg>'''
def png(s,small): return Image.open(io.BytesIO(cairosvg.svg2png(svg(small).encode(),output_width=s,output_height=s))).convert('RGBA')
sizes=[16,20,24,32,40,48,64,128,256]; ims=[png(s,s<=32) for s in sizes]
ims[-1].save('assets/app.ico',sizes=[(s,s) for s in sizes],append_images=ims[:-1])
sh=Image.new('RGBA',(700,280),(20,22,26,255)); x=10
for s in(256,128,48,32,24,16): im=png(s,s<=32); sh.alpha_composite(im,(x,10)); x+=s+14
sh.save('/tmp/icon.png')
