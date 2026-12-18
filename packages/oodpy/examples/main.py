"""Usage: python examples/main.py catalog.csv ["90377 Sedna"]"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "src"))
from oodpy import Catalog, Site, is_up, radec_to_altaz, lx200, make_request
import json

cat = Catalog.load_csv(sys.argv[1])
print(f"Loaded {len(cat)} OOD rows")
detroit = Site(42.33, -83.05, 190)
for o in cat.brighter_than(10.0)[:50]:
    if o.ra_deg is not None and is_up(o.ra_deg, o.dec_deg, detroit):
        alt, az = radec_to_altaz(o.ra_deg, o.dec_deg, detroit)
        print(f"{o.name} ({o.category}) mag {o.visual_magnitude} alt {alt:.1f} az {az:.1f} src {o.source}")
if len(sys.argv) > 2 and (o := cat.find(sys.argv[2])):
    print("LX200 slew:", lx200.slew_to(o.ra_deg, o.dec_deg))
    print("ASTERIA request:", json.dumps(make_request(o)))
