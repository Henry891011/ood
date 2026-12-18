// Usage: node examples/main.ts catalog.csv "90377 Sedna"
import { Catalog, isUp, radecToAltAz, lx200, makeRequest } from "../src/index.ts";
const cat = Catalog.loadCsv(process.argv[2]);
console.log(`Loaded ${cat.length} OOD rows`);
const detroit = { lat_deg: 42.33, lon_deg: -83.05 };
for (const o of cat.brighterThan(10).slice(0, 50)) {
  if (o.ra_deg !== null && o.dec_deg !== null && isUp(o.ra_deg, o.dec_deg, detroit)) {
    const { alt_deg, az_deg } = radecToAltAz(o.ra_deg, o.dec_deg, detroit);
    console.log(`${o.name} (${o.category}) mag ${o.visual_magnitude} alt ${alt_deg.toFixed(1)} az ${az_deg.toFixed(1)} src ${o.source}`);
  }
}
const target = process.argv[3] ? cat.find(process.argv[3]) : undefined;
if (target?.ra_deg != null && target?.dec_deg != null) {
  console.log("LX200 slew:", lx200.slewTo(target.ra_deg, target.dec_deg));
  console.log("ASTERIA request:", JSON.stringify(makeRequest(target)));
}
