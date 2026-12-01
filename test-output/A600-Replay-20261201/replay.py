import hashlib,json,re,sys,time
from datetime import datetime,timezone
from pathlib import Path
from amigent import machines
from amigent.channel import AmigaChannel, Request
from amigent.errors import AmigaError

E=Path("test-output/A600-Replay-20261201")
P1=E.parent/"A600-Rollback-20261201-vwlk7dfn"
P=P1/"post-reboot"
SCOPES={"persistent":"ENVARC:","active":"ENV:"}
DB_HASH="f9167de6ee7e54d4677a456feb7e22da1e6ac29474a6d17828d6d2edb1442569"
VOODOO="Workbench:Utilities/Voodoo-X/Voodoo-X"
DA="c:DAControl"
MUSIC="SYS:Programs/EaglePlayer/Eagleplayer"
VIDEO="SYS:Programs/MintVID040/PlayVideo"
SSA="SYS:Programs/ClariSSA/PlaySSAAnimation"
ARCS="arj gzip arc lharc lzx rar tar zip zoo compress uuencode dms lhwarp warp zoom".split()
SONGS="cmod med mod s3m smus xm".split()
VIDEOS="avi mjpeg mpeg quicktime ssa".split()
CHILDREN=ARCS+SONGS+VIDEOS
AFFECTED=["archive","adf"]+CHILDREN
UNCHANGED="diskarchive music video imploder powerpacker rnc xpacker adz hdf iso cakewalk cmus dmcs midi cdxl fli anim".split()
OPS=[("archive",None)]+[(s,VOODOO) for s in ARCS+["adf"]]+[("adf",DA)]
OPS += [(s,MUSIC) for s in SONGS]+[(s,SSA if s=="ssa" else VIDEO) for s in VIDEOS]
cli="RAM:DefIconsCLI"
channel=None
stage="baseline"
D=E/stage

def require(cond,message):
    if not cond:
        raise RuntimeError(message)

def sha(raw):
    return hashlib.sha256(raw).hexdigest()

def load(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))

def dump(path,obj):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(obj,indent=2)+"\n",encoding="utf-8")

def event(obj):
    with (E/"commands.jsonl").open("a",encoding="utf-8") as f:
        f.write(json.dumps({"utc":datetime.now(timezone.utc).isoformat(),"stage":stage,**obj})+"\n")

def run(label,command,codes=None,stderr=False):
    errpath=f"RAM:A600P2-{stage}-{label}.err"
    wire=command+(" *>"+errpath if stderr else "")
    event({"phase":"dispatch","label":label,"command":wire})
    start=time.perf_counter()
    try:
        reply=channel.exec(wire,timeout=18)
    except Exception as exc:
        event({"phase":"reply","label":label,"status":"transport/daemon exception","seconds":time.perf_counter()-start,"error":repr(exc)})
        raise
    row={"phase":"reply","label":label,"status":"returned","rc":reply.rc,"seconds":time.perf_counter()-start,"stdout":reply.output}
    event(row)
    D.mkdir(parents=True,exist_ok=True)
    (D/(label+".stdout.txt")).write_bytes(reply.output.encode("latin-1",errors="replace"))
    if stderr:
        err=channel.read_file(errpath)
        (D/(label+".stderr.txt")).write_bytes(err)
        row["stderr"]=err.decode("latin-1")
        event({"phase":"stderr","label":label,"path":errpath,"stderr":row["stderr"]})
        channel.delete(errpath)
    if codes is not None:
        require(reply.rc in codes,f"{label} unexpected rc {reply.rc}: {reply.output}")
    return row

def optional(path):
    try:
        return channel.read_file(path)
    except AmigaError as exc:
        if exc.dos_code==205:
            return None
        raise

def download(path,name):
    raw=channel.read_file(path)
    (D/name).write_bytes(raw)
    return raw

