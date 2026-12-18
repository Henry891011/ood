// @ood/client — TypeScript package for the Observed Objects Database (OOD).
// Catalog access, sky math, telescope control. No dependencies.
// Telescope results import as pending_review; never overwrite catalog values.
import { readFileSync } from "node:fs";

export interface OodObject {
  id: number; name: string; category: string;
  ra_deg: number | null; dec_deg: number | null;
  coord_epoch: string; visual_magnitude: number | null;
  distance_pc: number | null; diameter_km: number | null;
  source: string; source_url: string;
}
export interface Site { lat_deg: number; lon_deg: number; elevation_m?: number }

const num = (s: string | undefined): number | null =>
  s === undefined || s === "" ? null : (Number.isNaN(Number(s)) ? null : Number(s));

export class Catalog {
  objects: OodObject[];
  constructor(objects: OodObject[]) { this.objects = objects; }
  get length(): number { return this.objects.length; }

  static fromCsv(text: string): Catalog {
    const lines = text.trim().split(/\r?\n/);
    const header = lines[0].split(",");
    const objs = lines.slice(1).filter(Boolean).map((line) => {
      const r = line.split(",");
      const get = (n: string) => r[header.indexOf(n)] ?? "";
      return {
        id: num(get("id")) ?? 0, name: get("name"), category: get("category"),
        ra_deg: num(get("ra_deg") || get("ra")), dec_deg: num(get("dec_deg") || get("dec")),
        coord_epoch: get("coord_epoch"), visual_magnitude: num(get("visual_magnitude")),
        distance_pc: num(get("distance_pc")), diameter_km: num(get("diameter_km")),
        source: get("source"), source_url: get("source_url"),
      } as OodObject;
    });
    return new Catalog(objs);
  }
  static loadCsv(path: string): Catalog { return Catalog.fromCsv(readFileSync(path, "utf8")); }

  byCategory(category: string): OodObject[] {
    return this.objects.filter((o) => o.category === category);
  }
  brighterThan(mag: number): OodObject[] {
    return this.objects.filter((o) => o.visual_magnitude !== null && o.visual_magnitude <= mag);
  }
  find(name: string): OodObject | undefined { return this.objects.find((o) => o.name === name); }
  cone(ra: number, dec: number, radius: number): OodObject[] {
    return this.objects.filter((o) => o.ra_deg !== null && o.dec_deg !== null &&
      angularSeparationDeg(ra, dec, o.ra_deg, o.dec_deg) <= radius);
  }
}

export function angularSeparationDeg(ra1: number, dec1: number, ra2: number, dec2: number): number {
  const d = Math.PI / 180;
  const c = Math.sin(dec1*d)*Math.sin(dec2*d) + Math.cos(dec1*d)*Math.cos(dec2*d)*Math.cos((ra1-ra2)*d);
  return Math.acos(Math.max(-1, Math.min(1, c))) / d;
}

export const julianDate = (unixSeconds: number = Date.now()/1000): number =>
  unixSeconds / 86400 + 2440587.5;

export function gmstDeg(unixSeconds: number = Date.now()/1000): number {
  const jd = julianDate(unixSeconds), t = (jd - 2451545.0) / 36525.0;
  const g = 280.46061837 + 360.98564736629*(jd - 2451545.0) + 0.000387933*t*t - t**3/38710000.0;
  return ((g % 360) + 360) % 360;
}

export function radecToAltAz(ra: number, dec: number, site: Site,
                             unixSeconds: number = Date.now()/1000): { alt_deg: number; az_deg: number } {
  const lst = gmstDeg(unixSeconds) + site.lon_deg, d = Math.PI / 180;
  const ha = (lst - ra)*d, dd = dec*d, lat = site.lat_deg*d;
  const alt = Math.asin(Math.sin(dd)*Math.sin(lat) + Math.cos(dd)*Math.cos(lat)*Math.cos(ha));
  const az = Math.atan2(-Math.sin(ha), Math.tan(dd)*Math.cos(lat) - Math.sin(lat)*Math.cos(ha));
  return { alt_deg: alt/d, az_deg: ((az/d) % 360 + 360) % 360 };
}

export const isUp = (ra: number, dec: number, site: Site,
                     unixSeconds?: number, minAlt = 20): boolean =>
  radecToAltAz(ra, dec, site, unixSeconds).alt_deg >= minAlt;

const pad = (n: number, w = 2) => String(n).padStart(w, "0");
function fmtRa(ra: number): string {
  const h = ra/15, hh = Math.floor(h), mm = Math.floor((h-hh)*60), ss = ((h-hh)*60-mm)*60;
  return `${pad(hh)}:${pad(mm)}:${ss.toFixed(1).padStart(4, "0")}`;
}
function fmtDec(dec: number): string {
  const sign = dec < 0 ? "-" : "+", a = Math.abs(dec);
  const dd = Math.floor(a), mm = Math.floor((a-dd)*60), ss = Math.round(((a-dd)*60-mm)*60);
  return `${sign}${pad(dd)}*${pad(mm)}:${pad(ss)}`;
}
export const lx200 = {
  slewTo: (ra: number, dec: number) => `:Sr${fmtRa(ra)}#:Sd${fmtDec(dec)}#:MS#`,
  syncTo: (ra: number, dec: number) => `:Sr${fmtRa(ra)}#:Sd${fmtDec(dec)}#:CM#`,
  park: () => ":hP#", unpark: () => ":hU#", abortSlew: () => ":Q#",
  getRa: () => ":GR#", getDec: () => ":GD#", trackSidereal: () => ":TQ#",
};

export function makeRequest(obj: OodObject, exposureSeconds = 60, frames = 10, filter = "Clear") {
  return { object_id: obj.id, object_name: obj.name, ra_deg: obj.ra_deg ?? 0,
           dec_deg: obj.dec_deg ?? 0, exposure_seconds: exposureSeconds,
           frames, filter, status: "pending_review" };
}

export function fitsHeader(obj: OodObject, exposureS: number, dateObs: string): string {
  const card = (s: string) => s.slice(0, 80).padEnd(80);
  const h = [card("SIMPLE  =                    T / conforms to FITS standard"),
    card("BITPIX  =                   16 / bits per pixel"),
    card("NAXIS   =                    2 / number of axes"),
    card(`OBJECT  = '${obj.name}'`), card(`EXPTIME = ${exposureS}`),
    card(`DATE-OBS= '${dateObs}'`),
    card(`SOURCE  = '${obj.source}' / OOD catalog source`), card("END")].join("");
  return h.padEnd(Math.ceil(h.length/2880)*2880);
}
