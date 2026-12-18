use ood::*;
#[test]
fn basics() {
    assert!(angular_separation_deg(0.0, 0.0, 0.0, 0.0) < 1e-9);
    assert!((angular_separation_deg(0.0, 0.0, 90.0, 0.0) - 90.0).abs() < 1e-6);
    let g = gmst_deg(1766000000.0);
    assert!((0.0..360.0).contains(&g));
    assert!(lx200::slew_to(83.633, 22.0145).starts_with(":Sr05:34:"));
    let cat = Catalog::from_csv(
        "id,name,category,ra_deg,dec_deg,coord_epoch,visual_magnitude,source\n\
         1,90377 Sedna,tno,54,5,J2000,20.5,JPL SBDB\n\
         2,51 Peg b,exoplanet,344.37,20.77,J2000,5.49,NASA Exoplanet Archive\n");
    assert_eq!(cat.objects.len(), 2);
    assert_eq!(cat.find("90377 Sedna").unwrap().source, "JPL SBDB");
    assert_eq!(cat.brighter_than(10.0).len(), 1);
    assert_eq!(cat.cone(54.0, 5.0, 1.0).len(), 1);
    assert!(make_request(&cat.objects[0], 60.0, 10, "Clear").contains("pending_review"));
    assert_eq!(fits_header(&cat.objects[0], 60.0, "2026-12-18T00:00:00").len() % 2880, 0);
}
