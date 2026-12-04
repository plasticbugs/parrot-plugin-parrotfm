# the demo's "recordings", all made here from nothing: a choir, a drum break, a chord stab, a parrot
import numpy as np, sys
from scipy import signal
from scipy.io import wavfile
R=44100; OUT=19668; rng=np.random.default_rng(7)
def bp(x,f,q): b,a=signal.iirpeak(f/(R/2),q); return signal.lfilter(b,a,x)
def lp(x,f,o=2): b,a=signal.butter(o,f/(R/2)); return signal.lfilter(b,a,x)
def hp(x,f,o=2): b,a=signal.butter(o,f/(R/2),'high'); return signal.lfilter(b,a,x)
def room(x,t=.5,mix=.2,seed=3,bright=5000):
    r=np.random.default_rng(seed); n=int(t*R); ir=r.standard_normal(n)*np.exp(-np.arange(n)/R*6.9/t); ir=lp(ir,bright); ir/=np.sqrt((ir**2).sum())
    y=signal.fftconvolve(x,ir)[:len(x)]; return x*(1-mix)+y*mix*2
def glottal(f,n,seed):
    r=np.random.default_rng(seed); t=np.arange(n)/R; drift=np.interp(t,np.linspace(0,n/R,12),r.normal(0,.0022,12)); vib=.0045*np.sin(2*np.pi*(5.1+r.uniform(-.4,.4))*t+r.uniform(0,6))*np.minimum(1,t/.5)
    ph=np.cumsum(f*(1+drift+vib)/R)+r.uniform(); p=ph%1; return lp(np.where(p<.6,np.sin(np.pi*p/.6)**2,0)-.3,6000,1)+.02*r.standard_normal(n)
def formant(x,fs): return sum(g*bp(x,f,f/bw) for f,bw,g in fs)
AH=[(760,90,1),(1180,110,.6),(2750,160,.22),(3600,220,.12)]; EH=[(520,80,1),(1850,120,.5),(2550,170,.3),(3700,220,.12)]; EE=[(300,60,1),(2250,120,.45),(3000,180,.3),(3900,220,.1)]
def norm(x,p=.95): return x*p/np.abs(x).max()
def choir():
    n=int(2.3*R); x=sum(formant(np.diff(glottal(261.63*d,n,i),prepend=0),[(f*s,b,g) for f,b,g in AH]) for i,(d,s) in enumerate(((.994,.95),(1.0,1),(1.006,1.06),(.9985,1.1),(.5,.93),(1.0035,.9))))
    t=np.arange(n)/R; return norm(room(x*np.minimum(1,t/.06),1.2,.3)), 261.63
def hey():
    n=int(.42*R); t=np.arange(n)/R; out=0
    for i,d in enumerate((.8,1,1.26,1.5)):
        f=220*d*(1+.12*np.exp(-t/.05)-.25*np.maximum(0,t-.15)); r=np.random.default_rng(40+i); ph=np.cumsum(f/R); p=ph%1; g=np.diff(np.where(p<.6,np.sin(np.pi*p/.6)**2,0),prepend=0)+.01*r.standard_normal(n)
        w=np.clip((t-.08)/.17,0,1); out=out+formant(g,EH)*(1-w)+formant(g,EE)*w
    br=hp(rng.standard_normal(n),1500)*np.exp(-t/.018)*.006; e=np.minimum(1,t/.012)*np.where(t<.2,1,np.exp(-(t-.2)/.07)); return norm(room(np.tanh(6*norm(out*e+br*np.abs(out).max()*20))*.9,.4,.22))
