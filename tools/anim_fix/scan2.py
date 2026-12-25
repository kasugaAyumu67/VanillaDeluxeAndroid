# Penetración real: profundidad de los vértices del brazo/mano bajo la superficie del torso
# (normal del vértice del torso más cercano). Se cuenta solo si supera TH unidades.
import json, numpy as np, sys
from scipy.spatial import cKDTree
M='/mnt/user-data/uploads/generar_mod_assets/mod_assets/'
A=json.load(open(M+'mvl_mario.json'))['anims']
TH=float(sys.argv[1]) if len(sys.argv)>1 else 0.35
def load(mesh):
    mm=json.load(open(M+mesh)); F=np.array([t for s in mm['subs'] for t in s])
    return np.array(mm['v']),np.array(mm['w']),np.array(mm['i']),mm['bones'],F
SETS={'mmim':load('mmim_large.json'),'mmim_small':load('mmim_small.json')}
def tools(g):
    V,W,I,B,F=SETS[g]
    def grp(b,th=0.6): bi=B.index(b); return np.array([k for k in range(len(V)) if any(I[k][j]==bi and W[k][j]>th for j in range(4))])
    tor=grp('spin',0.5)
    tormask=np.zeros(len(V),bool); tormask[tor]=True
    TF=F[tormask[F].all(1)]
    def skin(fr):
        Ms=np.stack([np.vstack([np.array(fr[b]).reshape(3,4),[0,0,0,1]]) if b in fr else np.eye(4) for b in B])
        P=np.c_[V,np.ones(len(V))]
        out=np.zeros((len(V),4))
        for j in range(4):
            out+=W[:,j:j+1]*np.einsum('nij,nj->ni',Ms[I[:,j].astype(int)],P)
        return out[:,:3]
    def normals(P):
        n=np.zeros_like(P)
        a,b,c=P[TF[:,0]],P[TF[:,1]],P[TF[:,2]]
        fn=np.cross(b-a,c-a)
        for k in range(3): np.add.at(n,TF[:,k],fn)
        return n/ (np.linalg.norm(n,axis=1,keepdims=True)+1e-9)
    # orientación: hacia fuera desde el centro en reposo
    Nr=normals(V); cen=V[tor].mean(0)
    sign=1 if np.mean(np.sum(Nr[tor]*(V[tor]-cen),1))>0 else -1
    def depth(fr,idx):
        P=skin(fr); N=normals(P)*sign
        tree=cKDTree(P[tor]); d,k=tree.query(P[idx])
        q=P[tor][k]; n=N[tor][k]
        return np.maximum(0,-np.sum((P[idx]-q)*n,1)), P
    return grp,depth,skin
if __name__=='__main__':
    for g in SETS:
        grp,depth,_=tools(g)
        for name,c in A[g].items():
            if not isinstance(c,list) or not c or 'spin' not in c[0] or 'inshell' in name: continue
            r={}
            for side in 'lr':
                h=np.r_[grp('wrist_%s1'%side),grp('arm_%s2'%side)]
                dd=[depth(fr,h)[0].max() for fr in c]
                if max(dd)>TH: r[side]=(round(max(dd),2),sum(1 for x in dd if x>TH),len(c))
            if r: print(g,name[-42:],r)
