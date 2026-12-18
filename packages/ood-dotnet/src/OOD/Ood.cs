// OOD — C# package for the Observed Objects Database.
// Catalog access, sky math, telescope control (LX200 + ASCOM Alpaca REST).
// Telescope results import as pending_review; never overwrite catalog values.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net.Http;
using System.Text;
using System.Threading.Tasks;

namespace OOD
{
    public class OodObject
    {
        public long Id; public string Name = ""; public string Category = "";
        public double? RaDeg; public double? DecDeg; public string CoordEpoch = "";
        public double? VisualMagnitude; public string Source = "";
    }

    public struct Site
    {
        public double LatDeg, LonDeg, ElevationM;
        public Site(double lat, double lon, double elev = 0) { LatDeg = lat; LonDeg = lon; ElevationM = elev; }
    }

    public class Catalog
    {
        public List<OodObject> Objects = new();
        static double? Num(string s) =>
            double.TryParse(s, NumberStyles.Any, CultureInfo.InvariantCulture, out var v) ? v : null;

        public static Catalog FromCsv(string text)
        {
            var lines = text.Split('\n', StringSplitOptions.RemoveEmptyEntries);
            var header = lines[0].Trim().Split(',');
            string Get(string[] r, string n)
            {
                int i = Array.IndexOf(header, n);
                return i >= 0 && i < r.Length ? r[i].Trim() : "";
            }
            var cat = new Catalog();
            foreach (var line in lines.Skip(1))
            {
                var r = line.Split(',');
                cat.Objects.Add(new OodObject
                {
                    Id = (long)(Num(Get(r, "id")) ?? 0), Name = Get(r, "name"),
                    Category = Get(r, "category"), RaDeg = Num(Get(r, "ra_deg")),
                    DecDeg = Num(Get(r, "dec_deg")), CoordEpoch = Get(r, "coord_epoch"),
                    VisualMagnitude = Num(Get(r, "visual_magnitude")), Source = Get(r, "source"),
                });
            }
            return cat;
        }
        public static Catalog LoadCsv(string path) => FromCsv(File.ReadAllText(path));
        public List<OodObject> ByCategory(string c) => Objects.Where(o => o.Category == c).ToList();
        public List<OodObject> BrighterThan(double mag) =>
            Objects.Where(o => o.VisualMagnitude <= mag).ToList();
        public OodObject? Find(string name) => Objects.FirstOrDefault(o => o.Name == name);
        public List<OodObject> Cone(double ra, double dec, double radius) =>
            Objects.Where(o => o.RaDeg.HasValue && o.DecDeg.HasValue &&
                Sky.AngularSeparationDeg(ra, dec, o.RaDeg.Value, o.DecDeg.Value) <= radius).ToList();
    }

    public static class Sky
    {
        public static double AngularSeparationDeg(double ra1, double dec1, double ra2, double dec2)
        {
            double d = Math.PI / 180;
            double c = Math.Sin(dec1*d)*Math.Sin(dec2*d) +
                       Math.Cos(dec1*d)*Math.Cos(dec2*d)*Math.Cos((ra1-ra2)*d);
            return Math.Acos(Math.Clamp(c, -1, 1)) / d;
        }
        public static double JulianDate(double unixSeconds) => unixSeconds / 86400 + 2440587.5;
        public static double GmstDeg(double unixSeconds)
        {
            double jd = JulianDate(unixSeconds), t = (jd - 2451545.0) / 36525.0;
            double g = 280.46061837 + 360.98564736629*(jd - 2451545.0)
                     + 0.000387933*t*t - t*t*t/38710000.0;
            return ((g % 360) + 360) % 360;
        }
        public static (double AltDeg, double AzDeg) RadecToAltAz(
            double ra, double dec, Site site, double unixSeconds)
        {
            double lst = GmstDeg(unixSeconds) + site.LonDeg, d = Math.PI / 180;
            double ha = (lst - ra)*d, dd = dec*d, lat = site.LatDeg*d;
            double alt = Math.Asin(Math.Sin(dd)*Math.Sin(lat) + Math.Cos(dd)*Math.Cos(lat)*Math.Cos(ha));
            double az = Math.Atan2(-Math.Sin(ha), Math.Tan(dd)*Math.Cos(lat) - Math.Sin(lat)*Math.Cos(ha));
            return (alt/d, ((az/d) % 360 + 360) % 360);
        }
        public static bool IsUp(double ra, double dec, Site site, double unixSeconds, double minAlt = 20) =>
            RadecToAltAz(ra, dec, site, unixSeconds).AltDeg >= minAlt;
    }

