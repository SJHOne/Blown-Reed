"""Trial sounds for Blown Reed: a free reed blown by the modulation wheel, and what can be done to it. All calculated. python reed.py"""
import numpy as np, scipy.signal as ss, soundfile as sf, os
sr=48000; X=4; hi=sr*X; here=os.path.dirname(os.path.abspath(__file__)); rnd=np.random.default_rng(1959)
hz=lambda m: 440*2**((m-69)/12)
def slow(n,rate,seed): q=np.random.default_rng(seed); k=max(4,int(n/sr*rate)+4); return np.interp(np.linspace(0,k-1,n),np.arange(k),q.normal(0,1,k))
def reed(m,breath,on,off,bend=None,seed=0):
    """One reed. breath: 0 to 1 for every sample. on, off: when the key is down, seconds. bend: semitones for every sample.
    The tongue swings through its slot; air passes when it is clear of the slot, on both sides but not equally; what is heard is the change in that flow."""
    n=len(breath); t=np.arange(n)/sr; f=hz(m); slowness=.028*(440/f)**.7           # big reeds are slow to speak
    gate=((t>=on)&(t<off)).astype(float); want=breath*gate; a=np.zeros(n); s=0.
    up=1-np.exp(-1/(slowness*sr)); down=1-np.exp(-1/(.035*sr))
    for i in range(n): w=want[i]; s+=(up*(.35+1.3*w) if w>s else down)*(w-s); a[i]=s
    cents=6-16*a+1.6*slow(n,5,seed)-22*np.exp(-np.maximum(t-on,0)/.03)                # harder breath flattens it; it speaks a little flat (both guessed)
    if bend is not None: cents=cents+100*bend
    ph=np.cumsum(f*2**(cents/1200))/sr; k=np.arange(n*X)/X; ph=np.interp(k,np.arange(n),ph); A=np.interp(k,np.arange(n),a)
    x=np.sin(2*np.pi*ph)*(.25+1.05*A); soft=.13
    flow=soft*np.logaddexp(0,(x-.16)/soft)+.42*soft*np.logaddexp(0,(-x-.30)/soft)+.05
    y=np.diff(np.sqrt(np.minimum(flow,1.4)+.02),prepend=0)*hi/(2*np.pi*f)*A**1.1
    y[0]=0; y=ss.resample_poly(y,1,X)[:n]
    air=np.random.default_rng(seed+50).normal(0,1,n); air=ss.sosfilt(ss.butter(2,[1200,7000],'band',fs=sr,output='sos'),air); y+=air*a*.012*(1+.8*np.maximum(0,np.sin(2*np.pi*np.cumsum(np.full(n,f))/sr)))
    return y
def peak(y,f,dB,q): A=10**(dB/40); w=2*np.pi*f/sr; al=np.sin(w)/(2*q); c=np.cos(w); return ss.lfilter([1+al*A,-2*c,1-al*A],[1+al/A,-2*c,1-al/A],y)
def body(y):                                         # a thin tin and plastic box, 35 cm long (resonances guessed)
    y=ss.sosfilt(ss.butter(1,260,'high',fs=sr,output='sos'),y)
    for f,g,q in ((720,3,1.2),(1650,5,1.6),(2900,4,2),(4700,-4,1.5)): y=peak(y,f,g,q)
    return ss.sosfilt(ss.butter(2,8500,fs=sr,output='sos'),y)
def play(notes,breath,bend=None):
    """All the reeds share one breath, so a chord takes more of it and each reed gets less."""
    n=len(breath); t=np.arange(n)/sr; count=sum(((t>=on)&(t<off)).astype(float) for _,on,off in notes); b=breath/np.maximum(1,count)**.22
    return body(sum(reed(m,b,on,off,bend,i) for i,(m,on,off) in enumerate(notes)))
def curve(secs,pts): t=np.arange(int(secs*sr))/sr; return np.interp(t,*zip(*pts))
def tremble(b,rate=5.2,depth=.12): t=np.arange(len(b))/sr; return np.clip(b*(1+depth*np.sin(2*np.pi*rate*t)*np.clip(b*1.5,0,1)),0,1.1)
def pad(y,s): return np.concatenate([y,np.zeros(int(s*sr))])
def tape(y,seconds=.36,again=.62,wet=.6,tail=4):
    y=pad(y,tail); n=len(y); d=seconds*sr; N=int(d); out=np.zeros(n); line=np.zeros(n); lo=ss.butter(1,2600,fs=sr); hp=ss.butter(1,140,'high',fs=sr); z1=np.zeros(1); z2=np.zeros(1); t=np.arange(n)/sr; wob=22*np.sin(2*np.pi*.8*t)+4*np.sin(2*np.pi*7.3*t); B=N-60
    for i in range(0,n,B):
        j=np.arange(i,min(i+B,n)); p=j-d+wob[j]; v=np.interp(p,np.arange(max(0,i-N-60),i+1),line[max(0,i-N-60):i+1],left=0); v,z1=ss.lfilter(*lo,v,zi=z1); v,z2=ss.lfilter(*hp,v,zi=z2); line[j]=np.tanh(1.3*(y[j]+again*v))/1.3; out[j]=v
    return y+wet*out
