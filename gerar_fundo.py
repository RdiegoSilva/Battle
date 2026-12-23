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
# ilhas flutuantes ao longe
for cx,cy,rx in ((92,62,30),(455,46,22),(205,34,13)):
    dx=(x-cx)/rx
    fundo_ilha=(np.abs(dx)<1)&(y>=cy)&(y<cy+rx*.8*(1-np.abs(dx)**1.3)*(.75+noise(5,9)*.6))
    img[fundo_ilha]=img[fundo_ilha]*.62+np.array((76,54,100))*.38
    topo=(np.abs(dx)<1.05)&(y>=cy-3)&(y<cy+1)
    img[topo]=img[topo]*.7+np.array((122,128,112))*.3
    for px in (cx-rx*.45,cx+rx*.3):
        arv=(y<cy-2)&(y>cy-14)&(np.abs(x-px)<(y-(cy-14))*.32)
        img[arv]=img[arv]*.5+np.array((62,66,92))*.5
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
Image.fromarray(img).save('fundo.png')
def header(name,a):
    v=a[...,0].astype(np.uint32)|(a[...,1].astype(np.uint32)<<8)|(a[...,2].astype(np.uint32)<<16)|(a[...,3].astype(np.uint32)<<24)
    return "static u32 %s[%d] __attribute__((aligned(128))) = {%s};\n"%(name,v.size,",".join(map(hex,v.ravel().tolist())))
rgba=np.dstack([img,np.full((H,W),128,np.uint8)])
# ---------- faroeste: por do sol no deserto ----------
img=np.zeros((H,W,3))+(62,52,112)
for p,c in ((20,(112,70,135)),(70,(205,88,112)),(120,(250,135,80)),(165,(255,205,115))):
    img=mix(img,c,(y-p+50)/50)
d=np.hypot((x-245)*1.25,(y-128)*1.75)
img=mix(img,(255,205,120),np.exp(-d/55)*.75); img=mix(img,(255,246,205),(40-d)/2)
faixa=noise(64,6)*.65+noise(16,3)*.35
img=mix(img,(255,160,120),np.clip((faixa-.55)*4,0,1)*np.clip((120-y)/60,0,1)*.8)
img=mix(img,(120,62,112),np.clip((noise(48,4)-.6)*4,0,1)*np.clip((90-y)/40,0,1)*.7)
def mesa(cx,topo,meia,base,col,luz):
    global img
    borda=(noise(7,5)-.5)*7
    larg=meia+np.clip(y-topo,0,None)*.22+np.clip(y-(topo+(base-topo)*.65),0,None)*.9+borda
    m=(y>=topo+(noise(9,9)-.5)*3)&(y<base)&(np.abs(x-cx)<larg)
    c=np.zeros((H,W,3))+col
    c=mix(c,luz,np.clip((x-cx)/(meia+1),0,1)*.0+np.clip((cx-x)/(meia+1)+.1,0,1)*.0+((x-cx)*np.sign(245-cx)>larg*.35))
    c=c+(np.sin(y*.75+noise(20,5)*3)*9+(noise(3,18)-.5)*22)[...,None]
    img=np.where(m[...,None],c,img)
for a in ((60,112,26),(150,128,12),(330,120,30),(372,138,9),(470,104,34)):
    mesa(a[0],a[1],a[2],200,(150,78,108),(214,118,104))
for a in ((8,130,30),(418,146,18),(520,134,28)):
    mesa(a[0],a[1],a[2],200,(112,52,66),(186,92,66))
# chao em perspectiva
L=198
t=np.clip((y-L)/(H-L),0,1)
chao=mix(np.zeros((H,W,3))+(214,142,96),(138,84,58),t)
chao=chao+((noise(24,3)-.5)*30+(noise(3,2)-.5)*26)[...,None]
rua=np.abs(x-245-(y-L)*.2)<30+(y-L)*3.2
chao=np.where(rua[...,None],chao*.5+np.array((206,160,118))*.5,chao)
img=np.where((y>=L)[...,None],chao,img)
img=mix(img,(255,190,120),np.clip(1-np.abs(y-L)/7,0,1)*.45)
for i in range(170):
    px,py=r.uniform(0,W),r.uniform(L+5,H-2); s=1+(py-L)/28
    pedra=((x-px)/(s*1.4))**2+((y-py)/(s*.6))**2<1
    img[pedra]=(100,62,54); img[pedra&(y<py-s*.15)]=(232,176,128)
for i in range(45):
    px,py=r.uniform(0,W),r.uniform(L+6,H-2); s=3+(py-L)/9
    for k in range(-3,4):
        folha=(y<=py)&(y>py-s*(1-abs(k)*.15))&(np.abs(x-px-k*(py-y)*.45-k)<.8)
        img[folha]=(150,112,54)
img=np.clip(img+(r.random((H,W))-.5)[...,None]*6,0,255).astype(np.uint8)
Image.fromarray(img).save('faroeste.png')
oeste=np.dstack([img,np.full((H,W),128,np.uint8)])
W,H=256,64
y,x=np.mgrid[0:H,0:W].astype(float)
n=sum(noise(sx,sy)/k for sx,sy,k in ((64,16,1),(32,8,2),(8,4,5)))/1.7
n=n*np.clip(x/40,0,1)*np.clip((255-x)/40,0,1)*np.sin(np.pi*y/63)
a=(np.clip((n-.32)*2.4,0,1)*100).astype(np.uint8)
nuv=np.dstack([np.full((H,W),255),np.full((H,W),205),np.full((H,W),190),a]).astype(np.uint8)
open('fundo.h','w').write(header('fundo_pix',rgba)+header('faroeste_pix',oeste)+header('nuvem_pix',nuv))
