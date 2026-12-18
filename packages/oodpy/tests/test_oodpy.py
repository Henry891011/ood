import math, os, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "src"))
from oodpy import Catalog, Site, angular_separation_deg, gmst_deg, lx200, make_request, fits_header

def test_all():
    assert angular_separation_deg(0, 0, 0, 0) < 1e-9
    assert abs(angular_separation_deg(0, 0, 90, 0) - 90) < 1e-6
    assert 0 <= gmst_deg(1766000000) < 360
    assert lx200.slew_to(83.633, 22.0145).startswith(":Sr05:34:")
    with tempfile.NamedTemporaryFile("w", suffix=".csv", delete=False) as f:
        f.write("id,name,category,ra_deg,dec_deg,coord_epoch,visual_magnitude,source\n"
                "1,90377 Sedna,tno,54,5,J2000,20.5,JPL SBDB\n"
                "2,51 Peg b,exoplanet,344.37,20.77,J2000,5.49,NASA Exoplanet Archive\n")
        path = f.name
    cat = Catalog.load_csv(path)
    assert len(cat) == 2 and cat.find("90377 Sedna").source == "JPL SBDB"
    assert len(cat.brighter_than(10)) == 1 and len(cat.cone(54, 5, 1)) == 1
    req = make_request(cat.find("90377 Sedna"))
    assert req["status"] == "pending_review"
    assert len(fits_header(cat.objects[0], 60, "2026-12-18T00:00:00")) % 2880 == 0
    print("all tests passed")

if __name__ == "__main__":
    test_all()