def identity(save=False):
    global channel
    entry=machines.find("A600")
    require(entry and entry["name"]=="A600" and entry["host"]=="192.168.11.195","Saved profile mismatch")
    channel=AmigaChannel(entry["id"],timeout=12)
    channel.connect()
    system,vols=channel.sysinfo(),channel.volumes()
    require(system["cpu"]=="68040" and system["kickstart"]=="47.111","A600 CPU/Kickstart mismatch")
    require({"workbench","work","games","pidisk"}.issubset({x["name"].rstrip(":").casefold() for x in vols}),"A600 volumes mismatch")
    require("WORKBENCH" in system["ports"] and "DEFICONS" in system["ports"],"Workbench/DefIcons ports absent")
    if save:
        dump(D/"identity.json",{"profile":entry["name"],"id":entry["id"],"host":entry["host"],"protocol":channel.protocol,"daemon":channel.banner,"tls":hasattr(channel._sock,"version"),"system":system,"volumes":vols})
        for ver in ["","dos.library","workbench.library","icon.library","C:DefIcons","C:amigentd"]:
            run("version-"+(ver.replace(":","-") or "os"),"Version "+ver,{0})
        run("assigns","Assign",{0})
        startup=download("S:Startup-Sequence","Startup-Sequence")
        require(re.search(rb"(?im)^\s*MakeLink RAM:ENV to ENVARC: FORCE\s*$",startup),"Startup external hardlink missing")
        require(re.search(rb"(?im)^\s*Assign ENV: RAM:ENV\s*$",startup),"Expected ENV startup assignment missing")

def iconpath(scope,kind):
    return SCOPES[scope]+"Sys/def_"+kind+".info"

def info(kind,label=None):
    result=run(label or "info-"+kind,cli+" INFO TYPE="+kind,{0})
    parts=re.findall(r"(?m)^(ACTIVE|PERSISTENT) \([^\n]*\) - ([^\n]+)\n\s+Source type:\s+(\S+).*?\n\s+Default Tool:\s+([^\n]+)",result["stdout"],re.S)
    require(len(parts)==2,f"Could not parse INFO for {kind}")
    return {scope.lower():{"mode":mode.strip(),"source":source,"tool":tool.strip()} for scope,mode,source,tool in parts}

def inventory(count,warnings,full=False):
    checks=[("list-icons","LIST ICONS",0),("check-verbose","CHECK VERBOSE",5)]
    if full:
        checks += [("list-verbose","LIST VERBOSE",0),("list-inherited","LIST INHERITED",0),("export","EXPORT INI",0)]
    results={label:run(label,cli+" "+cmd,{rc},stderr=True)["stdout"] for label,cmd,rc in checks}
    check=results["check-verbose"]
    for name,n in {"Types checked":124,"Direct icons":count,"Errors":0,"Warnings":warnings,"Unverified":1}.items():
        require(re.search(rf"(?m)^\s*{name}:\s*{n}\s*$",check),f"CHECK {name} expected {n}")
    expected={"project","diskarchive","install","anim"}|({"archive"} if warnings==5 else set())
    actual=set(re.findall(r"(?m)^\s*WARNING: TYPE=(\S+)",check))
    require(actual==expected,f"CHECK warning types differed: {actual}")
    require("System:Prefs/Pointer" in check,"Known unverified tool absent")
    return results

def database():
    result={scope:sha(download(prefix+"DefIcons.prefs",scope+"-DefIcons.prefs")) for scope,prefix in SCOPES.items()}
    dump(D/"database.json",result)
    require(all(s==DB_HASH for s in result.values()),"Recognition database hash mismatch")

def backup_integrity():
    root="Workbench:Prefs/DefIconsCLI-A600-20261127-9B61/"
    expected={root+f.name:sha(f.read_bytes()) for f in (P1/"original-backup").iterdir() if f.is_file()}
    require(len(expected)==5,"Missing Phase 1 original backup evidence")
    moves=load(P1/"recovery-moves.json")
    for entry in load(P1/"backup-manifest.json"):
        expected[entry["backup"]]=entry["sha256"]
        scope=entry["scope"]
        name=entry["relative_name"]
        if any(name.casefold()==f"def_{typ}.info" for typ in moves[scope]):
            root=entry["backup"].split("/"+scope+"/")[0]
            expected[f"{root}/recovery/{scope}/{name}"]=entry["sha256"]
    require(len(expected)==115,f"Unexpected backup manifest length {len(expected)}")
    results={}
    targets=list(expected)
    for i in range(0,len(targets),12):
        group=targets[i:i+12]
        for path,result in zip(group,channel.pipeline([Request.read_file(path) for path in group])):
            results[path]=sha(result) if isinstance(result,bytes) else repr(result)
        dump(D/"backup-integrity.json",results)
    require(expected==results,"One or more Phase 1 backup readbacks differed")

