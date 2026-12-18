import math, time
from dataclasses import dataclass

@dataclass
class Site:
    lat_deg: float
    lon_deg: float
    elevation_m: float = 0.0

def julian_date(unix_seconds=None):
    return (time.time() if unix_seconds is None else unix_seconds) / 86400.0 + 2440587.5

def gmst_deg(unix_seconds=None):
    jd = julian_date(unix_seconds); t = (jd - 2451545.0) / 36525.0
    g = 280.46061837 + 360.98564736629 * (jd - 2451545.0) + 0.000387933*t*t - t**3/38710000.0
    return g % 360.0

def radec_to_altaz(ra_deg, dec_deg, site, unix_seconds=None):
    lst = gmst_deg(unix_seconds) + site.lon_deg
    ha, d, lat = map(math.radians, (lst - ra_deg, dec_deg, site.lat_deg))
    alt = math.asin(math.sin(d)*math.sin(lat) + math.cos(d)*math.cos(lat)*math.cos(ha))
    az = math.atan2(-math.sin(ha), math.tan(d)*math.cos(lat) - math.sin(lat)*math.cos(ha))
    return math.degrees(alt), math.degrees(az) % 360.0

def is_up(ra_deg, dec_deg, site, unix_seconds=None, min_alt_deg=20.0):
    return radec_to_altaz(ra_deg, dec_deg, site, unix_seconds)[0] >= min_alt_deg
