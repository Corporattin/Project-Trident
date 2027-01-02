"""Summarize -Measure traces with nearest-rank percentiles. First menu excluded."""
import argparse, csv, math, pathlib, statistics, re
args=argparse.ArgumentParser()
args.add_argument("folder",type=pathlib.Path)
root=args.parse_args().folder
paths=list(root.rglob("Timing*.csv"))
if not paths:
    raise SystemExit("No UE timing files")
for p in sorted(paths):
    phase=p.stem[6:]
    log=(root/f"phase{phase}.log").read_text(encoding="utf-8-sig",errors="replace")
    if f"WATCH journey passed phase {phase}" not in log:
        raise SystemExit(f"Incomplete run {phase}")
    rows=list(csv.DictReader(p.open(encoding="utf-8-sig")))
    print(p.name,len(rows),"samples")
    for group in ["all","bridge","desk"]:
        selected=[r for r in rows if int(r["step"])>0 and (group=="all" or int(r["bridge"])==(group=="bridge"))]
        if not selected:
            continue
        times=sorted(float(r["ms"]) for r in selected)
        rss=[float(r["rss_mib"]) for r in selected]
        print(group,len(times),"ms p50 p95 p99 max",*(round(times[math.ceil(q*len(times))-1],3) for q in [.5,.95,.99,1]),
              "over 33.33 / 100 ms",sum(t>100/3 for t in times),sum(t>100 for t in times),
              "RSS MiB peak / last 20 median",max(rss),round(statistics.median(rss[-20:]),2))
    calls=re.findall(r"WATCH input step=(\d+) key=(.) ms=([\d.]+)",log)
    print("Input incl UI ms", " ".join(f"{step}{key}={float(t):.3f}" for step,key,t in calls))
    print("Trace bytes",(root/f"phase{phase}.utrace").stat().st_size)
print("Persistent bytes",sum(p.stat().st_size for p in root.rglob("*") if p.suffix in {".lw2",".ps1save"}))
for p in sorted(root.glob("phase*-events.csv")):
    groups={("GPU0-Graphics0","Frame"):[],("GameThread","FEngineLoop::Tick"):[],("RenderThread 0","Frame"):[]}
    with p.open(encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            key=row["ThreadName"],row["TimerName"]
            if key in groups and row["Depth"]=="0":
                groups[key].append(1000*float(row["Duration"]))
    for key,values in groups.items():
        times=sorted(values[26:])
        if not times:
            print(p.name,key,"unmeasured")
            continue
        print(p.name,key[0],len(times),"ms p50 p95 p99 max",*(round(times[math.ceil(q*len(times))-1],3) for q in [.5,.95,.99,1]))
