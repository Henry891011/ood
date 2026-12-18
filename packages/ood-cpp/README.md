# ood-cpp

C++17 package for the **Observed Objects Database (OOD)** — catalog access,
sky math, and telescope control. Dependency-free core; optional INDI client.

## Build
```bash
cmake -B build && cmake --build build
./build/ood_tests
./build/ood_example catalog.csv "90377 Sedna"
```

## What it does
- `Catalog::load_csv` — load an OOD CSV export; `by_category`, `brighter_than`,
  `find`, `cone(ra, dec, radius)` search. Every row keeps its `source`.
- Sky math — Julian date, GMST, RA/Dec → Alt/Az, `is_up` for a site/time.
- Telescope — LX200 command builders (slew/sync/park/track; Meade, OnStep,
  many mounts) and a minimal INDI client (slew + camera exposure over TCP 7624).
- ASTERIA — `make_request(object)` emits observation-request JSON matching
  OOD `observation_request`; results import as `pending_review` and never
  overwrite catalog values without Henry's review.
- FITS — minimal 2880-byte header writer with OBJECT/EXPTIME/DATE-OBS/SOURCE.

## Roadmap
ASCOM Alpaca client, plate-solve hook (ASTAP), PHD2 guiding socket,
autofocus HFR, OOD HTTP API client, vcpkg/conan packaging.
