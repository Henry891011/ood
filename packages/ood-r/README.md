# ood (R package)

R package for the **Observed Objects Database (OOD)** — catalog access,
sky math, telescope control. Base R only, no dependencies.

```r
# install.packages("remotes"); remotes::install_local("ood-r")
library(ood)
cat <- ood_load_csv("ood-catalog-full.csv.gz")
sedna <- ood_find(cat, "90377 Sedna")
sedna$source                       # every row names its source
ood_lx200_slew(sedna$ra_deg, sedna$dec_deg)
ood_make_request(sedna)            # ASTERIA, pending_review
bright <- ood_brighter_than(cat, 10)
ood_cone(cat, 54, 5, 2)            # cone search, degrees
ood_radec_to_altaz(344.37, 20.77, 42.33, -83.05)  # Detroit
```

Roadmap: OOD HTTP API client, TAP/ADQL, Alpaca, ASTAP plate-solve, PHD2.
