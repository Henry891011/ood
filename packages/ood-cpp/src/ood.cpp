#include "ood/ood.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

namespace ood {
namespace {
std::vector<std::string> split_csv_line(const std::string& line) {
  std::vector<std::string> out; std::string cur; bool q = false;
  for (char c : line) {
    if (c == '"') q = !q;
    else if (c == ',' && !q) { out.push_back(cur); cur.clear(); }
    else cur += c;
  }
  out.push_back(cur); return out;
}
std::optional<double> to_num(const std::string& s) {
  if (s.empty()) return std::nullopt;
  try { return std::stod(s); } catch (...) { return std::nullopt; }
}
int col(const std::vector<std::string>& h, std::initializer_list<const char*> names) {
  for (auto n : names) for (size_t i = 0; i < h.size(); ++i) if (h[i] == n) return (int)i;
  return -1;
}
std::string get(const std::vector<std::string>& r, int i) {
  return (i >= 0 && i < (int)r.size()) ? r[i] : "";
}
}  // namespace

Catalog Catalog::load_csv(const std::string& path) {
  std::ifstream in(path); Catalog cat; std::string line;
  if (!std::getline(in, line)) return cat;
  auto h = split_csv_line(line);
  int c_id = col(h, {"id"}), c_name = col(h, {"name"}), c_cat = col(h, {"category"}),
      c_ra = col(h, {"ra_deg", "ra"}), c_dec = col(h, {"dec_deg", "dec", "declination"}),
      c_ep = col(h, {"coord_epoch"}), c_mag = col(h, {"visual_magnitude"}),
      c_dist = col(h, {"distance_pc"}), c_diam = col(h, {"diameter_km"}),
      c_src = col(h, {"source"}), c_url = col(h, {"source_url"});
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    auto r = split_csv_line(line); Object o;
    auto id = to_num(get(r, c_id)); o.id = id ? (int64_t)*id : 0;
    o.name = get(r, c_name); o.category = get(r, c_cat);
    o.ra_deg = to_num(get(r, c_ra)); o.dec_deg = to_num(get(r, c_dec));
    o.coord_epoch = get(r, c_ep); o.visual_magnitude = to_num(get(r, c_mag));
    o.distance_pc = to_num(get(r, c_dist)); o.diameter_km = to_num(get(r, c_diam));
    o.source = get(r, c_src); o.source_url = get(r, c_url);
    cat.objects.push_back(std::move(o));
  }
  return cat;
}
std::vector<Object> Catalog::by_category(const std::string& c) const {
  std::vector<Object> out;
  for (auto& o : objects) if (o.category == c) out.push_back(o);
  return out;
}
std::vector<Object> Catalog::brighter_than(double mag) const {
  std::vector<Object> out;
  for (auto& o : objects) if (o.visual_magnitude && *o.visual_magnitude <= mag) out.push_back(o);
  return out;
}
std::optional<Object> Catalog::find(const std::string& name) const {
  for (auto& o : objects) if (o.name == name) return o;
  return std::nullopt;
}
double angular_separation_deg(double ra1, double dec1, double ra2, double dec2) {
  double d1 = deg2rad(dec1), d2 = deg2rad(dec2), dra = deg2rad(ra1 - ra2);
  double c = std::sin(d1) * std::sin(d2) + std::cos(d1) * std::cos(d2) * std::cos(dra);
  return rad2deg(std::acos(std::clamp(c, -1.0, 1.0)));
}
std::vector<Object> Catalog::cone(double ra, double dec, double radius) const {
  std::vector<Object> out;
  for (auto& o : objects)
    if (o.ra_deg && o.dec_deg && angular_separation_deg(ra, dec, *o.ra_deg, *o.dec_deg) <= radius)
      out.push_back(o);
  return out;
}

double julian_date(double unix_seconds) { return unix_seconds / 86400.0 + 2440587.5; }
double gmst_deg(double unix_seconds) {
  double jd = julian_date(unix_seconds), t = (jd - 2451545.0) / 36525.0;
  double g = 280.46061837 + 360.98564736629 * (jd - 2451545.0)
           + 0.000387933 * t * t - t * t * t / 38710000.0;
  g = std::fmod(g, 360.0); if (g < 0) g += 360.0; return g;
}
AltAz radec_to_altaz(double ra, double dec, const Site& s, double unix_seconds) {
  double lst = gmst_deg(unix_seconds) + s.lon_deg;
  double ha = deg2rad(lst - ra), d = deg2rad(dec), lat = deg2rad(s.lat_deg);
  double alt = std::asin(std::sin(d) * std::sin(lat) + std::cos(d) * std::cos(lat) * std::cos(ha));
  double az = std::atan2(-std::sin(ha), std::tan(d) * std::cos(lat) - std::sin(lat) * std::cos(ha));
  double azd = rad2deg(az); if (azd < 0) azd += 360.0;
  return {rad2deg(alt), azd};
}
bool is_up(double ra, double dec, const Site& s, double t, double min_alt) {
  return radec_to_altaz(ra, dec, s, t).alt_deg >= min_alt;
}

