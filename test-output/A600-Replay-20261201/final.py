import re
import replay as r
import operation as op

def rows(text):
    result={}
    for line in text.splitlines():
        m=re.match(r"^(\S+) \| data=Persistent (Own|Inherited) \| source=(\S+) \| .* \| Default Tool=(.+)$",line)
        if m:
            kind,mode,source,tool=m.groups()
            result[kind.casefold()]={"mode":mode,"source":source.casefold(),"tool":tool}
    r.require(len(result)==124,f"Expected 124 icon records, found {len(result)}")
    return result

def listing(items):
    return {entry["name"].casefold():{k:v for k,v in entry.items() if k!="name"} for entry in items}

def final():
    op.select("final")
    old=r.E/"baseline"
    ops=[r.load(r.E/f"{i:02d}-{typ}"/"result.json") for i,(typ,_) in enumerate(r.OPS,1)]
    r.require(len(ops)==29 and all(o["result"]=="PASS" for o in ops),"Missing verified SAVEs")
    results=r.inventory(53,5,True)
    r.database()
    for label in ["list-verbose","export"]:
        prior=(old/f"{label}.stdout.txt").read_text(encoding="latin-1")
        r.require(results[label]==prior,f"Final {label} has changed")
    parents={m[0].casefold():m[1].casefold() for m in
             re.findall(r"(?m)^\s*(\S+) \(parent: (\(none\)|\S+), generation:",results["list-verbose"])}
    r.require(len(parents)==124,"Could not parse all 124 parent relationships")
    old_rows=rows((old/"list-icons.stdout.txt").read_text(encoding="latin-1"))
    actual=rows(results["list-icons"])
    expected_own={t:v["tool"] for t,v in old_rows.items() if v["mode"]=="Own"}
    expected_own.update({typ:tool or "(not set)" for typ,tool in r.OPS})
    expected={}
    for typ in parents:
        source=typ
        while source not in expected_own:
            source=parents[source]
        expected[typ]={"mode":"Own" if typ==source else "Inherited","source":source,"tool":expected_own[source]}
    deviations={typ:{"expected":expected[typ],"observed":actual.get(typ)} for typ in expected if actual.get(typ)!=expected[typ]}
    r.dump(r.D/"all-124-associations.json",{"expected":expected,"observed":actual,"deviations":deviations})
    r.require(not deviations,"Unexpected final persistent icon resolution: "+str(deviations))
    last={o["type"]:o for o in ops}
    confirmed={}
    for kind in r.AFFECTED:
        confirmed[kind]=op.check_association(kind,last[kind]["tool"])
        for scope in r.SCOPES:
            r.download(r.iconpath(scope,kind),f"{scope}-def_{kind}.info")
            actual_icon=op.inspect(r.D/f"{scope}-def_{kind}.info")
            r.require(actual_icon==last[kind]["readbacks"][scope]["metadata"],f"Final {scope} {kind} differs from post-SAVE")
            confirmed[kind][scope]["metadata"]=actual_icon
    for kind in r.UNCHANGED:
        expect=expected[kind]
        confirmed[kind]=op.check_association(kind,None if expect["tool"]=="(not set)" else expect["tool"],(expect["mode"],))
        r.require(all(v["source"].casefold()==expect["source"] for v in confirmed[kind].values()),
                  f"{kind} final inheritance source changed unexpectedly")
    r.dump(r.D/"affected-and-neighbor-verification.json",confirmed)
    r.backup_integrity()
    retained={}
    for operation in ops:
        kind=operation["type"]
        for label,paths in operation["recovery_paths"].items():
            scope=label.split()[0].lower()
            r.require(scope in r.SCOPES and len(paths)==1,f"Unexpected recovery label: {label}: {paths}")
            path=paths[0]
            raw=r.download(path,f"{operation['number']:02d}-{scope}-original.info")
            before=(r.E/f"{operation['number']:02d}-{kind}"/f"before-{scope}.info").read_bytes()
            matches=raw==before
            children=r.channel.list_dir(path.rsplit("/",1)[0])
            retained[path]={"number":operation["number"],"type":kind,"sha256":r.sha(raw),
                            "matches_pre_operation":matches,"directory_contents":children}
            r.require(matches and {x["name"].casefold() for x in children}=={"original.info"},
                      f"Recovery contents mismatch at {path}")
    r.require(len(retained)==6,"Expected six transaction backups across the three replacements")
    r.dump(r.D/"transaction-backups.json",retained)
    final_snap=r.snapshot("final")
    baseline=r.load(old/"verified-listings.json")
    unaffected={}
    base_hashes=r.load(old/"persistent-hashes.json")
    p_before=listing(baseline["persistent"]["Sys"])
    p_after=listing(final_snap["persistent"]["Sys"])
    allowed_dirs={p.split("/")[-2].casefold() for p in retained if p.startswith("ENVARC:")}
    expected_additions={f"def_{kind}.info" for kind in r.CHILDREN}|allowed_dirs
    differences={"new_persistent":sorted(p_after.keys()-p_before.keys()),
                 "expected_new_persistent":sorted(expected_additions),
                 "removed_persistent":sorted(p_before.keys()-p_after.keys()),
                 "unaffected_metadata_changes":{},
                 "root_configuration_changes":{},
                 "unexpected_active_entries":[]}
    exclusions={"def_archive.info","def_adf.info"}
    for name in p_before.keys()-exclusions:
        if p_before[name]!=p_after.get(name):
            differences["unaffected_metadata_changes"][name]=[p_before[name],p_after.get(name)]
        if name in base_hashes:
            raw=r.download("ENVARC:Sys/"+name,"unaffected-"+name)
            unaffected[name]={"before_sha256":base_hashes[name],"after_sha256":r.sha(raw),"identical":base_hashes[name]==r.sha(raw)}
    b_root=listing(baseline["persistent"][""])
    f_root=listing(final_snap["persistent"][""])
    differences["root_configuration_changes"]={name:[b_root.get(name),f_root.get(name)] for name in b_root.keys()|f_root.keys()
                                             if name!="sys" and b_root.get(name)!=f_root.get(name)}
    b_active=listing(baseline["active"]["Sys"])
    f_active=listing(final_snap["active"]["Sys"])
    active_dirs={p.split("/")[-2].casefold() for p in retained if p.startswith("ENV:")}
    differences["unexpected_active_entries"]=sorted(f_active.keys()-b_active.keys()-p_after.keys()-active_dirs)
    ram=r.channel.list_dir("RAM:")
    r.dump(r.D/"ram-listing.json",ram)
    differences["runner_files_remaining"]=[v["name"] for v in ram if v["name"].casefold().startswith("a600p2-")]
    r.dump(r.D/"unaffected-persistent-hashes.json",unaffected)
    r.dump(r.D/"inventory-comparison.json",differences)
    r.require(set(differences["new_persistent"])==expected_additions and not any(differences[k] for k in
              ["removed_persistent","unaffected_metadata_changes","root_configuration_changes","unexpected_active_entries","runner_files_remaining"]),
              "Unexpected filesystem inventory differences")
    r.require(all(x["identical"] for x in unaffected.values()),"Unrelated persistent bytes changed")
    assigns=r.run("assigns","Assign",{0})["stdout"]
    r.require(assigns==(old/"assigns.stdout.txt").read_text(encoding="latin-1"),"Assignments differ")
    r.require(r.download("S:Startup-Sequence","Startup-Sequence")== (old/"Startup-Sequence").read_bytes(),"Startup-Sequence differs")
    binary=r.download(r.cli,"DefIconsCLI-readback")
    r.require(binary==(old/"DefIconsCLI-readback").read_bytes(),"RAM executable changed")
    r.dump(r.D/"pass.json",{"result":"PASS","types":124,"direct":53,"new":26,"errors":0,"warnings":5,"unverified":1,
          "phase1_backup_files":115,"transaction_backups":6,"unaffected_persistent_sys_files":len(unaffected)})
    print(f"Final verification passed, including 124 persistent associations, 28 affected types in both scopes, {len(unaffected)} unchanged persistent Sys files, 115 Phase 1 backup files and 6 transaction backups.",flush=True)

r.identity()
try:
    final()
except Exception as exc:
    r.event({"phase":"exception","error":repr(exc)})
    raise
finally:
    r.channel.close()

