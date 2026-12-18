"""oodpy — Python package for the Observed Objects Database (OOD).

Catalog access, sky math, telescope control commands, ASTERIA requests.
Dependency-free core (stdlib only); pandas/Astropy used only if installed.
Telescope results import as pending_review; never overwrite catalog values.
"""
from .catalog import Catalog, Object, angular_separation_deg
from .sky import Site, julian_date, gmst_deg, radec_to_altaz, is_up
from .telescope import lx200, IndiClient, make_request, fits_header
from .research import search, cone, crossmatch, crossmatch_csv, to_table, to_astropy, bibtex, votable

__version__ = "0.1.0"
__all__ = ["Catalog", "Object", "angular_separation_deg", "Site", "julian_date",
           "gmst_deg", "radec_to_altaz", "is_up", "lx200", "IndiClient",
           "make_request", "fits_header", "search", "cone", "crossmatch", "crossmatch_csv", "to_table", "to_astropy", "bibtex", "votable"]
