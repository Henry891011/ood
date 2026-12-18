# @ood/client

TypeScript package for the **Observed Objects Database (OOD)** — catalog,
sky math, telescope control. No dependencies; runs in Node and browsers
(catalog CSV parsing is pure; file loading is Node-only).

```ts
import { Catalog, lx200, makeRequest, isUp } from "@ood/client";
const cat = Catalog.loadCsv("catalog.csv");
const sedna = cat.find("90377 Sedna")!;
console.log(sedna.source);           // every row names its source
console.log(lx200.slewTo(sedna.ra_deg!, sedna.dec_deg!));
console.log(makeRequest(sedna));     // ASTERIA, pending_review
```
