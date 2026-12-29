from PIL import Image, ImageDraw, ImageFont
F='/usr/share/fonts/truetype/jetbrains-mono/JetBrainsMono-Bold.ttf'
CH=".,:;-=+*x#%@()|/\\~^'osev"
out=['/* generated from JetBrains Mono (OFL) */','#define NCH %d'%len(CH),'static const char CHARS[]="%s";'%CH.replace('\\','\\\\')]
S=[(9,8,12),(12,10,16),(17,14,22),(24,20,32)]
out.append('static const int GW[4]={%s},GH[4]={%s};'%(','.join(str(s[1]) for s in S),','.join(str(s[2]) for s in S)))
for n,(px,w,h) in enumerate(S):
    f=ImageFont.truetype(F,px); rows=[]
    for c in CH:
        im=Image.new('L',(w,h)); ImageDraw.Draw(im).text((w/2,h/2),c,font=f,fill=255,anchor='mm'); rows.append('{'+','.join(map(str,im.tobytes()))+'}')
    out.append('static const unsigned char G%d[NCH][%d]={%s};'%(n,w*h,',\n'.join(rows)))
open('atlas.h','w').write('\n'.join(out)+'\n')
