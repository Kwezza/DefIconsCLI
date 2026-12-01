import hashlib, importlib.util, re, struct, sys, time
from pathlib import Path
import replay as r

spec=importlib.util.spec_from_file_location("icon_formats","tests/inspect_icon_formats.py")
formats=importlib.util.module_from_spec(spec)
spec.loader.exec_module(formats)
CHECKPOINTS={1:27,17:42,18:42,24:48,29:53}

def select(stage):
    r.stage=stage
    r.D=r.E/stage
    r.D.mkdir(parents=True,exist_ok=True)

def inspect(path):
    fmt=formats.inspect_icon(path)
    raw=path.read_bytes()
    header=bytearray(raw[:78])
    offset=78
    fields={"format":fmt["detectedFormat"],"sha256":r.sha(raw),"stack":formats.u32(raw,74),
            "icon_type":raw[48]}
    if formats.u32(raw,66):
        fields["drawer_data"]=raw[offset:offset+56].hex()
        offset+=56
    pictures=[]
    for ptr in (22,26):
        if not formats.u32(raw,ptr):
            pictures.append(None)
            continue
        image=bytearray(raw[offset:offset+20])
        w,h,depth=struct.unpack_from(">HHH",image,4)
        size=((w+15)//16)*2*h*depth
        pixels=raw[offset+20:offset+20+size]
        r.require(w>0 and h>0 and 0<depth<=8 and len(pixels)==size,f"Invalid classic image in {path}")
        image[10:14]=bytes([int(any(image[10:14]))])*4
        image[16:20]=bytes([int(any(image[16:20]))])*4
        pictures.append({"image_header":image.hex(),"pixel_sha256":r.sha(pixels),"dimensions":[w,h,depth]})
        offset+=20+size
    fields["classic_artwork"]=pictures
    def string():
        nonlocal offset
        size=formats.u32(raw,offset)
        offset+=4
        value=raw[offset:offset+size]
        offset+=size
        r.require(len(value)==size and size and value[-1:]==b"\0",f"Invalid DiskObject string in {path}")
        return value[:-1].decode("latin-1")
    fields["default_tool"]=string() if formats.u32(raw,50) else None
    fields["tool_types"]=[]
    if formats.u32(raw,54):
        bytes_count=formats.u32(raw,offset)
        offset+=4
        r.require(bytes_count>=4 and bytes_count%4==0 and bytes_count//4<len(raw),f"Invalid Tool Types count in {path}")
        fields["tool_types"]=[string() for _ in range(bytes_count//4-1)]
    fields["tool_window"]=string() if formats.u32(raw,70) else None
    iff=formats.find_icon_iff(raw)
    if iff:
        begin,end=iff
        r.require(offset<=begin,f"Artwork overlaps metadata in {path}")
        fields["colour_artwork_sha256"]=r.sha(raw[begin:end])
        fields["extension_bytes"]=(raw[offset:begin]+raw[end:]).hex()
    else:
        fields["colour_artwork_sha256"]=None
        fields["extension_bytes"]=raw[offset:].hex()
    for ptr in (4,22,26,30,38,54,66,70):
        header[ptr:ptr+4]=bytes([int(any(header[ptr:ptr+4]))])*4
    header[50:54]=b"\0"*4
    fields["layout_header"]=header.hex()
    return fields

def changed(before,after):
    return {key:[before.get(key),after.get(key)] for key in before.keys()|after.keys()
            if key not in {"default_tool","sha256"} and before.get(key)!=after.get(key)}

def check_association(kind,tool,modes=("Own",)):
    values=r.info(kind)
    for scope,v in values.items():
        r.require(v["tool"].casefold()==(tool or "(not set)").casefold() and v["mode"] in modes,
                  f"Unexpected {scope} association for {kind}: {v}")
    return values

def run_operation(number, execute=True):
    r.require((r.E/"baseline/pass.json").exists(),"Baseline verification required before SAVE")
    for i in range(1,number):
        t,_=r.OPS[i-1]
        p=r.E/f"{i:02d}-{t}"/"result.json"
        r.require(p.exists() and r.load(p)["result"]=="PASS",f"Operation {i} is not verified")
        if i in CHECKPOINTS:
            r.require((r.E/f"{i:02d}-{t}"/"checkpoint.json").exists(),f"Checkpoint after {i} is not verified")
    kind,tool=r.OPS[number-1]
    select(f"{number:02d}-{kind}")
    r.require(not (r.D/"save-dispatched.json").exists(),"SAVE already dispatched. Inspect evidence without replaying.")
    prev=r.info(kind,"before-info")
    before={}
    create=kind in r.CHILDREN
    for scope,v in prev.items():
        r.require(v["mode"]==("Inherited" if create else "Own"),f"{scope} {kind} has unexpected source: {v}")
        if create:
            r.require(r.optional(r.iconpath(scope,kind)) is None,f"Unexpected {scope} target")
        raw=r.download(r.iconpath(scope,v["source"]),f"before-{scope}.info")
        before[scope]=inspect(r.D/f"before-{scope}.info")
        r.require((before[scope]["default_tool"] or "(not set)").casefold()==v["tool"].casefold(),
                  f"Parsed {scope} source conflicts with INFO")
    r.dump(r.D/"before.json",{"info":prev,"metadata":before})
    tool_arg=f'TOOL="{tool}"' if tool else "CLEAR"
    command=f"{r.cli} SETTOOL TYPE={kind} {tool_arg}"
    dry=r.run("dryrun",command+" DRYRUN REPLACE",{0},stderr=True)
    expected=tool or "(not set)"
    dry_text=dry["stdout"]
    for row in ["Validation passed","Would update the Default Tool.", f"Active Default Tool: {expected}",
                f"Persistent Default Tool: {expected}","Active target:","Persistent target:",
                "CLEAR DEFAULT TOOL" if tool is None else "CHANGE DEFAULT TOOL"]:
        r.require(row in dry_text,f"DRYRUN missing expected text {row}")
    for scope in r.SCOPES:
        path=r.iconpath(scope,kind)
        state="Not present" if create else "Present"
        r.require(f"{path[:-5]} ({state})".casefold() in dry_text.casefold() or f"{path} ({state})".casefold() in dry_text.casefold(),f"DRYRUN did not plan {scope} {state}")
        raw=r.optional(path)
        r.require((raw is None if create else raw is not None and r.sha(raw)==before[scope]["sha256"]),f"DRYRUN changed {scope} destination")
    r.dump(r.D/"dryrun.json",dry)
    print(f"{number:02d} {kind}: DRYRUN verified",flush=True)
    if not execute:
        return
    r.dump(r.D/"save-dispatched.json",{"command":command+" SAVE REPLACE"})
    start=time.perf_counter()
    save=None
    mistakes=[]
    try:
        save=r.run("save",command+" SAVE REPLACE",stderr=True)
        r.dump(r.D/"save.json",save)
    except Exception as exc:
        mistakes.append(repr(exc))
    verification_start=time.perf_counter()
    try:
        after_info=r.info(kind,"after-info")
        r.dump(r.D/"after-info.json",after_info)
        for scope,v in after_info.items():
            if v["mode"]!="Own" or v["tool"].casefold()!=expected.casefold():
                mistakes.append(f"{scope} INFO differs: {v}")
    except Exception as exc:
        mistakes.append(f"Post-SAVE INFO: {exc!r}")
    after={}
    for scope in r.SCOPES:
        try:
            r.download(r.iconpath(scope,kind),f"after-{scope}.info")
            metadata=inspect(r.D/f"after-{scope}.info")
            diffs=changed(before[scope],metadata)
            tool_correct=metadata["default_tool"]==tool or (
                tool is not None and (metadata["default_tool"] or "").casefold()==tool.casefold())
            after[scope]={"metadata":metadata,"unrelated_differences":diffs,"tool_correct":tool_correct}
            if not tool_correct or diffs:
                mistakes.append(f"{scope} metadata mismatch: tool={metadata['default_tool']!r}, fields={list(diffs)}")
        except Exception as exc:
            after[scope]={"exception":repr(exc)}
            mistakes.append(f"{scope} readback: {exc!r}")
    action="Unverified"
    recoveries={}
    if save:
        out=save["stdout"]
        errors=save["stderr"]
        if save["rc"] not in {0,5} or "Persistent (ENVARC:): Saved and verified" not in out or "Updated and verified" not in out:
            mistakes.append(f"SAVE status mismatch or failure (RC={save['rc']})")
        cleanup=bool(re.search(r"(?i)committed.*cleanup",out)) and "Cleanup DOS error:" in out
        if (save["rc"]==5 and not cleanup) or (save["rc"]==0 and (cleanup or errors.strip())):
            mistakes.append("Return code did not match the documented clean or cleanup-warning outcome")
        if re.search(r"(?i)DOS error[:= ]+203\b|object already exists",out+errors):
            mistakes.append("Historical DOS error 203 recurred")
        for label,path in re.findall(r"(?m)^\s*(Active backup|Persistent backup|Recovery copy|Held original):\s+([^\n]+)",out):
            recoveries.setdefault(label,[]).append(path.strip())
        if "Compare complete icon semantics" in out or (create and "Active target:" in out and re.search(r"(?m)^Active target:.*\(Present\)",out)):
            action="Already satisfied by persistent commit"
        if "active shadow" in out or (create and re.search(r"(?m)^Active target:.*\(Created\)",out)) or recoveries.get("Active backup"):
            action="Active shadow write"
    result={"number":number,"type":kind,"tool":tool,"kind":"Create" if create else "Replace","dryrun_rc":dry["rc"],
            "save_rc":save["rc"] if save else None,"amigent_seconds":save["seconds"] if save else None,
            "host_post_command_seconds":time.perf_counter()-verification_start,"active_action":action,
            "readbacks":after,"recovery_paths":recoveries,"failures":mistakes,"result":"FAIL" if mistakes else "PASS"}
    r.dump(r.D/"result.json",result)
    if mistakes:
        r.snapshot("stop")
        raise RuntimeError(str(mistakes))
    print(f"{number:02d} {kind}: RC {save['rc']}, {save['seconds']:.3f}s; both scopes and unrelated metadata verified; {action}",flush=True)
    if number in CHECKPOINTS:
        r.inventory(CHECKPOINTS[number],5)
        r.database()
        if number==1:
            check_association("diskarchive",None)
        if number in (17,18):
            for t in r.ARCS:
                check_association(t,r.VOODOO)
            check_association("archive",None)
            check_association("diskarchive",None)
            for t in "imploder powerpacker rnc xpacker adz hdf iso".split():
                check_association(t,None,("Inherited",))
        if number==18:
            for scope in r.SCOPES:
                original=inspect(r.E/"baseline"/f"def_adf-{scope}.info")
                r.require(not changed(original,after[scope]["metadata"]),"Restored ADF differs from Phase 1")
                r.require("(WRITEPROTECTED=No)" in after[scope]["metadata"]["tool_types"],"Disabled ADF Tool Type lost")
        if number==24:
            check_association("music","SYS:Utilities/MultiView")
            for t in "cakewalk cmus dmcs midi".split():
                check_association(t,"SYS:Utilities/MultiView",("Inherited",))
        if number==29:
            check_association("video","SYS:Utilities/MultiView")
            for t in ["cdxl","fli"]:
                check_association(t,"SYS:Utilities/MultiView",("Inherited",))
            check_association("anim",None)
        r.dump(r.D/"checkpoint.json",{"types":124,"direct":CHECKPOINTS[number],"errors":0,"warnings":5,"unverified":1})
        print(f"Checkpoint {number}: {CHECKPOINTS[number]} direct icons, CHECK verified",flush=True)

if __name__=="__main__":
    n=int(sys.argv[1])
    r.identity()
    try:
        run_operation(n,execute=len(sys.argv)==2)
    except Exception as exc:
        r.event({"phase":"exception","error":repr(exc)})
        raise
    finally:
        r.channel.close()


