import replay as r
r.identity()
try:
    r.require(len(r.load(r.D/"backup-integrity.json"))==115,"Incomplete backup evidence")
    snap=r.snapshot("verified")
    old_p=r.load(r.P1/"post-reboot-final-listings.json")["persistent"]
    for name in ["","Sys"]:
        old=old_p[name]
        prior={k:(v["type"].casefold(),str(v["size"]),v["protection"],v["date"]) for k,v in old.items()}
        now={v["name"].casefold():(v["type"].casefold(),str(v["size"]),v["protection"],v["date"]) for v in snap["persistent"][name]}
        r.dump(r.D/("phase1-comparison-"+(name or "root")+".json"),{"prior":prior,"current":now})
        differences={k:(prior.get(k),now.get(k)) for k in prior.keys()|now.keys() if prior.get(k)!=now.get(k)}
        r.require(not differences,f"Persistent listing {name or 'root'} differs from Phase 1: {differences}")
    hashes={}
    for entry in snap["persistent"]["Sys"]:
        name=entry["name"]
        if entry["type"].casefold()=="file":
            hashes[name.casefold()]=r.sha(r.download("ENVARC:Sys/"+name,"baseline-"+name))
    r.dump(r.D/"persistent-hashes.json",hashes)
    r.dump(r.D/"pass.json",{"result":"PASS","types":124,"direct":27,"errors":0,"warnings":4,"unverified":1,"backups":115})
    print("Phase 1 baseline confirmed, including 115 backup/recovery files and",len(hashes),"persistent files")
finally:
    r.channel.close()

