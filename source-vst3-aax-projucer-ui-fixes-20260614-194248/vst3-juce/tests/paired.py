"""Paired ABBA/BAAB runs on identical artifacts. Never install or load live instances."""
import sys, statistics, subprocess, math, random
probe,old,new=sys.argv[1:4]
signatures=set()
def run(label):
    metrics=[]
    out=subprocess.check_output([probe,old if label=='old' else new,label],text=True,timeout=45)
    for line in out.splitlines():
        items=line.split()
        if line.startswith("audio "):
            signatures.add(tuple(items[1:4]))
        if line.startswith("timing "):
            metrics.extend(map(float,items[2:5]))
    assert len(metrics)==6 and len(signatures)==1
    return metrics
keys=("wall1","cpu1","rss1","wall4","cpu4","rss4")
for label in ("old","new"):run(label)
print("audio and latency",signatures)
pairs=[]
for i in range(20):
    order=("old","new","new","old") if i%2==0 else ("new","old","old","new")
    group={"old":[],"new":[]}
    for label in order:
        m=run(label)
        print(i,label,*m,flush=True)
        group[label].append(m)
    pairs.append([[statistics.mean(col) for col in zip(*group[label])] for label in ("old","new")])
rng=random.Random(5035)
for k,name in enumerate(keys):
    oldm,newm=(statistics.median(p[j][k] for p in pairs) for j in (0,1))
    ratios=[p[1][k]/p[0][k] for p in pairs]
    boot=sorted(statistics.median(rng.choices(ratios,k=len(pairs))) for _ in range(10000))
    print(name,"median",oldm,newm,"paired ratio",round(statistics.median(ratios),5),
          "95% bootstrap",round(boot[249],5),round(boot[9749],5),"higher",sum(r>1 for r in ratios),"/",len(ratios))
