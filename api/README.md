# OOD REST API
Read-only live query API for the Observed Objects Database.
Endpoints: `GET /v1/health`, `/v1/objects?name=&category=&limit=`,
`/v1/objects/:id`, `/v1/cone?ra=&dec=&radius_deg=`.
Every row carries its source. Catalog snapshot DOI: 10.5281/zenodo.25399593.
Deploy: Cloudflare Workers + D1 (free tier). Load snapshot CSV into D1
table `objects`, set database_id in wrangler.toml, `wrangler deploy`.
