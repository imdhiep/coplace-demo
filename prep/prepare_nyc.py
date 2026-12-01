"""Build monthly snapshots of NYC venues from TSMC2014 check-ins.

Output (tab-separated, no header):
  features.tsv   : feature_id, category name
  venues.tsv     : venue_id, feature_id, x_m, y_m          (local metric projection)
  snapshots.tsv  : t, venue_id, utility                    (active venues only)
  origin.tsv     : latitude, longitude of the projection origin
An instance is active at snapshot t if its first check-in is before the end of
month t and its last check-in is within INACTIVE_MONTHS before that end.
Its utility is its cumulative number of check-ins up to the end of month t.
"""
import math, sys
import pandas as pd

SRC = sys.argv[1]
OUT = sys.argv[2]
N_FEATURES = 60
INACTIVE_MONTHS = 3
GENERIC = {"Home (private)", "Office", "Building", "Road", "Neighborhood",
           "Residential Building (Apartment / Condo)", "Bridge", "Intersection",
           "Bus Station", "Subway", "Train Station", "Bus Line", "Light Rail",
           "Platform", "Other Great Outdoors", "City", "States & Municipalities"}

df = pd.read_csv(SRC, sep="\t", header=None, encoding="latin-1",
                 names=["user", "venue", "catid", "cat", "lat", "lon", "tz", "time"])
df["t"] = pd.to_datetime(df.time, format="%a %b %d %H:%M:%S +0000 %Y")
venue = df.groupby("venue").agg(cat=("cat", "first"), lat=("lat", "mean"), lon=("lon", "mean"))
counts = venue[~venue.cat.isin(GENERIC)].cat.value_counts()
keep = list(counts.index[:N_FEATURES])
fid = {c: i for i, c in enumerate(keep)}
venue = venue[venue.cat.isin(fid)].copy()
venue["fid"] = venue.cat.map(fid)
lat0 = venue.lat.mean(); lon0 = venue.lon.mean()
R = 6371000.0
venue["x"] = (venue.lon - lon0) * math.pi / 180 * R * math.cos(lat0 * math.pi / 180)
venue["y"] = (venue.lat - lat0) * math.pi / 180 * R
venue["vid"] = range(len(venue))
df = df[df.venue.isin(venue.index)]

month_ends = pd.date_range("2012-04-30 23:59:59", periods=10, freq="ME") + pd.Timedelta(hours=23, minutes=59, seconds=59)
first = df.groupby("venue").t.min(); last = df.groupby("venue").t.max()
rows = []
for t, end in enumerate(month_ends):
    upto = df[df.t <= end]
    cum = upto.groupby("venue").size()
    lastseen = upto.groupby("venue").t.max()
    active = lastseen[lastseen > end - pd.DateOffset(months=INACTIVE_MONTHS)].index
    for v in active:
        rows.append((t, int(venue.at[v, "vid"]), int(cum[v])))
snap = pd.DataFrame(rows, columns=["t", "vid", "u"])

pd.Series(keep).to_csv(f"{OUT}/features.tsv", sep="\t", header=False)
with open(f"{OUT}/origin.tsv", "w") as fh:
    fh.write(f"{lat0:.8f}\t{lon0:.8f}\n")
venue[["vid", "fid", "x", "y"]].to_csv(f"{OUT}/venues.tsv", sep="\t", header=False, index=False, float_format="%.2f")
snap.to_csv(f"{OUT}/snapshots.tsv", sep="\t", header=False, index=False)
print("features", len(keep), "venues", len(venue))
print(snap.groupby("t").agg(n=("vid", "size"), U=("u", "sum")).to_string())
