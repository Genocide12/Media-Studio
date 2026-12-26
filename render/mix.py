"""Use the provided editorial loop and the local sound pack. No network."""
import numpy as np
from pathlib import Path
import sys, subprocess, random
import wave
rate=48000
random.seed(77)
assets=Path(sys.argv[1])
def read(f):
    b=subprocess.check_output(['ffmpeg','-v','error','-i',str(f),'-f','f32le','-ac','2','-ar',str(rate),'-'])
    return np.frombuffer(b,dtype='<f4').reshape(-1,2)
audio=read(next((assets/'bgm').glob('02_*.mp3')))[:rate*20]
x=np.arange(len(audio))/rate
vol=np.interp(x,[0,8.7,8.88,9.78,10.05,17.4,17.54,18.35,18.5,19.65,20],[1,1,.29,.26,1,1,.1,.1,.92,.92,0])
out=audio*.094/np.sqrt(np.mean(audio**2))*vol[:,None]
cache={}
def fx(t,s,g=.25,pan=0,speed=1):
    if s not in cache:
        file=next((assets/'sfx').glob('*/'+s+'.wav'))
        cache[s]=read(file)
    y=cache[s]
    y=y[(np.arange(0,len(y)-1,speed)).astype(int)]
    y=y/max(np.max(abs(y)),.001)*g
    i=round(rate*t);end=min(i+len(y),len(out))
    out[i:end]+=y[:end-i]*[1-pan,1+pan]
fx(.04,'swish-soft')
fx(.13,'impact-medium-soft')
for t,num in [(1.14,25),(10.36,33)]:
    fx(t,'zip-in-medium',.21)
    for k in range(num):
        fx(t+k/22,'keyboard-letter-'+random.choice(['soft','medium','firm']),.105,random.uniform(-.24,.24),random.uniform(.93,1.15))
    fx(t+num/22+.06,'keyboard-return-firm',.36)
fx(2.51,'click-button-firm',.4)
fx(3.12,'shimmer-short-bright',.25)
at=[3.125,4.375,5,5.625,5.9375]+[6.25+j*.105+k*.65 for k in range(4) for j in range(6)]
for i,t in enumerate(at):
    fx(t,'appear-poof' if i%2==0 else 'swish-soft',.24 if i<6 else .124,random.uniform(-.23,.23),1+.09*(i%6))
    fx(t+.294,'impact-light-firm',.25 if i<6 else .128,random.uniform(-.22,.22),1+.18*(i%5))
fx(3.43,'notification-message-in-soft',.26)
fx(4.67,'notification-attention-soft',.22)
fx(5.77,'digital-denied',.18)
fx(6.11,'zip-out-medium',.21)
fx(7.76,'riser-1s-soft',.22)
fx(8.7,'whoosh-medium-hard',.36)
fx(8.92,'cinematic-slam-big',.47)
fx(9.86,'mechanical-switch-heavy',.48)
fx(10,'appear-dissolve',.31)
fx(12.25,'notification-success-soft',.32)
fx(13.54,'zip-out-soft',.23)
for i in range(3):
    t=13.75+.625*i
    fx(t,'appear-poof',.24,(i-1)*.28)
    fx(t+.294,'impact-medium-soft',.23)
    fx(t+.30,'digital-blip-subtle',.19,(i-1)*.25,[1,1.26,1.5][i])
fx(15.65,'shimmer-short-soft',.23)
fx(17.18,'swish-soft',.25)
fx(17.49,'notification-failure-pluck',.38,speed=.85)
fx(18.48,'sting-playful-short',.3)
out*=np.interp(x,[0,.02,19.88,20],[0,1,1,0])[:,None]
with wave.open('mix.wav','wb') as f:
    f.setparams((2,2,rate,0,'NONE',''))
    f.writeframes((out*(31600/np.max(abs(out)))).astype('<i2').tobytes())
