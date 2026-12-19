# Observed Objects Database (OOD)

Every observed object. Every source named.

OOD is a searchable catalog of natural objects observed in space — asteroids,
comets, exoplanets, stars, supernovae, galaxies, and more — with per-row
sources. Derived values are flagged DERIVED; observed values win.

- Blog: https://infillslab.data.blog
- YouTube: OOD Astronomy (@OODAstronomy)
- Contact: henryiscool8910@gmail.com
- Live API: https://ood-api.henryiscool8910.workers.dev (read-only; `/v1/health` reports `partial: true` while the multi-day catalog load completes — results cover rows loaded so far)
- Catalog snapshot DOI: https://doi.org/10.5281/zenodo.25399593
- Python package: https://pypi.org/project/oodpy/ (`pip install oodpy`)
- TypeScript package: https://www.npmjs.com/package/ood-client (`npm install ood-client`)

## Packages
| Language | Package | Path |
|---|---|---|
| Python | oodpy | packages/oodpy |
| R | ood | packages/ood-r |
| C++ | ood-cpp | packages/ood-cpp |
| Julia | OOD.jl | packages/ood-julia |
| TypeScript | ood-client | packages/ood-ts |
| Rust | ood | packages/ood-rs |
| C#/.NET | OOD | packages/ood-dotnet |

Notebooks: packages/ood-notebooks. Catalog snapshot 2026-12-17 (779,254 rows): https://doi.org/10.5281/zenodo.25399593
(concept DOI for all versions: 10.5281/zenodo.25399592), CC-BY-4.0, Parquet + checksums.

## License
Code: MIT. Catalog snapshots: CC-BY — cite OOD and the per-row sources.
