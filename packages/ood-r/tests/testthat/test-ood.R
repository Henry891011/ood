test_that("separation, GMST, LX200, request", {
  expect_lt(ood_angular_separation(0, 0, 0, 0), 1e-9)
  expect_equal(ood_angular_separation(0, 0, 90, 0), 90, tolerance = 1e-6)
  g <- ood_gmst(1766000000); expect_gte(g, 0); expect_lt(g, 360)
  expect_true(startsWith(ood_lx200_slew(83.633, 22.0145), ":Sr05:34:"))
  cat <- data.frame(id = 1, name = "90377 Sedna", category = "tno",
                    ra_deg = 54, dec_deg = 5, visual_magnitude = 20.5,
                    source = "JPL SBDB", stringsAsFactors = FALSE)
  expect_equal(nrow(ood_cone(cat, 54, 5, 1)), 1)
  expect_true(grepl("pending_review", ood_make_request(ood_find(cat, "90377 Sedna"))))
  expect_equal(nchar(ood_fits_header(cat[1, ], 60, "2026-12-18T00:00:00")) %% 2880, 0)
})
