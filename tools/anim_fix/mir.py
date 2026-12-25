import json, numpy as np
from scipy.spatial import Delaunay
M='/mnt/user-data/uploads/generar_mod_assets/mod_assets/'
mm=json.load(open(M+'mmim_large.json'))
c=json.load(open(M+'mvl_mario.json'))['anims']['mmim']['mmim:propellerflail']
V=np.array(mm['v']); W=np.array(mm['w']); I=np.array(mm['i']); B=mm['bones']
def grp(b,th=0.6): bi=B.index(b); return [k for k in range(len(V)) if any(I[k][j]==bi and W[k][j]>th for j in range(4))]
tor=grp('spin')
def Dm(fr,b): return np.vstack([np.array(fr[b]).reshape(3,4),[0,0,0,1]])
def skin(fr,idx,over={}):
    out=[]
    for k in idx:
        p=np.append(V[k],1); acc=np.zeros(4)
        for j in range(4):
            if W[k][j]>0:
                b=B[int(I[k][j])]; acc+=W[k][j]*(over.get(b,Dm(fr,b))@p)
        out.append(acc[:3])
    return np.array(out)
Mir=np.diag([-1.0,1,1,1])
N=len(c); hl=grp('wrist_l1')+grp('arm_l2'); hr=grp('wrist_r1')+grp('arm_r2')
for shift in (0, N//2):
    tot=[];totr=[]
    for f in range(N):
        g=(f+shift)%N
        over={}
        for bl,br in (('arm_l1','arm_r1'),('arm_l2','arm_r2'),('wrist_l1','wrist_r1')):
            over[bl]=Dm(c[f],'spin')@Mir@np.linalg.inv(Dm(c[g],'spin'))@Dm(c[g],br)@Mir
        T=Delaunay(skin(c[f],tor))
        tot.append(int((T.find_simplex(skin(c[f],hl,over))>=0).sum()))
        totr.append(int((T.find_simplex(skin(c[f],hr))>=0).sum()))
    print('shift',shift,'L',tot,'\n   R',totr)
# continuidad del hombro: distancia entre hombro del torso y brazo nuevo
def rot(axis,ang):
    a=axis/np.linalg.norm(axis); x,y,z=a; c_,s=np.cos(ang),np.sin(ang); C=1-c_
    return np.array([[c_+x*x*C,x*y*C-z*s,x*z*C+y*s],[y*x*C+z*s,c_+y*y*C,y*z*C-x*s],[z*x*C-y*s,z*y*C+x*s,c_+z*z*C]])
av=V[grp('arm_r1',0.3)]; pivot_rest=av[np.argsort(np.abs(av[:,0]))[:6]].mean(0)
def rfix(f,deg):
    Ds=Dm(c[f],'spin'); ax=Ds[:3,:3]@np.array([0,0,1.0]); piv=(Dm(c[f],'arm_r1')@np.append(pivot_rest,1))[:3]
    R=np.eye(4); R[:3,:3]=rot(ax,np.radians(-deg)); R[:3,3]=piv-R[:3,:3]@piv
    return {b:R@Dm(c[f],b) for b in ('arm_r1','arm_r2','wrist_r1')}
# ángulo mínimo por fotograma, con rampa suave
need=[]
for f in range(N):
    T=Delaunay(skin(c[f],tor)); d=0
    while (T.find_simplex(skin(c[f],hr,rfix(f,d)))>=0).sum() and d<40: d+=1
    need.append(d)
sm=[max([need[j]*(1-abs(j-i)/6) for j in range(max(0,i-5),min(N,i+6))]) for i in range(N)]
sm=[round(x+2 if x>0 else 0,1) for x in sm]
# también desde el final hacia el principio (bucle)
print('need',need);print('ang',sm)
fixedR=[rfix(f,sm[f]) if sm[f] else {b:Dm(c[f],b) for b in ('arm_r1','arm_r2','wrist_r1')} for f in range(N)]
shift=N//2; bad=[]
for f in range(N):
    g=(f+shift)%N
    over=dict(fixedR[f])
    for bl,br in (('arm_l1','arm_r1'),('arm_l2','arm_r2'),('wrist_l1','wrist_r1')):
        over[bl]=Dm(c[f],'spin')@Mir@np.linalg.inv(Dm(c[g],'spin'))@fixedR[g][br]@Mir
    T=Delaunay(skin(c[f],tor))
    bad.append(int((T.find_simplex(skin(c[f],hl+hr,over))>=0).sum()))
print('final',bad)
json.dump({'ang':sm,'shift':shift},open('flail_fix.json','w'))
