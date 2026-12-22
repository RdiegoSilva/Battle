import numpy as np
from PIL import Image
r=np.random.default_rng(7); W,H=512,256
y,x=np.mgrid[0:H,0:W].astype(float)
def noise(sx,sy):
    g=r.random((H//sy+2,W//sx+2))
    return np.array(Image.fromarray((g*255).astype(np.uint8)).resize(((W//sx+2)*sx,(H//sy+2)*sy),3))[:H,:W]/255
def mix(a,b,t): t=np.clip(t,0,1)[...,None]; return a*(1-t)+np.array(b,float)*t
img=np.zeros((H,W,3))+(28,34,82)
for p,c in ((0,(28,34,82)),(60,(100,60,120)),(120,(220,100,90)),(165,(255,190,110))):
    img=mix(img,c,(y-p+55)/55)
d=np.hypot(x-340,y-140)
img=mix(img,(255,220,150),np.exp(-d/45)*.8); img=mix(img,(255,250,220),(22-d))
img=mix(img,(255,255,255),((r.random((H,W))>.997)&(y<70))*(1-y/70))
fr=lambda: sum(noise(s,s)/k for s,k in ((64,1),(24,2),(8,5),(3,12)))/1.78
for base,amp,col in ((140,90,(120,80,125)),(170,80,(72,52,95)),(200,60,(36,34,62))):
    ridge=base-(fr()[100]-.4)*amp
    r.random(5)
    m=y-ridge[None,:]
    tex=(noise(6,14)-.5)*26
    img=np.where((m>0)[...,None], mix(np.zeros_like(img)+col,(200,130,120),(170-y)/90*.3+.15*(m<3))+tex[...,None], img)
# lago com reflexo
L=206
ref=img[np.clip(2*L-y.astype(int),0,H-1), np.clip((x+np.sin(y*1.7)*3).astype(int),0,W-1)]
w=mix(ref*.65,(20,40,75),(y-L)/70+(noise(20,2)-.5)*.6)
img=np.where((y>=L)[...,None],w,img)
# pinheiros nas margens
for cx in list(range(0,120,11))+list(range(400,512,11)):
    h=r.integers(28,62); b=236+r.integers(0,18)
    m=(y<b)&(y>b-h)&(np.abs(x-cx)<(y-(b-h))*.22+(y%7)*.7)
    img[m]=(14,22,32)
img[y>244+noise(16,16)*8]=(12,18,26)
img=np.clip(img+(r.random((H,W))-.5)[...,None]*6,0,255).astype(np.uint8)
Image.fromarray(img).save('/home/claude/fundo.png')
def header(name,a):
    v=a[...,0].astype(np.uint32)|(a[...,1].astype(np.uint32)<<8)|(a[...,2].astype(np.uint32)<<16)|(a[...,3].astype(np.uint32)<<24)
    return "static u32 %s[%d] __attribute__((aligned(128))) = {%s};\n"%(name,v.size,",".join(map(hex,v.ravel().tolist())))
rgba=np.dstack([img,np.full((H,W),128,np.uint8)])
W,H=256,64
y,x=np.mgrid[0:H,0:W].astype(float)
n=sum(noise(sx,sy)/k for sx,sy,k in ((64,16,1),(32,8,2),(8,4,5)))/1.7
n=n*np.clip(x/40,0,1)*np.clip((255-x)/40,0,1)*np.sin(np.pi*y/63)
a=(np.clip((n-.32)*2.4,0,1)*100).astype(np.uint8)
nuv=np.dstack([np.full((H,W),255),np.full((H,W),205),np.full((H,W),190),a]).astype(np.uint8)
open('fundo.h','w').write(header('fundo_pix',rgba)+header('nuvem_pix',nuv))
