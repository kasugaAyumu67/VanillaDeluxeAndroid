import glob,re,statistics,sys
for f in sorted(glob.glob('/tmp/pop/*.log')):
    rows=[]
    for l in open(f):
        if l.startswith('POP '):
            p=l.split(); rows.append((int(p[1]),float(p[2]),p[3],' '.join(p[4:-1]),p[-1]))
    hits=[]
    for k in range(1,len(rows)):
        fr,d,b,st,ms=rows[k]
        if rows[k-1][3]!=st or rows[k-1][4]!=ms:
            win=[r[1] for r in rows[max(0,k-6):k-1]+rows[k+1:k+6]]
            med=statistics.median(win) if win else 0
            if d>12 and d>2.5*max(med,2):
                hits.append(f"{fr}:{rows[k-1][3]}->{st} {d}°({b}) med {med}")
    print(f.split('/')[-1], len(rows), 'saltos:', len(hits)); [print('   ',h) for h in hits[:12]]
