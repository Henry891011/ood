# OOD.jl

Julia package for the **Observed Objects Database (OOD)** — catalog, sky
math, telescope control. Stdlib only.

```julia
using Pkg; Pkg.develop(path="ood-julia")
using OOD
cat = load_csv("catalog.csv")
sedna = find_object(cat, "90377 Sedna")
sedna.source                       # every row names its source
lx200_slew(sedna.ra_deg, sedna.dec_deg)
make_request(sedna)                # ASTERIA, pending_review
cone(cat, 54, 5, 2)
```
