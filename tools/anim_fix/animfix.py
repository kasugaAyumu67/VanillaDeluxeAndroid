# Calcula correcciones de brazo (giro desde el hombro) para que mano/antebrazo no se hundan en el torso.
import json, numpy as np, scan2
A=scan2.A
def rot(axis,ang):
    a=axis/np.linalg.norm(axis); x,y,z=a; c,s=np.cos(ang),np.sin(ang); C=1-c
    return np.array([[c+x*x*C,x*y*C-z*s,x*z*C+y*s],[y*x*C+z*s,c+y*y*C,y*z*C-x*s],[z*x*C-y*s,z*y*C+x*s,c+z*z*C]])
AX={'f':np.array([0,0,1.0]),'u':np.array([0,1.0,0]),'s':np.array([1.0,0,0])}
TH={'mmim':0.3,'mmim_small':2.0}
out={}
for g in ('mmim','mmim_small'):
    grp,depth,skin=scan2.tools(g)
    V,W,I,B,F=scan2.SETS[g]
    def Dm(fr,b): return np.vstack([np.array(fr[b]).reshape(3,4),[0,0,0,1]])
    for name,c in A[g].items():
        if not isinstance(c,list) or not c or 'spin' not in c[0] or 'inshell' in name or 'scale_up' in name or 'pea_plant' in name or name.endswith('propellerflail'): continue
        for side in 'lr':
            a1,a2,wr='arm_%s1'%side,'arm_%s2'%side,'wrist_%s1'%side
            h=np.r_[grp(wr),grp(a2)]
            base=[depth(fr,h)[0].max() for fr in c]
            if max(base)<=TH[g]: continue
            av=V[grp(a1,0.3)]; piv0=av[np.argsort(np.abs(av[:,0]))[:6]].mean(0)
            def fixed(fr,ax,sgn,deg):
                Ds=Dm(fr,'spin'); axis=Ds[:3,:3]@AX[ax]; piv=(Dm(fr,a1)@np.append(piv0,1))[:3]
                R=np.eye(4); R[:3,:3]=rot(axis,np.radians(sgn*deg)); R[:3,3]=piv-R[:3,:3]@piv
                f2=dict(fr)
                for b in (a1,a2,wr): f2[b]=list((R@Dm(fr,b))[:3].flatten())
                return f2
            best=None
            for ax in ('f','u','s'):
                for sgn in (1,-1):
                    angs=[]
                    for fi,fr in enumerate(c):
                        if base[fi]<=TH[g]: angs.append(0.0); continue
                        d=0.0; bestd=(base[fi],0.0)
                        while d<30:
                            dd=depth(fixed(fr,ax,sgn,d),h)[0].max()
                            if dd<bestd[0]: bestd=(dd,d)
                            if dd<=TH[g]: break
                            d+=2.0
                        angs.append(d if d<30 else bestd[1])
                    sc=max(angs)+0.1*sum(angs)/len(angs)
                    if best is None or sc<best[0]: best=(sc,ax,sgn,angs)
            sc,ax,sgn,angs=best
            n=len(c)
            # suavizado: rampa de 6 fotogramas alrededor de cada pico (con vuelta si el clip es cíclico)
            sm=[max(angs[j%n]*max(0,1-abs(j-i)/6) for j in range(i-6,i+7)) for i in range(n)]
            sm=[round(x+1.5,1) if x>0 else 0 for x in sm]
            out.setdefault(name,{})[side]={'axis':ax,'sign':sgn,'ang':sm,'piv':[round(float(x),4) for x in piv0]}
            print(g,name[-40:],side,ax,sgn,'max',max(sm),)
json.dump(out,open('anim_fixes.json','w'))
