"""Extra isolated native endpoint/Display lifetime check. Arguments: script directory, probe, module."""
import subprocess,sys,os,time,tempfile,pathlib
sys.path.insert(0,sys.argv[1])
import db5035_agent as api
with tempfile.TemporaryDirectory() as folder:
    os.environ['DB5035_AGENT_DIR']=folder
    proc=subprocess.Popen([sys.argv[2],sys.argv[3],"live"],text=True,stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    def cmd(name):
        proc.stdin.write(name+"\n");proc.stdin.flush()
        row=proc.stdout.readline().split()
        assert row
        return row
    try:
        assert proc.stdout.readline().strip()=="ready"
        uid,=api.execute(["list"])["instances"]
        uid=uid["instance"]
        t=time.monotonic()
        capture=api.execute(["capture",uid,"5000"])
        assert capture["status"]=="armed"
        cmd("feed")
        cap=capture["capture"]
        frozen=api.execute(["freeze",uid,cap])
        assert frozen["kind"]=="frozen"
        frame=cmd("read")
        assert frame[1:3]==["2","128"]
        for i in range(400):
            assert cmd("read")==frame
        print("PASS frozen read x400, waiting actual TTL")
        time.sleep(max(0,91-(time.monotonic()-t)))
        row=cmd("read")
        assert row[1:5]==["6","0","0","0"],row[:9]
        assert api.execute(["read",uid,cap])["status"]=="expired"
        print("PASS actual TTL:",round(time.monotonic()-t,2),"s")
        assert api.execute(["capture",uid,"5000"])["status"]=="armed"
        proc.kill()
        proc.wait()
        assert not api.execute(["list"])["instances"]
        print("PASS fixture crash leaves no live discovery")
    finally:
        if proc.poll() is None:proc.communicate("quit\n",timeout=12)
