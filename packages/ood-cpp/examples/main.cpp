// Usage: ood_example catalog.csv [object-name]
// Loads an OOD export, prints bright targets up tonight (Detroit), and the
// LX200 slew command + ASTERIA request JSON for the named object.
#include "ood/ood.hpp"
#include <ctime>
#include <iostream>
int main(int argc, char** argv) {
  if (argc < 2) { std::cout << "usage: ood_example catalog.csv [name]\n"; return 1; }
  auto cat = ood::Catalog::load_csv(argv[1]);
  std::cout << "Loaded " << cat.objects.size() << " OOD rows\n";
  ood::Site detroit{42.33, -83.05, 190};
  double now = (double)std::time(nullptr);
  int shown = 0;
  for (auto& o : cat.brighter_than(10.0)) {
    if (o.ra_deg && o.dec_deg && ood::is_up(*o.ra_deg, *o.dec_deg, detroit, now) && shown < 10) {
      auto aa = ood::radec_to_altaz(*o.ra_deg, *o.dec_deg, detroit, now);
      std::cout << o.name << " (" << o.category << ") mag " << o.visual_magnitude.value_or(99)
                << " alt " << aa.alt_deg << " az " << aa.az_deg << " src " << o.source << "\n";
      ++shown;
    }
  }
  if (argc > 2) {
    if (auto o = cat.find(argv[2]); o && o->ra_deg && o->dec_deg) {
      std::cout << "LX200 slew: " << ood::lx200::slew_to(*o->ra_deg, *o->dec_deg) << "\n";
      std::cout << "ASTERIA request: " << ood::make_request(*o).to_json() << "\n";
    } else std::cout << "Not found / no coordinates: " << argv[2] << "\n";
  }
}
