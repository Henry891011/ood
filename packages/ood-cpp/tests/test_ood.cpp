#include "ood/ood.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main() {
  // Sedna-ish separation sanity + GMST range + LX200 format + request JSON.
  assert(ood::angular_separation_deg(0, 0, 0, 0) < 1e-9);
  assert(std::fabs(ood::angular_separation_deg(0, 0, 90, 0) - 90) < 1e-6);
  double g = ood::gmst_deg(1766000000); assert(g >= 0 && g < 360);
  auto cmd = ood::lx200::slew_to(83.633, 22.0145);  // Crab Nebula
  assert(cmd.rfind(":Sr05:34:", 0) == 0);
  ood::Object o; o.id = 1; o.name = "90377 Sedna"; o.ra_deg = 54.0; o.dec_deg = 5.0;
  auto req = ood::make_request(o);
  assert(req.to_json().find("pending_review") != std::string::npos);
  assert(ood::fits_header(o, 60, "2026-12-18T00:00:00").size() % 2880 == 0);
  std::cout << "all tests passed\n";
}
