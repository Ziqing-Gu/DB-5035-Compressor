"""Run in a dedicated fixture root only. No DAW, live discovery or user plug-ins."""
from pathlib import Path
import os,sys,time,tempfile,subprocess,math,statistics
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"scripts"))
import db5035_agent as api
probe,old,new=sys.argv[1:4]
assert Path(os.environ["DB5035_AGENT_DIR"]).is_absolute()
def launch(module, mode):
    return subprocess.Popen([probe,module,mode],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
def read(p,cmd):
    p.stdin.write(cmd+"\n")
    p.stdin.flush()
    answer=p.stdout.readline().strip()
    assert answer,(cmd,p.poll())
    return answer.split()
def live():
    p=launch(new,"live")
    try:
        for line in p.stdout:
            if line.strip()=="ready": break
        else: raise RuntimeError("host not ready")
        def listing():
            return [item["instance"] for item in api.execute(["list"])["instances"]]
        ids=listing()
        assert len(ids)==1,ids
        uid=ids[0]
        def call(op,*args,status="ok"):
            msg=api.execute([op,uid,*map(str,args)])
            assert msg["status"]==status,(op,msg.get("status"))
            return msg
        def compare(capture,state):
            raw=read(p,"read")
            assert raw[0]=="frame"
            s,n,g,r,t,step,rate,k=map(int,raw[1:9])
            assert s==state and n==128 and k==3 and t==22*256 and step==256 and rate==48000,raw[:9]
            ref=call("read",capture,22)
            assert (g,r)==(ref["generation"],ref["revision"])
            rows=sum([call("read",capture,i)["rows"] for i in range(22,150,32)],[])
            assert len(rows)==128 and rows[0][0]==t
            for c in range(3):
                idx=9+c*(n+3)
                assert list(map(int,raw[idx:idx+3]))==[c+1,2 if c!=2 else 1,-1]
                values=list(map(float,raw[idx+3:idx+3+n]))
                assert all(math.isclose(v,row[6+c],abs_tol=1e-5) for v,row in zip(values,rows))
            return g,r
        assert read(p,"read")[1:3]==["0","0"]
        cap=call("capture",4000,status="armed")["capture"]
        assert read(p,"read")[1:3]==["0","0"]
        assert read(p,"feed")==["done"]
        a=compare(cap,1)
        call("freeze",cap)
        b=compare(cap,2)
        assert b[0]==a[0] and b[1]>a[1]
        call("release",cap,status="released")
        assert read(p,"read")[1:3]==["0","0"]
        cap=call("capture",4000,status="armed")["capture"]
        read(p,"feed")
        assert compare(cap,1)[0]!=b[0]
        read(p,"off")
        assert read(p,"read")[1:5]==["0"]*4 and not listing()
        read(p,"on")
        assert read(p,"read")[1:5]==["0"]*4 and len(listing())==1 and uid not in listing()
        assert read(p,"quit")==["detached"] and p.wait(timeout=12)==0
        print("PASS QI measured/frozen 384 points each, two instances, empty/release/revoke/new session, retained reference")
    finally:
        if p.poll() is None:p.communicate("quit\n",timeout=10)

def benchmark():
    timings={}
    signatures=set()
    for order in ["old","new","new","old"]*2:
        out=subprocess.check_output([probe,old if order=="old" else new,order],text=True,timeout=120)
        for line in out.splitlines():
            parts=line.split()
            if line.startswith("audio "):
                signatures.add(tuple(parts[1:4]))
                timings.setdefault((order,"warmup"),[]).append(int(parts[-1]))
            if line.startswith("timing "):
                for k,i in (("seconds",2),("cpu",3),("rss",4)):
                    timings.setdefault((order,k+parts[1]),[]).append(float(parts[i]))
    assert len(signatures)==1,signatures
    print("PASS identical sample checksum, latency:",signatures)
    for key in ["seconds1","cpu1","rss1","seconds4","cpu4","rss4"]:
        pair=[statistics.median(timings[(ver,key)]) for ver in ("old","new")]
        print(key,"median old/new",pair,"ratio",round(pair[1]/max(pair[0],1e-9),4))
with tempfile.TemporaryDirectory(dir=os.environ["DB5035_AGENT_DIR"]) as root:
    os.environ["DB5035_AGENT_DIR"]=root
    if "perf" not in sys.argv:live()
    if "live" not in sys.argv:benchmark()