    public static class Lx200
    {
        static string FmtRa(double ra)
        {
            double h = ra/15; int hh = (int)h, mm = (int)((h-hh)*60);
            double ss = ((h-hh)*60-mm)*60;
            return $"{hh:00}:{mm:00}:{ss:00.0}";
        }
        static string FmtDec(double dec)
        {
            string sign = dec < 0 ? "-" : "+"; double a = Math.Abs(dec);
            int dd = (int)a, mm = (int)((a-dd)*60);
            double ss = Math.Round(((a-dd)*60-mm)*60);
            return $"{sign}{dd:00}*{mm:00}:{ss:00}";
        }
        public static string SlewTo(double ra, double dec) => $":Sr{FmtRa(ra)}#:Sd{FmtDec(dec)}#:MS#";
        public static string SyncTo(double ra, double dec) => $":Sr{FmtRa(ra)}#:Sd{FmtDec(dec)}#:CM#";
        public static string Park() => ":hP#";
        public static string Unpark() => ":hU#";
        public static string AbortSlew() => ":Q#";
        public static string TrackSidereal() => ":TQ#";
    }

    /// ASCOM Alpaca REST client — the native Windows telescope standard.
    public class AlpacaClient
    {
        readonly HttpClient _http = new();
        readonly string _base; int _txn;
        public AlpacaClient(string host = "localhost", int port = 11111)
            => _base = $"http://{host}:{port}/api/v1";
        async Task<string> Put(string path, Dictionary<string,string> form)
        {
            form["ClientID"] = "1"; form["ClientTransactionID"] = (++_txn).ToString();
            var resp = await _http.PutAsync(_base + path, new FormUrlEncodedContent(form));
            return await resp.Content.ReadAsStringAsync();
        }
        public Task<string> SlewTelescopeAsync(int device, double raHours, double decDeg) =>
            Put($"/telescope/{device}/slewtocoordinatesasync", new()
            {
                ["RightAscension"] = raHours.ToString(CultureInfo.InvariantCulture),
                ["Declination"] = decDeg.ToString(CultureInfo.InvariantCulture),
            });
        public Task<string> ParkAsync(int device) => Put($"/telescope/{device}/park", new());
        public Task<string> StartExposureAsync(int camera, double seconds, bool light = true) =>
            Put($"/camera/{camera}/startexposure", new()
            {
                ["Duration"] = seconds.ToString(CultureInfo.InvariantCulture),
                ["Light"] = light.ToString().ToLower(),
            });
    }

    public static class Asteria
    {
        public static string MakeRequest(OodObject o, double exposureSeconds = 60,
                                         int frames = 10, string filter = "Clear") =>
            $"{{\"object_id\":{o.Id},\"object_name\":\"{o.Name}\",\"ra_deg\":{o.RaDeg ?? 0}," +
            $"\"dec_deg\":{o.DecDeg ?? 0},\"exposure_seconds\":{exposureSeconds}," +
            $"\"frames\":{frames},\"filter\":\"{filter}\",\"status\":\"pending_review\"}}";

        public static string FitsHeader(OodObject o, double exposureS, string dateObs)
        {
            string Card(string s) => s.PadRight(80)[..80];
            var sb = new StringBuilder();
            sb.Append(Card("SIMPLE  =                    T / conforms to FITS standard"));
            sb.Append(Card("BITPIX  =                   16 / bits per pixel"));
            sb.Append(Card("NAXIS   =                    2 / number of axes"));
            sb.Append(Card($"OBJECT  = '{o.Name}'"));
            sb.Append(Card($"EXPTIME = {exposureS}"));
            sb.Append(Card($"DATE-OBS= '{dateObs}'"));
            sb.Append(Card($"SOURCE  = '{o.Source}' / OOD catalog source"));
            sb.Append(Card("END"));
            while (sb.Length % 2880 != 0) sb.Append(' ');
            return sb.ToString();
        }
    }
}
