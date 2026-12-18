import csv, gzip, math
from dataclasses import dataclass
from typing import Optional

@dataclass
class Object:
    id: int = 0
    name: str = ""
    category: str = ""
    ra_deg: Optional[float] = None
    dec_deg: Optional[float] = None
    coord_epoch: str = ""
    visual_magnitude: Optional[float] = None
    distance_pc: Optional[float] = None
    diameter_km: Optional[float] = None
    source: str = ""
    source_url: str = ""

def _num(s):
    try: return float(s) if s not in ("", None) else None
    except ValueError: return None

def angular_separation_deg(ra1, dec1, ra2, dec2):
    d1, d2, dra = map(math.radians, (dec1, dec2, ra1 - ra2))
    c = math.sin(d1)*math.sin(d2) + math.cos(d1)*math.cos(d2)*math.cos(dra)
    return math.degrees(math.acos(max(-1.0, min(1.0, c))))

class Catalog:
    def __init__(self, objects): self.objects = list(objects)
    def __len__(self): return len(self.objects)
    def __iter__(self): return iter(self.objects)

    @classmethod
    def load_csv(cls, path):
        opener = gzip.open if str(path).endswith(".gz") else open
        with opener(path, "rt", newline="") as f:
            rows = csv.DictReader(f)
            objs = []
            for r in rows:
                objs.append(Object(
                    id=int(_num(r.get("id")) or 0), name=r.get("name", ""),
                    category=r.get("category", ""),
                    ra_deg=_num(r.get("ra_deg") or r.get("ra")),
                    dec_deg=_num(r.get("dec_deg") or r.get("dec")),
                    coord_epoch=r.get("coord_epoch", ""),
                    visual_magnitude=_num(r.get("visual_magnitude")),
                    distance_pc=_num(r.get("distance_pc")),
                    diameter_km=_num(r.get("diameter_km")),
                    source=r.get("source", ""), source_url=r.get("source_url", "")))
        return cls(objs)

    def by_category(self, category):
        return [o for o in self.objects if o.category == category]
    def brighter_than(self, mag):
        return [o for o in self.objects
                if o.visual_magnitude is not None and o.visual_magnitude <= mag]
    def find(self, name):
        return next((o for o in self.objects if o.name == name), None)
    def cone(self, ra_deg, dec_deg, radius_deg):
        return [o for o in self.objects if o.ra_deg is not None and o.dec_deg is not None
                and angular_separation_deg(ra_deg, dec_deg, o.ra_deg, o.dec_deg) <= radius_deg]
    def to_pandas(self):
        import pandas as pd  # optional
        return pd.DataFrame([o.__dict__ for o in self.objects])
