#' ood: Observed Objects Database catalog, sky math, telescope control
#'
#' Load OOD exports, search them, compute Alt/Az, build LX200 commands,
#' and emit ASTERIA observation requests. Every row names its source.
#' Telescope results import as pending_review; never overwrite catalog values.
#' @keywords internal
"_PACKAGE"

#' Load an OOD catalog CSV (or .csv.gz) export
#' @param path Path to catalog CSV.
#' @return data.frame of objects.
#' @export
ood_load_csv <- function(path) {
  utils::read.csv(path, stringsAsFactors = FALSE)
}

#' @export
ood_by_category <- function(cat, category) cat[cat$category == category, , drop = FALSE]

#' @export
ood_brighter_than <- function(cat, mag) {
  cat[!is.na(cat$visual_magnitude) & cat$visual_magnitude <= mag, , drop = FALSE]
}

#' @export
ood_find <- function(cat, name) {
  hit <- cat[cat$name == name, , drop = FALSE]
  if (nrow(hit) == 0) NULL else hit[1, , drop = FALSE]
}

#' Angular separation in degrees
#' @export
ood_angular_separation <- function(ra1, dec1, ra2, dec2) {
  d <- pi / 180
  c <- sin(dec1*d)*sin(dec2*d) + cos(dec1*d)*cos(dec2*d)*cos((ra1-ra2)*d)
  acos(pmax(-1, pmin(1, c))) / d
}

#' Cone search around RA/Dec (degrees)
#' @export
ood_cone <- function(cat, ra_deg, dec_deg, radius_deg) {
  sep <- ood_angular_separation(ra_deg, dec_deg, cat$ra_deg, cat$dec_deg)
  cat[!is.na(sep) & sep <= radius_deg, , drop = FALSE]
}

#' Julian date from Unix seconds
#' @export
ood_julian_date <- function(unix_seconds = as.numeric(Sys.time())) {
  unix_seconds / 86400 + 2440587.5
}

#' Greenwich Mean Sidereal Time, degrees
#' @export
ood_gmst <- function(unix_seconds = as.numeric(Sys.time())) {
  jd <- ood_julian_date(unix_seconds); t <- (jd - 2451545.0) / 36525.0
  g <- 280.46061837 + 360.98564736629 * (jd - 2451545.0) +
       0.000387933 * t^2 - t^3 / 38710000.0
  g %% 360
}

#' RA/Dec (degrees) to Alt/Az (degrees) for a site
#' @param lat_deg,lon_deg Site latitude/longitude, degrees (east positive).
#' @export
ood_radec_to_altaz <- function(ra_deg, dec_deg, lat_deg, lon_deg,
                               unix_seconds = as.numeric(Sys.time())) {
  lst <- ood_gmst(unix_seconds) + lon_deg
  d <- pi / 180; ha <- (lst - ra_deg) * d; dec <- dec_deg * d; lat <- lat_deg * d
  alt <- asin(sin(dec)*sin(lat) + cos(dec)*cos(lat)*cos(ha))
  az <- atan2(-sin(ha), tan(dec)*cos(lat) - sin(lat)*cos(ha))
  list(alt_deg = alt / d, az_deg = (az / d) %% 360)
}

#' Is the target above min_alt_deg?
#' @export
ood_is_up <- function(ra_deg, dec_deg, lat_deg, lon_deg,
                      unix_seconds = as.numeric(Sys.time()), min_alt_deg = 20) {
  ood_radec_to_altaz(ra_deg, dec_deg, lat_deg, lon_deg, unix_seconds)$alt_deg >= min_alt_deg
}

.fmt_ra <- function(ra_deg) {
  h <- ra_deg / 15; hh <- floor(h); mm <- floor((h - hh) * 60)
  ss <- ((h - hh) * 60 - mm) * 60
  sprintf("%02d:%02d:%04.1f", hh, mm, ss)
}
.fmt_dec <- function(dec) {
  sign <- if (dec < 0) "-" else "+"; a <- abs(dec)
  dd <- floor(a); mm <- floor((a - dd) * 60); ss <- ((a - dd) * 60 - mm) * 60
  sprintf("%s%02d*%02d:%02.0f", sign, dd, mm, ss)
}

