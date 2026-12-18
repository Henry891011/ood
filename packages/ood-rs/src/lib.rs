//! ood — Rust crate for the Observed Objects Database (OOD).
//! Catalog access, sky math, telescope control. No dependencies.
//! Telescope results import as pending_review; never overwrite catalog values.

use std::f64::consts::PI;

#[derive(Debug, Clone, Default)]
pub struct Object {
    pub id: i64,
    pub name: String,
    pub category: String,
    pub ra_deg: Option<f64>,
    pub dec_deg: Option<f64>,
    pub coord_epoch: String,
    pub visual_magnitude: Option<f64>,
    pub source: String,
}

#[derive(Debug, Clone, Default)]
pub struct Catalog {
    pub objects: Vec<Object>,
}

fn num(s: &str) -> Option<f64> {
    if s.is_empty() { None } else { s.parse().ok() }
}

impl Catalog {
    pub fn from_csv(text: &str) -> Catalog {
        let mut lines = text.lines();
        let header: Vec<&str> = lines.next().unwrap_or("").split(',').collect();
        let idx = |n: &str| header.iter().position(|h| *h == n);
        let mut objects = Vec::new();
        for line in lines {
            if line.is_empty() { continue; }
            let r: Vec<&str> = line.split(',').collect();
            let get = |n: &str| idx(n).and_then(|i| r.get(i)).copied().unwrap_or("");
            objects.push(Object {
                id: num(get("id")).unwrap_or(0.0) as i64,
                name: get("name").to_string(),
                category: get("category").to_string(),
                ra_deg: num(get("ra_deg")),
                dec_deg: num(get("dec_deg")),
                coord_epoch: get("coord_epoch").to_string(),
                visual_magnitude: num(get("visual_magnitude")),
                source: get("source").to_string(),
            });
        }
        Catalog { objects }
    }
    pub fn load_csv(path: &str) -> std::io::Result<Catalog> {
        Ok(Catalog::from_csv(&std::fs::read_to_string(path)?))
    }
    pub fn by_category<'a>(&'a self, category: &str) -> Vec<&'a Object> {
        self.objects.iter().filter(|o| o.category == category).collect()
    }
    pub fn brighter_than(&self, mag: f64) -> Vec<&Object> {
        self.objects.iter()
            .filter(|o| o.visual_magnitude.map_or(false, |m| m <= mag)).collect()
    }
    pub fn find(&self, name: &str) -> Option<&Object> {
        self.objects.iter().find(|o| o.name == name)
    }
    pub fn cone(&self, ra: f64, dec: f64, radius: f64) -> Vec<&Object> {
        self.objects.iter().filter(|o| match (o.ra_deg, o.dec_deg) {
            (Some(r), Some(d)) => angular_separation_deg(ra, dec, r, d) <= radius,
            _ => false,
        }).collect()
    }
}

pub fn angular_separation_deg(ra1: f64, dec1: f64, ra2: f64, dec2: f64) -> f64 {
    let d = PI / 180.0;
    let c = (dec1*d).sin()*(dec2*d).sin() + (dec1*d).cos()*(dec2*d).cos()*((ra1-ra2)*d).cos();
    c.clamp(-1.0, 1.0).acos() / d
}

#[derive(Debug, Clone, Copy)]
pub struct Site { pub lat_deg: f64, pub lon_deg: f64, pub elevation_m: f64 }

pub fn julian_date(unix_seconds: f64) -> f64 { unix_seconds / 86400.0 + 2440587.5 }

pub fn gmst_deg(unix_seconds: f64) -> f64 {
    let jd = julian_date(unix_seconds);
    let t = (jd - 2451545.0) / 36525.0;
    let g = 280.46061837 + 360.98564736629*(jd - 2451545.0)
        + 0.000387933*t*t - t*t*t/38710000.0;
    g.rem_euclid(360.0)
}

pub fn radec_to_altaz(ra: f64, dec: f64, site: Site, unix_seconds: f64) -> (f64, f64) {
    let lst = gmst_deg(unix_seconds) + site.lon_deg;
    let d = PI / 180.0;
    let ha = (lst - ra) * d; let dd = dec * d; let lat = site.lat_deg * d;
    let alt = (dd.sin()*lat.sin() + dd.cos()*lat.cos()*ha.cos()).asin();
    let az = (-ha.sin()).atan2(dd.tan()*lat.cos() - lat.sin()*ha.cos());
    (alt / d, (az / d).rem_euclid(360.0))
}

pub fn is_up(ra: f64, dec: f64, site: Site, unix_seconds: f64, min_alt: f64) -> bool {
    radec_to_altaz(ra, dec, site, unix_seconds).0 >= min_alt
}

fn fmt_ra(ra: f64) -> String {
    let h = ra / 15.0; let hh = h.floor() as i64;
    let mm = ((h - hh as f64) * 60.0).floor() as i64;
    let ss = ((h - hh as f64) * 60.0 - mm as f64) * 60.0;
    format!("{:02}:{:02}:{:04.1}", hh, mm, ss)
}
fn fmt_dec(dec: f64) -> String {
    let sign = if dec < 0.0 { "-" } else { "+" };
    let a = dec.abs(); let dd = a.floor() as i64;
    let mm = ((a - dd as f64) * 60.0).floor() as i64;
    let ss = (((a - dd as f64) * 60.0 - mm as f64) * 60.0).round() as i64;
    format!("{}{:02}*{:02}:{:02}", sign, dd, mm, ss)
}

pub mod lx200 {
    pub fn slew_to(ra: f64, dec: f64) -> String {
        format!(":Sr{}#:Sd{}#:MS#", super::fmt_ra(ra), super::fmt_dec(dec))
    }
    pub fn sync_to(ra: f64, dec: f64) -> String {
        format!(":Sr{}#:Sd{}#:CM#", super::fmt_ra(ra), super::fmt_dec(dec))
    }
    pub fn park() -> &'static str { ":hP#" }
    pub fn unpark() -> &'static str { ":hU#" }
    pub fn abort_slew() -> &'static str { ":Q#" }
    pub fn track_sidereal() -> &'static str { ":TQ#" }
}

pub fn make_request(obj: &Object, exposure_seconds: f64, frames: i64, filter: &str) -> String {
    format!("{{\"object_id\":{},\"object_name\":\"{}\",\"ra_deg\":{},\"dec_deg\":{},\"exposure_seconds\":{},\"frames\":{},\"filter\":\"{}\",\"status\":\"pending_review\"}}",
        obj.id, obj.name, obj.ra_deg.unwrap_or(0.0), obj.dec_deg.unwrap_or(0.0),
        exposure_seconds, frames, filter)
}

pub fn fits_header(obj: &Object, exposure_s: f64, date_obs: &str) -> String {
    let card = |s: String| format!("{:<80}", &s[..s.len().min(80)]);
    let mut h = String::new();
    h += &card("SIMPLE  =                    T / conforms to FITS standard".into());
    h += &card("BITPIX  =                   16 / bits per pixel".into());
    h += &card("NAXIS   =                    2 / number of axes".into());
    h += &card(format!("OBJECT  = '{}'", obj.name));
    h += &card(format!("EXPTIME = {}", exposure_s));
    h += &card(format!("DATE-OBS= '{}'", date_obs));
    h += &card(format!("SOURCE  = '{}' / OOD catalog source", obj.source));
    h += &card("END".into());
    while h.len() % 2880 != 0 { h.push(' '); }
    h
}
