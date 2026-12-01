"""Tile a prepared dataset r times: copy i is shifted by i * 200 km along x and its
venue ids are shifted, so copies share no neighbors (a scaling test only)."""
import sys
import pandas as pd

src, out, r = sys.argv[1], sys.argv[2], int(sys.argv[3])
v = pd.read_csv(f"{src}/venues.tsv", sep="\t", header=None, names=["id", "f", "x", "y"])
s = pd.read_csv(f"{src}/snapshots.tsv", sep="\t", header=None, names=["t", "id", "u"])
n = v.id.max() + 1
vs, ss = [], []
for i in range(r):
    vi = v.copy(); vi["id"] += i * n; vi["x"] += i * 200000.0; vs.append(vi)
    si = s.copy(); si["id"] += i * n; ss.append(si)
pd.concat(vs).to_csv(f"{out}/venues.tsv", sep="\t", header=False, index=False, float_format="%.2f")
pd.concat(ss).sort_values(["t", "id"]).to_csv(f"{out}/snapshots.tsv", sep="\t", header=False, index=False)
