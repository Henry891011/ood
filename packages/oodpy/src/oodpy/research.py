"""Researcher tools: search, cone, crossmatch, citation, VOTable export."""
import csv, io
from .catalog import angular_separation_deg

def search(cat, text=None, category=None, max_mag=None):
    """ood.search(): filter catalog; returns list of Object (see to_table)."""
    out = cat.objects
    if text:
        t = text.lower()
        out = [o for o in out if t in o.name.lower()]
    if category:
        out = [o for o in out if o.category == category]
    if max_mag is not None:
        out = [o for o in out if o.visual_magnitude is not None and o.visual_magnitude <= max_mag]
    return out

def cone(cat, ra_deg, dec_deg, radius_deg):
    """ood.cone(): objects within radius, sorted by separation."""
    hits = []
    for o in cat.objects:
        if o.ra_deg is None or o.dec_deg is None:
            continue
        sep = angular_separation_deg(ra_deg, dec_deg, o.ra_deg, o.dec_deg)
        if sep <= radius_deg:
            hits.append((sep, o))
    return [o for _, o in sorted(hits, key=lambda x: x[0])]

def crossmatch(cat, rows, radius_arcsec=60.0):
    """ood.crossmatch(): rows = iterable of dicts with ra_deg/dec_deg (+name).
    Returns list of dicts: input name, matched object, separation_arcsec."""
    radius_deg = radius_arcsec / 3600.0
    out = []
    for r in rows:
        ra, dec = float(r["ra_deg"]), float(r["dec_deg"])
        best = None
        for o in cat.objects:
            if o.ra_deg is None or o.dec_deg is None:
                continue
            sep = angular_separation_deg(ra, dec, o.ra_deg, o.dec_deg)
            if sep <= radius_deg and (best is None or sep < best[0]):
                best = (sep, o)
        out.append({"input_name": r.get("name", ""), "ra_deg": ra, "dec_deg": dec,
                    "match": best[1] if best else None,
                    "separation_arcsec": best[0] * 3600 if best else None})
    return out

def crossmatch_csv(cat, csv_text, radius_arcsec=60.0):
    rows = list(csv.DictReader(io.StringIO(csv_text)))
    return crossmatch(cat, rows, radius_arcsec)

def to_table(objects):
    """pandas DataFrame if installed, else list of dicts."""
    rows = [o.__dict__ for o in objects]
    try:
        import pandas as pd
        return pd.DataFrame(rows)
    except ImportError:
        return rows

def to_astropy(objects):
    """Astropy Table (requires astropy installed)."""
    from astropy.table import Table
    return Table(rows=[o.__dict__ for o in objects])

def bibtex(snapshot_date="2026-12-17", row_count=None, query=None):
    """Citation generator. DOI not minted yet — needs Zenodo/DataCite."""
    note = f"Snapshot {snapshot_date}" + (f", {row_count} rows" if row_count else "")
    if query:
        note += f"; query: {query}"
    return ("@misc{ood_catalog,\n"
            "  title = {Observed Objects Database (OOD)},\n"
            "  author = {{OOD Project}},\n"
            f"  year = {{{snapshot_date[:4]}}},\n"
            f"  note = {{{note}. DOI not yet minted}},\n"
            "  url = {https://infillslab.data.blog}\n}")

def votable(objects):
    """Minimal VOTable 1.3 export astronomers can ingest (TOPCAT/Aladin)."""
    def esc(s): return str(s).replace("&", "&amp;").replace("<", "&lt;")
    fields = [("id", "long"), ("name", "char"), ("category", "char"),
              ("ra_deg", "double"), ("dec_deg", "double"),
              ("visual_magnitude", "double"), ("source", "char")]
    head = "".join(
        f'<FIELD name="{n}" datatype="{t}"' + (' arraysize="*"' if t == "char" else "") + "/>"
        for n, t in fields)
    rows = ""
    for o in objects:
        vals = [o.id, o.name, o.category, o.ra_deg, o.dec_deg, o.visual_magnitude, o.source]
        rows += "<TR>" + "".join(
            f"<TD>{esc(v)}</TD>" if v is not None else "<TD/>" for v in vals) + "</TR>"
    return ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<VOTABLE version="1.3" xmlns="http://www.ivoa.net/xml/VOTable/v1.3">'
            f"<RESOURCE><TABLE>{head}<DATA><TABLEDATA>{rows}</TABLEDATA></DATA>"
            "</TABLE></RESOURCE></VOTABLE>")
