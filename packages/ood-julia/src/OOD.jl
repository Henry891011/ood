"""
OOD — Julia package for the Observed Objects Database.
Catalog access, sky math, telescope control. Stdlib only.
Telescope results import as pending_review; never overwrite catalog values.
"""
module OOD

export Object, Catalog, load_csv, by_category, brighter_than, find_object, cone,
       angular_separation_deg, Site, julian_date, gmst_deg, radec_to_altaz, is_up,
       lx200_slew, lx200_park, make_request, fits_header

struct Object
    id::Int
    name::String
    category::String
    ra_deg::Union{Float64,Nothing}
    dec_deg::Union{Float64,Nothing}
    coord_epoch::String
    visual_magnitude::Union{Float64,Nothing}
    source::String
end

struct Catalog
    objects::Vector{Object}
end
Base.length(c::Catalog) = length(c.objects)

_num(s) = (s == "" || s === nothing) ? nothing : tryparse(Float64, s)

function load_csv(path::AbstractString)
    lines = readlines(path)
    header = split(lines[1], ',')
    idx(name) = findfirst(==(name), header)
    objs = Object[]
    for line in lines[2:end]
        isempty(line) && continue
        r = split(line, ',')
        getc(name) = (i = idx(name); i === nothing || i > length(r)) ? "" : r[i]
        push!(objs, Object(something(_num(getc("id")), 0) |> Int, getc("name"),
              getc("category"), _num(getc("ra_deg")), _num(getc("dec_deg")),
              getc("coord_epoch"), _num(getc("visual_magnitude")), getc("source")))
    end
    Catalog(objs)
end

by_category(c::Catalog, category) = filter(o -> o.category == category, c.objects)
brighter_than(c::Catalog, mag) =
    filter(o -> o.visual_magnitude !== nothing && o.visual_magnitude <= mag, c.objects)
find_object(c::Catalog, name) = (i = findfirst(o -> o.name == name, c.objects);
                                 i === nothing ? nothing : c.objects[i])

angular_separation_deg(ra1, dec1, ra2, dec2) = rad2deg(acos(clamp(
    sind(dec1)*sind(dec2) + cosd(dec1)*cosd(dec2)*cosd(ra1-ra2), -1, 1)))

cone(c::Catalog, ra, dec, radius) = filter(o -> o.ra_deg !== nothing &&
    angular_separation_deg(ra, dec, o.ra_deg, o.dec_deg) <= radius, c.objects)

struct Site
    lat_deg::Float64
    lon_deg::Float64
    elevation_m::Float64
end
Site(lat, lon) = Site(lat, lon, 0.0)

julian_date(unix_seconds = time()) = unix_seconds / 86400 + 2440587.5

function gmst_deg(unix_seconds = time())
    jd = julian_date(unix_seconds); t = (jd - 2451545.0) / 36525.0
    mod(280.46061837 + 360.98564736629*(jd - 2451545.0) +
        0.000387933*t^2 - t^3/38710000.0, 360)
end

function radec_to_altaz(ra_deg, dec_deg, site::Site, unix_seconds = time())
    lst = gmst_deg(unix_seconds) + site.lon_deg
    ha = deg2rad(lst - ra_deg); d = deg2rad(dec_deg); lat = deg2rad(site.lat_deg)
    alt = asin(sin(d)*sin(lat) + cos(d)*cos(lat)*cos(ha))
    az = atan(-sin(ha), tan(d)*cos(lat) - sin(lat)*cos(ha))
    (alt_deg = rad2deg(alt), az_deg = mod(rad2deg(az), 360))
end

is_up(ra, dec, site, t = time(); min_alt_deg = 20.0) =
    radec_to_altaz(ra, dec, site, t).alt_deg >= min_alt_deg

_fmt_ra(ra) = (h = ra/15; hh = floor(Int, h); mm = floor(Int, (h-hh)*60);
               ss = ((h-hh)*60-mm)*60; string(lpad(hh,2,'0'), ":", lpad(mm,2,'0'), ":",
               lpad(round(ss, digits=1), 4, '0')))
_fmt_dec(dec) = (sign = dec < 0 ? "-" : "+"; a = abs(dec); dd = floor(Int, a);
                 mm = floor(Int, (a-dd)*60); ss = round(Int, ((a-dd)*60-mm)*60);
                 string(sign, lpad(dd,2,'0'), "*", lpad(mm,2,'0'), ":", lpad(ss,2,'0')))

lx200_slew(ra_deg, dec_deg) = ":Sr$(_fmt_ra(ra_deg))#:Sd$(_fmt_dec(dec_deg))#:MS#"
lx200_park() = ":hP#"

make_request(o::Object; exposure_seconds = 60, frames = 10, filter = "Clear") =
    """{"object_id":$(o.id),"object_name":"$(o.name)","ra_deg":$(something(o.ra_deg,0)),"dec_deg":$(something(o.dec_deg,0)),"exposure_seconds":$exposure_seconds,"frames":$frames,"filter":"$filter","status":"pending_review"}"""

function fits_header(o::Object, exposure_s, date_obs)
    card(s) = rpad(s[1:min(end,80)], 80)
    h = join([card("SIMPLE  =                    T / conforms to FITS standard"),
              card("BITPIX  =                   16 / bits per pixel"),
              card("NAXIS   =                    2 / number of axes"),
              card("OBJECT  = '$(o.name)'"), card("EXPTIME = $exposure_s"),
              card("DATE-OBS= '$date_obs'"),
              card("SOURCE  = '$(o.source)' / OOD catalog source"), card("END")])
    h * repeat(" ", ceil(Int, length(h)/2880)*2880 - length(h))
end

end # module
