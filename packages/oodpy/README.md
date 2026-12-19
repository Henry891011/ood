# oodpy

Python package for the **Observed Objects Database (OOD)** — catalog access,
sky math, telescope control. Stdlib-only core; pandas/Astropy optional.

```bash
pip install oodpy
python examples/main.py catalog.csv "90377 Sedna"
```

```python
from oodpy import Catalog, Site, is_up, lx200, make_request
cat = Catalog.load_csv("ood-catalog-full.csv.gz")
sedna = cat.find("90377 Sedna")
print(sedna.source)                      # every row names its source
print(lx200.slew_to(sedna.ra_deg, sedna.dec_deg))
print(make_request(sedna))               # ASTERIA, pending_review
bright_up = [o for o in cat.brighter_than(10)
             if o.ra_deg is not None and is_up(o.ra_deg, o.dec_deg, Site(42.33, -83.05))]
```

Roadmap: OOD HTTP API client, TAP/ADQL, Alpaca, ASTAP plate-solve, PHD2.

## Links

- Blog: https://infillslab.data.blog
- Repository: https://github.com/Henry891011/ood
- Catalog snapshot (DOI): https://doi.org/10.5281/zenodo.25399593
- Live API (read-only): https://ood-api.henryiscool8910.workers.dev — `/v1/health`
  reports `partial: true` while the multi-day catalog load completes.
