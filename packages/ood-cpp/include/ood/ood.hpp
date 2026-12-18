// ood-cpp — C++ package for the Observed Objects Database (OOD)
// Dependency-free C++17. Catalog access, sky math, telescope control commands,
// and ASTERIA observation requests. Telescope data never overwrites catalog
// values; results return as pending_review for Henry's approval.
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ood {

inline constexpr double kPi = 3.14159265358979323846;
inline double deg2rad(double d) { return d * kPi / 180.0; }
inline double rad2deg(double r) { return r * 180.0 / kPi; }

// ---------- Catalog ----------
struct Object {
  int64_t id = 0;
  std::string name;
  std::string category;            // asteroid, exoplanet, tno, supernova, ...
  std::optional<double> ra_deg;    // J2000 unless coord_epoch says otherwise
  std::optional<double> dec_deg;
  std::string coord_epoch;         // e.g. "J2000"
  std::optional<double> visual_magnitude;
  std::optional<double> distance_pc;
  std::optional<double> diameter_km;
  std::string source;              // every row names its source
  std::string source_url;
};

struct Catalog {
  std::vector<Object> objects;
  // Load an OOD CSV export (header row required; unknown columns ignored).
  static Catalog load_csv(const std::string& path);
  std::vector<Object> by_category(const std::string& category) const;
  std::vector<Object> brighter_than(double mag) const;
  std::optional<Object> find(const std::string& name) const;
  // Cone search: objects within radius_deg of (ra_deg, dec_deg).
  std::vector<Object> cone(double ra_deg, double dec_deg, double radius_deg) const;
};

double angular_separation_deg(double ra1, double dec1, double ra2, double dec2);

// ---------- Sky math ----------
struct AltAz { double alt_deg; double az_deg; };
struct Site { double lat_deg; double lon_deg; double elevation_m = 0; };

// Julian date from Unix time; GMST in degrees; RA/Dec -> Alt/Az.
double julian_date(double unix_seconds);
double gmst_deg(double unix_seconds);
AltAz radec_to_altaz(double ra_deg, double dec_deg, const Site& site, double unix_seconds);
bool is_up(double ra_deg, double dec_deg, const Site& site, double unix_seconds,
           double min_alt_deg = 20.0);

// ---------- Telescope control ----------
// LX200 command builders (Meade protocol; also OnStep, many mounts).
// Send the returned string over serial/TCP to the mount.
namespace lx200 {
std::string slew_to(double ra_deg, double dec_deg);   // :Sr..# :Sd..# :MS#
std::string sync_to(double ra_deg, double dec_deg);   // after plate solve
std::string park();
std::string unpark();
std::string abort_slew();
std::string get_ra();    // :GR#
std::string get_dec();   // :GD#
std::string track_sidereal();
}  // namespace lx200

// INDI: connect to an INDI server (default localhost:7624) and send XML.
// Minimal client: enough to set mount target coordinates and camera exposure.
class IndiClient {
 public:
  IndiClient(std::string host = "127.0.0.1", int port = 7624);
  bool connect();
  void disconnect();
  bool send_xml(const std::string& xml);
  bool slew(const std::string& device, double ra_hours, double dec_deg);
  bool expose(const std::string& camera, double seconds);
 private:
  std::string host_; int port_; int sock_ = -1;
};

// ---------- ASTERIA observation requests ----------
// Matches OOD observation_request / observation_result. Results import as
// pending_review; nothing overwrites catalog values without Henry's review.
struct ObservationRequest {
  int64_t object_id;
  std::string object_name;
  double ra_deg, dec_deg;
  double exposure_seconds = 60;
  int frames = 10;
  std::string filter = "Clear";
  std::string to_json() const;
};
ObservationRequest make_request(const Object& obj, double exposure_s = 60, int frames = 10);

// Minimal FITS header writer (2880-byte blocks) for saved frames.
std::string fits_header(const Object& obj, double exposure_s, const std::string& date_obs);

}  // namespace ood