def plate(y,secs=3.5,wet=.35,dark=4200):
    n=int(secs*sr); t=np.arange(n)/sr; y=pad(y,secs); r=[]
    for c in (0,1): h=rnd.normal(0,1,n)*np.exp(-6.9*t/secs)*(1-np.exp(-t/.004)); h=ss.sosfilt(ss.butter(1,[180,dark],'band',fs=sr,output='sos'),h); h/=np.sqrt((h**2).sum()); r.append(y+wet*ss.fftconvolve(y,h)[:len(y)])
    return np.stack(r,1)
def ring(y,f,mix=1.): t=np.arange(len(y))/sr; f=np.broadcast_to(f,y.shape); return (1-mix)*y+mix*y*np.sin(2*np.pi*np.cumsum(f)/sr)*1.4
def stack(y,low=2400,high=7500):                     # filter after filter, all taking away bass
    for k in range(4): y=ss.sosfilt(ss.butter(2,low*(.8+.12*k),'high',fs=sr,output='sos'),y)
    return ss.sosfilt(ss.butter(2,high,fs=sr,output='sos'),y)
def save(name,y,fade=.3):
    y=np.stack([y,y],1) if y.ndim==1 else y.copy(); n=int(fade*sr); y[-n:]*=np.linspace(1,0,n)[:,None]; y*=.6/np.abs(y).max(); sf.write(os.path.join(here,name+'.wav'),y,sr,subtype='PCM_24'); print('%-46s %5.1f s'%(name,len(y)/sr))
def phrase(tune,secs,level=.65):
    """Our own tune: (note, start, length). Each note gets its own small push of breath."""
    t=np.arange(int(secs*sr))/sr; b=np.zeros(len(t))
    for m,at,l in tune: u=(t-at)/l; b=np.maximum(b,np.where((u>=0)&(u<1.02),level*(.55+.45*np.sin(np.pi*np.clip(u,0,1))**.7),0))
    b=ss.sosfiltfilt(ss.butter(1,14,fs=sr,output='sos'),b); return play([(m,at,at+l) for m,at,l in tune],tremble(b))
DUB=[(69,0,.42),(72,.5,.3),(74,.9,.85),(72,2.0,.3),(69,2.4,.3),(67,2.8,1.1),(64,4.6,.4),(67,5.1,.3),(69,5.5,1.7)]
VEIL=[(81,.3,2.6),(84,3.1,1.5),(83,4.7,3.0),(79,8.0,2.2),(81,10.3,4.0)]
if __name__=='__main__':
    save('1 One note, the wheel up and down',play([(72,.1,7.5)],tremble(curve(8,[(0,0),(.1,.02),(3.8,1),(4.4,1),(7.4,0)]),depth=.05)))
    save('2 A tune, soprano',phrase(DUB,7.8))
    ch=[(53,.1,3),(60,.1,3),(65,.8,3),(69,1.5,3),(55,3.3,7),(62,3.3,7),(67,3.3,7),(70,4.3,7)]
    save('3 Chords on one breath, alto',play(ch,tremble(curve(7.8,[(0,0),(.4,.6),(2.6,.8),(3.0,0),(3.3,0),(3.8,.5),(5.8,1),(7,.1),(7.2,0)]),4.6)))
    save('4 Key half down, the pitch sags',play([(69,.1,2.6),(76,3,6.4)],tremble(curve(7,[(0,0),(.3,.8),(2.4,.8),(2.6,0),(3,0),(3.3,.9),(6,.8),(6.4,0)])),curve(7,[(0,-1.6),(.3,-1.6),(1.1,0),(2,0),(2.6,-1.2),(3,-1),(3.5,0),(4.6,0),(5.4,-1.8),(6,0),(7,0)])))
    save('5 Tape echo',tape(phrase(DUB,7.4),.375,.66,.7,5),1)
    save('6 Plate',plate(phrase(DUB,7.4),4,.5),1)
    t=np.arange(int(7.4*sr))/sr; save('7 Ring modulator - 30, then 210, then sliding',plate(np.concatenate([ring(phrase(DUB,7.4),30),ring(phrase(DUB,7.4),210,.8),ring(phrase(DUB,7.4),90*2**(t*.5),.85)]),1.5,.15))
    v=phrase(VEIL,14.8,.9); save('8 Bass filtered away',np.vstack([plate(stack(v),4.5,.7)]),1)
    # All together: a low drone put through the ring modulator, the filtered reed above it, tape and plate over both.
    S=26; d=play([(41+12,.2,24),(48+12,3,23),(56,9,16),(55,16,24)],tremble(curve(S,[(0,0),(5,.5),(9,.8),(13,.4),(18,.9),(24,0)]),.35,.3)); tt=np.arange(len(d))/sr; d=ring(d,55+4*np.sin(2*np.pi*.07*tt),.6); w=np.zeros(len(d)); a=int(6*sr); s=stack(v,1900); s*=.5*np.abs(d).max()/np.abs(s).max(); w[a:a+len(s)]=s
    save('9 All together',plate(tape(.6*d+w,.52,.55,.5,3),5,.55,3200),2)
