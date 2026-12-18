using OOD, Test
@test angular_separation_deg(0,0,0,0) < 1e-9
@test angular_separation_deg(0,0,90,0) ≈ 90 atol=1e-6
@test 0 <= gmst_deg(1766000000) < 360
@test startswith(lx200_slew(83.633, 22.0145), ":Sr05:34:")
o = Object(1, "90377 Sedna", "tno", 54.0, 5.0, "J2000", 20.5, "JPL SBDB")
@test occursin("pending_review", make_request(o))
@test length(fits_header(o, 60, "2026-12-18T00:00:00")) % 2880 == 0
println("all tests passed")
