import assert from "node:assert";
import { Catalog, angularSeparationDeg, gmstDeg, lx200, makeRequest, fitsHeader } from "../src/index.ts";

assert(angularSeparationDeg(0, 0, 0, 0) < 1e-9);
assert(Math.abs(angularSeparationDeg(0, 0, 90, 0) - 90) < 1e-6);
const g = gmstDeg(1766000000); assert(g >= 0 && g < 360);
assert(lx200.slewTo(83.633, 22.0145).startsWith(":Sr05:34:"));
const cat = Catalog.fromCsv(
  "id,name,category,ra_deg,dec_deg,coord_epoch,visual_magnitude,source\n" +
  "1,90377 Sedna,tno,54,5,J2000,20.5,JPL SBDB\n" +
  "2,51 Peg b,exoplanet,344.37,20.77,J2000,5.49,NASA Exoplanet Archive\n");
assert(cat.length === 2 && cat.find("90377 Sedna")?.source === "JPL SBDB");
assert(cat.brighterThan(10).length === 1 && cat.cone(54, 5, 1).length === 1);
assert(makeRequest(cat.objects[0]).status === "pending_review");
assert(fitsHeader(cat.objects[0], 60, "2026-12-18T00:00:00").length % 2880 === 0);
console.log("all tests passed");