#' LX200 slew command string (Meade / OnStep mounts)
#' @export
ood_lx200_slew <- function(ra_deg, dec_deg) {
  paste0(":Sr", .fmt_ra(ra_deg), "#:Sd", .fmt_dec(dec_deg), "#:MS#")
}

#' @export
ood_lx200_park <- function() ":hP#"

#' ASTERIA observation request as JSON string (pending_review)
#' @param obj One-row data.frame from ood_find().
#' @export
ood_make_request <- function(obj, exposure_seconds = 60, frames = 10, filter = "Clear") {
  sprintf(paste0('{"object_id":%d,"object_name":"%s","ra_deg":%s,"dec_deg":%s,',
                 '"exposure_seconds":%s,"frames":%d,"filter":"%s","status":"pending_review"}'),
          obj$id, obj$name, obj$ra_deg, obj$dec_deg, exposure_seconds, frames, filter)
}

#' Minimal FITS header (2880-byte blocks)
#' @export
ood_fits_header <- function(obj, exposure_s, date_obs) {
  card <- function(s) sprintf("%-80s", substr(s, 1, 80))
  h <- paste0(card("SIMPLE  =                    T / conforms to FITS standard"),
              card("BITPIX  =                   16 / bits per pixel"),
              card("NAXIS   =                    2 / number of axes"),
              card(sprintf("OBJECT  = '%s'", obj$name)),
              card(sprintf("EXPTIME = %s", exposure_s)),
              card(sprintf("DATE-OBS= '%s'", date_obs)),
              card(sprintf("SOURCE  = '%s' / OOD catalog source", obj$source)),
              card("END"))
  paste0(h, strrep(" ", ceiling(nchar(h) / 2880) * 2880 - nchar(h)))
}

#' Search catalog by text/category/magnitude
#' @export
ood_search <- function(cat, text = NULL, category = NULL, max_mag = NULL) {
  out <- cat
  if (!is.null(text)) out <- out[grepl(text, out$name, ignore.case = TRUE), , drop = FALSE]
  if (!is.null(category)) out <- out[out$category == category, , drop = FALSE]
  if (!is.null(max_mag)) out <- out[!is.na(out$visual_magnitude) & out$visual_magnitude <= max_mag, , drop = FALSE]
  out
}

#' Crossmatch RA/Dec rows against catalog; returns matches + separations (arcsec)
#' @export
ood_crossmatch <- function(cat, ra_deg, dec_deg, radius_arcsec = 60) {
  do.call(rbind, lapply(seq_along(ra_deg), function(i) {
    sep <- ood_angular_separation(ra_deg[i], dec_deg[i], cat$ra_deg, cat$dec_deg) * 3600
    j <- which.min(sep)
    if (length(j) == 0 || is.na(sep[j]) || sep[j] > radius_arcsec)
      data.frame(ra_deg = ra_deg[i], dec_deg = dec_deg[i], match_name = NA,
                 separation_arcsec = NA, stringsAsFactors = FALSE)
    else
      data.frame(ra_deg = ra_deg[i], dec_deg = dec_deg[i], match_name = cat$name[j],
                 separation_arcsec = sep[j], stringsAsFactors = FALSE)
  }))
}

#' BibTeX citation for a catalog snapshot (DOI not yet minted)
#' @export
ood_bibtex <- function(snapshot_date = "2026-12-17", row_count = NULL) {
  sprintf("@misc{ood_catalog,\n  title = {Observed Objects Database (OOD)},\n  author = {{OOD Project}},\n  year = {%s},\n  note = {Snapshot %s%s. DOI not yet minted},\n  url = {https://infillslab.data.blog}\n}",
          substr(snapshot_date, 1, 4), snapshot_date,
          if (is.null(row_count)) "" else sprintf(", %d rows", row_count))
}
