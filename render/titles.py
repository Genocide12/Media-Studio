"""Russian motion titles, RGB24 1080x1920 at 60 fps. Pass the local font folder."""
import sys, math, functools
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(sys.argv[1])
ice='#53fff1'; white='#fffaff';sun='#ffce55';pink='#ff6585';base='#111128'
@functools.lru_cache(None)
def font(size,f='Unbounded-800'):
    return ImageFont.truetype(str(root/(f+'.ttf')),size)
def clamp(v):return min(1,max(0,v))
def smooth(x):
    x=clamp(x)
    return x*x*(3-2*x)
def pop(x):
    x=clamp(x)-1
    return 1+2.35*x**3+1.35*x**2
@functools.lru_cache(None)
def word(s,col,size,f):
    w=font(size,f)
    while w.getlength(s)>888:
        size-=1; w=font(size,f)
    img=Image.new('RGBA',(round(w.getlength(s))+44,size*2+32))
    d=ImageDraw.Draw(img)
    x,y=img.width//2,img.height//2
    for dy,ink,outline in [(8,base,10),(0,col,7)]:
        d.text((x,y+dy),s,anchor='mm',font=w,fill=ink,stroke_width=outline,stroke_fill=base)
    return img
def layer(im,g,x,y,s=1):
    if s<.035:return
    if abs(s-1)>.0005:g=g.resize((round(g.width*s),round(g.height*s)),Image.Resampling.BICUBIC)
    im.paste(g,(round(x-g.width/2),round(y-g.height/2)),g)
def line(im,t,start,end,s,y,col=white,size=80,f='Unbounded-800',strong=False):
    if start<=t<end:
        q=pop((t-start)/.24)
        scale=(.3 if strong else .82)+( .7 if strong else .18)*q
        layer(im,word(s,col,size,f),530,y+70*(1-q)-20*smooth((t-end+.12)/.12),scale)
@functools.lru_cache(None)
def editor(ok,count,caret):
    g=Image.new('RGBA',(874,310));d=ImageDraw.Draw(g)
    col=ice if ok else pink
    d.rounded_rectangle((5,11,871,308),38,fill=(4,4,19,104))
    d.rounded_rectangle((1,1,868,296),36,fill=(14,15,37,249),outline='#54537b',width=3)
    d.text((46,42),'cats.py',font=font(31,'JetBrainsMono'),anchor='lm',fill='#bac0e1')
    d.polygon([(793,30),(793,56),(815,43)],fill=col)
    d.line((5,81,864,81),fill='#373756',width=2)
    mono=font(62,'JetBrainsMono')
    spans=[('for ',pink),('i ',white),('in ',pink),('range',ice),('(',white),('3',sun),('):',white)] if ok else [('while ',pink),('True',sun),(':',white)]
    left=count
    for row,tokens in enumerate([spans,[('    ',white),('spawn_cat',ice),('()',white)]]):
        x,y=91,139+row*90
        d.text((41,y),str(row+1),font=font(34,'JetBrainsMono'),anchor='lm',fill='#727a98')
        for s,c in tokens:
            part=s[:max(0,left)];d.text((x,y),part,anchor='lm',font=mono,fill=c)
            x+=mono.getlength(part);left-=len(s)
        if caret and (left<0 and row==0 or row==1 and count>=sum(len(s) for s,c in spans)):
            d.rectangle((x+4,y-29,x+9,y+34),fill=white)
    return g
def title(im,t):
    # Centered 9:16 safe area, away from Shorts toolbar
    if t<17.45:
        layer(im,word('NextGen',white,35,'Unbounded-800'),532,103)
    line(im,t,-.35,2.5,'Я хотел всего',244,white,70)
    line(im,t,-.038,2.5,'ОДНОГО КОТА',360,sun,98)
    line(im,t,2.5,3.4,'Запускаю…',258,ice)
    line(im,t,3.41,4.52,'Привет!',250,sun,96,strong=True)
    line(im,t,4.56,5.63,'Ещё один?',233,white,80)
    line(im,t,5.63,6.25,'Ой.',230,pink,118,strong=True)
    for ok,st,en in [(False,1.14,6.25),(True,10.36,13.75)]:
        if st<=t<en:
            q=pop((t-st)/.32)-smooth((t-en+.2)/.2)
            n=min(36,int((t-st)*22))
            layer(im,editor(ok,n,(t-st)%0.52<.29),521,1487+(1-q)*510)
    line(im,t,6.25,8.75,'while True',1343,sun,100,'JetBrainsMono')
    line(im,t,6.44,8.75,'повторяет команду',1459,white,64)
    line(im,t,6.81,8.75,'без конца',1560,ice,81)
    line(im,t,8.79,9.98,'СТОП!',387,pink,164,strong=True)
    line(im,t,10,13.75,'А если нужны',242,white,73)
    line(im,t,10.25,13.75,'РОВНО ТРИ?',350,ice,102)
    line(im,t,13.75,17.33,'range(3)',248,ice,106,'JetBrainsMono')
    line(im,t,13.91,17.33,'три повтора',366,white,84)
    for i,txt in enumerate(['1 кот','2 кота','3 кота']):
        line(im,t,14.04+i*.625,14.665+i*.625 if i!=2 else 17.33,txt,1482,sun,107,strong=True)
    line(im,t,17.47,20,'А четвёртый?',174,white,82,strong=True)
    line(im,t,18.43,20,'Он тут жил.',297,sun,91)
    return im
if __name__=='__main__':
    for i in range(1200):
        raw=sys.stdin.buffer.read(1080*1920*3)
        if len(raw)!=1080*1920*3:raise EOFError(i)
        im=Image.frombytes('RGB',(1080,1920),raw)
        sys.stdout.buffer.write(title(im,i/60).tobytes())