def kick(n): t=np.arange(n)/R; return np.sin(2*np.pi*(52*t+6.2*(1-np.exp(-t/.028))))*np.exp(-t/.16)+.35*lp(rng.standard_normal(n),3500)*np.exp(-t/.004)
def snare(n,v=1): t=np.arange(n)/R; return (.55*np.sin(2*np.pi*(188*t+1.2*(1-np.exp(-t/.015))))*np.exp(-t/.09)+.3*np.sin(2*np.pi*331*t)*np.exp(-t/.05)+.8*hp(rng.standard_normal(n),1400)*np.exp(-t/.11)+.4*bp(rng.standard_normal(n),5200,2)*np.exp(-t/.06))*v
def hat(n,o=0): t=np.arange(n)/R; m=sum(signal.square(2*np.pi*f*t) for f in (2483,3137,4211,5477,6029,6871)); return hp(m*.12+.5*rng.standard_normal(n),6500,4)*np.exp(-t/(.22 if o else .035))
def brk(bpm=112):
    s=60/bpm/4; n=int(round(16*s*R)); x=np.zeros(n+R); sw=.14*s
    def put(y,i,v): a=int((i*s+(sw if i%2 else 0))*R); x[a:a+len(y)]+=y*v
    for i,v in ((0,1),(2,.5),(7,.75),(10,1),(11,.55)): put(kick(int(.4*R)),i,v)
    for i,v in ((4,1),(12,1),(6,.16),(9,.22),(15,.28),(14,.12)): put(snare(int(.35*R)),i,v)
    for i in range(0,16,2): put(hat(int(.1*R)),i,.42 if i%4 else .55)
    put(hat(int(.4*R),1),14,.4); put(hat(int(.1*R)),3,.2); put(hat(int(.1*R)),11,.2)
    y=room(np.tanh(2.2*x),.35,.3,9,7000); y[:R]+=0; y=np.tanh(1.7*y/np.abs(y).max()); return norm(y[:n]),[int(round((i*s+(sw if i%2 else 0))*OUT)) for i in range(16)]
def stab():
    n=int(1.1*R); t=np.arange(n)/R; x=0
    for k in (0,3,7,10,14):
        for d in (-.09,0,.08): f=130.81*2**((k+d)/12); x=x+signal.sawtooth(2*np.pi*f*t+rng.uniform(0,6))
    x=lp(x,2600,3)*np.minimum(1,t/.003)*np.exp(-t/.28); return norm(room(np.tanh(x*.35),.8,.3,5))
def parrot():
    n=int(.95*R); t=np.arange(n)/R; y=np.zeros(n)
    for a,l,f0,f1 in ((0,.17,1500,2300),(.23,.5,2500,1150)):
        i=slice(int(a*R),int((a+l)*R)); u=np.arange(i.stop-i.start)/R; w=u/l; f=f0*(f1/f0)**w*(1+.05*np.sin(2*np.pi*31*u)); ph=2*np.pi*np.cumsum(f/R)
        z=np.sin(ph+1.6*np.sin(ph*.5)+.9*np.sin(2*np.pi*143*u))*(.65+.35*np.sin(2*np.pi*71*u))+.25*bp(rng.standard_normal(len(u)),2600,1.5)
        y[i]=np.tanh(2.6*z)*np.sin(np.pi*np.clip(w,0,1))**.45
    return norm(room(hp(y,700),.3,.15))
def emit(h,name,x,root=60,loop=None,slices=None):
    y=signal.resample_poly(x,4917,11025); y=np.clip(norm(y)*32767,-32768,32767).astype(np.int16); print(name,len(y),'samples',len(y)*2//1024,'KB'); l0=l1=0
    if loop:
        l0,l1=int(loop[0]*OUT),int(loop[1]*OUT); m=int(.16*OUT); w=np.sqrt(np.linspace(0,1,m)); y[l1-m:l1]=(y[l1-m:l1]*np.sqrt(1-w**2)+y[l0-m:l0]*w).astype(np.int16); y=y[:l1+64]
    h.write(f'static const int16_t {name}_d[{len(y)}] = {{'+','.join(map(str,y))+'};\n'); sl=(slices or [])+[len(y)] if slices else [0]
    h.write(f'static const sq_sample_t {name} = {{{name}_d, {len(y)}, {OUT}.f, {root}, {l0}, {l1}, {{{",".join(map(str,sl))}}}, {len(slices) if slices else 0}}};\n')
    wavfile.write(f'samples/{name[2:]}.wav',R,(norm(x)*32767).astype(np.int16))
import os; os.makedirs('samples',exist_ok=True)
with open('samples.h','w') as h:
    h.write('// made by mksamples.py\n#include "sq.h"\n'); emit(h,'s_choir',choir()[0],60,(1.0,2.2)); emit(h,'s_hey',hey(),60); b,sl=brk(); emit(h,'s_break',b,36,None,sl); emit(h,'s_stab',stab(),48); emit(h,'s_parrot',parrot(),60)
