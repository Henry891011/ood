import json, socket

class _LX200:
    @staticmethod
    def _ra(ra_deg):
        h = ra_deg / 15.0; hh = int(h); mm = int((h-hh)*60); ss = ((h-hh)*60-mm)*60
        return f"{hh:02d}:{mm:02d}:{ss:04.1f}"
    @staticmethod
    def _dec(dec):
        sign = "-" if dec < 0 else "+"; a = abs(dec)
        dd = int(a); mm = int((a-dd)*60); ss = ((a-dd)*60-mm)*60
        return f"{sign}{dd:02d}*{mm:02d}:{ss:02.0f}"
    def slew_to(self, ra, dec): return f":Sr{self._ra(ra)}#:Sd{self._dec(dec)}#:MS#"
    def sync_to(self, ra, dec): return f":Sr{self._ra(ra)}#:Sd{self._dec(dec)}#:CM#"
    def park(self): return ":hP#"
    def unpark(self): return ":hU#"
    def abort_slew(self): return ":Q#"
    def get_ra(self): return ":GR#"
    def get_dec(self): return ":GD#"
    def track_sidereal(self): return ":TQ#"
lx200 = _LX200()

class IndiClient:
    """Minimal INDI client (mount slew + camera exposure, TCP 7624)."""
    def __init__(self, host="127.0.0.1", port=7624):
        self.host, self.port, self.sock = host, port, None
    def connect(self):
        self.sock = socket.create_connection((self.host, self.port), timeout=10)
        return self.send_xml("<getProperties version='1.7'/>")
    def disconnect(self):
        if self.sock: self.sock.close()
        self.sock = None
    def send_xml(self, xml):
        if not self.sock: return False
        self.sock.sendall(xml.encode()); return True
    def slew(self, device, ra_hours, dec_deg):
        return self.send_xml(
            f"<newNumberVector device='{device}' name='EQUATORIAL_EOD_COORD'>"
            f"<oneNumber name='RA'>{ra_hours}</oneNumber>"
            f"<oneNumber name='DEC'>{dec_deg}</oneNumber></newNumberVector>")
    def expose(self, camera, seconds):
        return self.send_xml(
            f"<newNumberVector device='{camera}' name='CCD_EXPOSURE'>"
            f"<oneNumber name='CCD_EXPOSURE_VALUE'>{seconds}</oneNumber></newNumberVector>")

def make_request(obj, exposure_seconds=60, frames=10, filter_name="Clear"):
    """ASTERIA observation request dict; imports as pending_review."""
    return {"object_id": obj.id, "object_name": obj.name,
            "ra_deg": obj.ra_deg or 0, "dec_deg": obj.dec_deg or 0,
            "exposure_seconds": exposure_seconds, "frames": frames,
            "filter": filter_name, "status": "pending_review"}

def request_json(obj, **kw): return json.dumps(make_request(obj, **kw))

def fits_header(obj, exposure_s, date_obs):
    def card(s): return s.ljust(80)[:80]
    h = "".join([card("SIMPLE  =                    T / conforms to FITS standard"),
                 card("BITPIX  =                   16 / bits per pixel"),
                 card("NAXIS   =                    2 / number of axes"),
                 card(f"OBJECT  = '{obj.name}'"),
                 card(f"EXPTIME = {exposure_s}"),
                 card(f"DATE-OBS= '{date_obs}'"),
                 card(f"SOURCE  = '{obj.source}' / OOD catalog source"),
                 card("END")])
    return h.ljust(((len(h) + 2879) // 2880) * 2880)