namespace lx200 {
namespace {
std::string fmt_ra(double ra_deg) {
  double h = ra_deg / 15.0; int hh = (int)h, mm = (int)((h - hh) * 60);
  double ss = ((h - hh) * 60 - mm) * 60; char b[32];
  std::snprintf(b, sizeof b, "%02d:%02d:%04.1f", hh, mm, ss); return b;
}
std::string fmt_dec(double dec) {
  char sign = dec < 0 ? '-' : '+'; double a = std::fabs(dec);
  int dd = (int)a, mm = (int)((a - dd) * 60); double ss = ((a - dd) * 60 - mm) * 60;
  char b[32]; std::snprintf(b, sizeof b, "%c%02d*%02d:%02.0f", sign, dd, mm, ss); return b;
}
}  // namespace
std::string slew_to(double ra, double dec) {
  return ":Sr" + fmt_ra(ra) + "#:Sd" + fmt_dec(dec) + "#:MS#";
}
std::string sync_to(double ra, double dec) {
  return ":Sr" + fmt_ra(ra) + "#:Sd" + fmt_dec(dec) + "#:CM#";
}
std::string park() { return ":hP#"; }
std::string unpark() { return ":hU#"; }
std::string abort_slew() { return ":Q#"; }
std::string get_ra() { return ":GR#"; }
std::string get_dec() { return ":GD#"; }
std::string track_sidereal() { return ":TQ#"; }
}  // namespace lx200

IndiClient::IndiClient(std::string host, int port) : host_(std::move(host)), port_(port) {}
bool IndiClient::connect() {
  sock_ = ::socket(AF_INET, SOCK_STREAM, 0); if (sock_ < 0) return false;
  sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port_);
  inet_pton(AF_INET, host_.c_str(), &a.sin_addr);
  if (::connect(sock_, (sockaddr*)&a, sizeof a) < 0) { disconnect(); return false; }
  return send_xml("<getProperties version='1.7'/>");
}
void IndiClient::disconnect() { if (sock_ >= 0) ::close(sock_); sock_ = -1; }
bool IndiClient::send_xml(const std::string& xml) {
  if (sock_ < 0) return false;
  return ::send(sock_, xml.data(), xml.size(), 0) == (ssize_t)xml.size();
}
bool IndiClient::slew(const std::string& dev, double ra_h, double dec) {
  std::ostringstream x;
  x << "<newNumberVector device='" << dev << "' name='EQUATORIAL_EOD_COORD'>"
    << "<oneNumber name='RA'>" << ra_h << "</oneNumber>"
    << "<oneNumber name='DEC'>" << dec << "</oneNumber></newNumberVector>";
  return send_xml(x.str());
}
bool IndiClient::expose(const std::string& cam, double seconds) {
  std::ostringstream x;
  x << "<newNumberVector device='" << cam << "' name='CCD_EXPOSURE'>"
    << "<oneNumber name='CCD_EXPOSURE_VALUE'>" << seconds
    << "</oneNumber></newNumberVector>";
  return send_xml(x.str());
}

ObservationRequest make_request(const Object& o, double exposure_s, int frames) {
  return {o.id, o.name, o.ra_deg.value_or(0), o.dec_deg.value_or(0), exposure_s, frames, "Clear"};
}
std::string ObservationRequest::to_json() const {
  std::ostringstream j;
  j << "{\"object_id\":" << object_id << ",\"object_name\":\"" << object_name
    << "\",\"ra_deg\":" << ra_deg << ",\"dec_deg\":" << dec_deg
    << ",\"exposure_seconds\":" << exposure_seconds << ",\"frames\":" << frames
    << ",\"filter\":\"" << filter << "\",\"status\":\"pending_review\"}";
  return j.str();
}
std::string fits_header(const Object& o, double exposure_s, const std::string& date_obs) {
  auto card = [](const std::string& s) { std::string c = s; c.resize(80, ' '); return c; };
  std::string h;
  h += card("SIMPLE  =                    T / conforms to FITS standard");
  h += card("BITPIX  =                   16 / bits per pixel");
  h += card("NAXIS   =                    2 / number of axes");
  h += card("OBJECT  = '" + o.name + "'");
  h += card("EXPTIME = " + std::to_string(exposure_s));
  h += card("DATE-OBS= '" + date_obs + "'");
  h += card("SOURCE  = '" + o.source + "' / OOD catalog source");
  h += card("END");
  while (h.size() % 2880) h += ' ';
  return h;
}
}  // namespace ood
