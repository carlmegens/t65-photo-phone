# Tilts ring.3mf back by 60 degrees and adds two break-away support fins -> ring_tilted.3mf
# Run in this folder: python3 tilt_ring.py (needs numpy); slice with orca-settings/process_ring_tilted.json
import zipfile,re,math,json,os,shutil,sys
import numpy as np
G,ONDER=60,355.65   # onderkant = midden van het stuk zonder kuiltjes
z=zipfile.ZipFile('ring.3mf')
n=max((a for a in z.namelist() if a.endswith('.model')),key=lambda a:len(z.read(a)));t=z.read(n).decode()
V=np.array([[float(x) for x in m] for m in re.findall(r'<vertex x="([^"]+)" y="([^"]+)" z="([^"]+)"',t)])
k=math.radians(ONDER+180);w=math.radians(G)
r=np.array([math.cos(k),math.sin(k),0]);l=np.cross(r,[0,0,1.])         # r = omhoog in ringvlak, l = zijwaarts
# wereld: X=l, Z=omhoog, Y=naar achteren (rug van de ring)
zc,sc=math.cos(w),math.sin(w)
def wereld(P):
    s=P@r;h=P[:,2]                                   # s langs ringvlak, h = dikte (+ = voorkant)
    return np.c_[P@l, s*zc-h*sc, s*sc+h*zc]          # leunt naar +Y; voorkant kijkt naar -Y en omhoog
W=wereld(V);z0=W[:,2].min();W[:,2]-=z0
det=np.linalg.det(np.array([wereld(np.eye(3)[[i]])[0] for i in range(3)]));print('spiegeling?',round(det,3))
assert det>0
def rug(s,h=.2): return np.array([s*zc-h*sc,s*sc+h*zc-z0])   # punt op de rug (Y,Z)
X=[];F=[]
def prisma(pol,x0,x1):                               # convexe veelhoek in YZ
    b=sum(len(a) for a in X);m=len(pol);ar=sum(pol[i][0]*pol[(i+1)%m][1]-pol[(i+1)%m][0]*pol[i][1] for i in range(m))
    if ar<0: pol=pol[::-1]
    X.append(np.array([[x0,*p] for p in pol]+[[x1,*p] for p in pol]))
    for i in range(1,m-1): F.append((b,b+i+1,b+i));F.append((b+m,b+m+i,b+m+i+1))
    for i in range(m):
        j=(i+1)%m;F.append((b+i,b+j,b+m+j));F.append((b+i,b+m+j,b+m+i))
SPL=.45;VIN=29.0;D=1.3
gaten=[(32,72.85),(32,227.05),(32,0),(35,150),(35,330)]
gl=[(R*math.cos(math.radians(a)-k),R*np.dot([math.cos(math.radians(a)),math.sin(math.radians(a)),0],l)) for R,a in gaten]
for sg in (-1,1):
    x=sg*VIN;a,b=rug(-26,.2-SPL),rug(27,.2-SPL)
    onder=np.array([a[0]-a[1]/math.tan(w),0]) 
    prisma([np.array([a[0]+1,0]),np.array([b[0]+16,0]),np.array([b[0]+3,b[1]]),b,a],x-D/2,x+D/2)
    prisma([np.array([a[0]-0.5,0]),np.array([b[0]+16,0]),np.array([b[0]+16,.4]),np.array([a[0]-0.5,.4])],x-6,x+6)
    for s in np.arange(-24,26.1,5):
        if min(math.hypot(s-gs,x-gx) for gs,gx in gl)<3.4: print('tand overgeslagen',s,x);continue
        prisma([rug(s-.5,.2-SPL-.3),rug(s+.5,.2-SPL-.3),rug(s+.5,.45),rug(s-.5,.45)],x-.5,x+.5)
E=np.vstack(X);A=np.vstack([W,E]);mid=(A.min(0)+A.max(0))/2;sch=np.array([117.5-mid[0],117.5-mid[1],0]);W=W+sch;E=E+sch
nv=len(W);it=iter(W)
s=re.sub(r'<vertex [^>]*/>',lambda m:'<vertex x="%.5f" y="%.5f" z="%.5f"/>'%tuple(next(it)),t)
s=s.replace('</vertices>',''.join('<vertex x="%.5f" y="%.5f" z="%.5f"/>'%tuple(p) for p in E)+'</vertices>',1)
s=s.replace('</triangles>',''.join('<triangle v1="%d" v2="%d" v3="%d"/>'%tuple(nv+i for i in f) for f in F)+'</triangles>',1)
print('hoogte',W[:,2].max().round(1),'voet',np.ptp(E[:,0]).round(),np.ptp(E[:,1]).round())
def vol(P,F):
    a,b,c=(P[[f[i] for f in F]] for i in range(3));return (np.einsum('ij,ij->i',a,np.cross(b,c)).sum()/6)
print('volume vinnen',vol(E,F).round())
o=zipfile.ZipFile('ring_tilted.3mf','w',zipfile.ZIP_DEFLATED)
for a in z.namelist():
    if 'layer_heights_profile' not in a: o.writestr(a,s if a==n else z.read(a))
o.close()