def snapshot(label):
    result={scope:{key:channel.list_dir(prefix+key) for key in ["","Sys"]} for scope,prefix in SCOPES.items()}
    dump(D/(label+"-listings.json"),result)
    return result

def baseline():
    identity(save=True)
    require((E/"host-return-codes.txt").read_text().split()==["build=0","test=0"],"Host checks must pass")
    host=Path("build/DefIconsCLI").read_bytes()
    present=optional(cli)
    if present is not None:
        (D/"prior-RAM-DefIconsCLI").write_bytes(present)
        require(host==present,"RAM:DefIconsCLI already exists with different bytes")
    else:
        channel.write_file(cli,host)
    remote=download(cli,"DefIconsCLI-readback")
    require(host==remote,"Transferred executable differs")
    dump(D/"binary.json",{"bytes":len(host),"sha256":sha(host),"readback_sha256":sha(remote)})
    run("version-executable","Version "+cli+" FILE",{0})
    snapshot("initial")
    database()
    records=inventory(27,4,True)
    for label,old_name in {"list-verbose":"list-verbose.txt","list-icons":"list-icons.txt","list-inherited":"list-inherited.txt","check-verbose":"check-verbose.txt","export":"export.ini"}.items():
        require(records[label].splitlines()==(P/old_name).read_text(encoding="latin-1").splitlines(),f"{label} differs from Phase 1")
    for typ in AFFECTED+UNCHANGED:
        info(typ)
        phase1_file=P/f"info-{typ}.txt"
        if phase1_file.exists():
            actual=(D/f"info-{typ}.stdout.txt").read_text(encoding="latin-1")
            require(actual.splitlines()==phase1_file.read_text(encoding="latin-1").splitlines(),f"INFO {typ} differs from Phase 1")
        if typ in CHILDREN:
            for scope in SCOPES:
                require(optional(iconpath(scope,typ)) is None,f"Unexpected direct {scope} {typ}")
        if typ in ["archive","adf"]:
            for scope in SCOPES:
                name=f"def_{typ}-{scope}.info"
                require(download(iconpath(scope,typ),name)==(P/name).read_bytes(),f"{name} differs from Phase 1")
    tools={path:channel.stat(path) for path in [VOODOO,DA,MUSIC,VIDEO,SSA]}
    dump(D/"tools.json",tools)
    require(all(x["type"].casefold()=="file" for x in tools.values()),"One or more launcher paths are not files")
    backup_integrity()
    snap=snapshot("verified")
    old_p=load(P1/"post-reboot-final-listings.json")["persistent"]
    for name in ["","Sys"]:
        old=old_p.get(name,old_p.get(name.lower()))
        prior={k:(v["type"].casefold(),str(v["size"]),v["protection"],v["date"]) for k,v in old.items()}
        now={v["name"].casefold():(v["type"].casefold(),str(v["size"]),v["protection"],v["datestamp"]) for v in snap["persistent"][name]}
        dump(D/("phase1-comparison-"+(name or "root")+".json"),{"prior":prior,"current":now})
        require(prior==now,f"Persistent listing {name or 'root'} differs from Phase 1")
    hashes={}
    for entry in snap["persistent"]["Sys"]:
        name=entry["name"]
        if entry["type"].casefold()=="file":
            hashes[name.casefold()]=sha(download("ENVARC:Sys/"+name,"baseline-"+name))
    dump(D/"persistent-hashes.json",hashes)
    dump(D/"pass.json",{"result":"PASS","types":124,"direct":27,"errors":0,"warnings":4,"unverified":1,"backups":115})
    print("Phase 1 baseline confirmed, including 115 backup/recovery files",flush=True)

if __name__=="__main__" and sys.argv[1:]==["baseline"]:
    try:
        baseline()
    except Exception as exc:
        event({"phase":"exception","error":repr(exc)})
        raise
    finally:
        if channel:
            channel.close()

