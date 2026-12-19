// OOD REST API — Cloudflare Worker (free tier). Read-only.
// Data: D1 table `objects` loaded from catalog snapshot (see load script).
// Endpoints: /v1/health /v1/objects?name=&category=&limit= /v1/objects/:id
//            /v1/cone?ra=&dec=&radius_deg=&limit=  (exact haversine filter in SQL approx + JS refine)
const MAX_LIMIT = 1000;
function json(data, status=200){return new Response(JSON.stringify(data),{status,headers:{"content-type":"application/json","access-control-allow-origin":"*","cache-control":"public, max-age=300"}});}
function lim(u){const n=parseInt(u.searchParams.get("limit")||"100",10);return Math.min(Math.max(isNaN(n)?100:n,1),MAX_LIMIT);}
export default { async fetch(req, env){
  const u=new URL(req.url);
  if(req.method!=="GET") return json({error:"read-only API"},405);
  if(u.pathname==="/v1/health"){const r=await env.DB.prepare("SELECT COUNT(*) c FROM objects").first();return json({status:"ok",rows:r.c,source:"Observed Objects Database",doi:"10.5281/zenodo.25399593"});}
  if(u.pathname==="/v1/objects"){
    const name=u.searchParams.get("name"), cat=u.searchParams.get("category");
    let q="SELECT * FROM objects WHERE merged_into_id IS NULL", args=[];
    if(name){q+=" AND name LIKE ?";args.push("%"+name+"%");}
    if(cat){q+=" AND category=?";args.push(cat);}
    q+=" ORDER BY name LIMIT ?";args.push(lim(u));
    const {results}=await env.DB.prepare(q).bind(...args).all();
    return json({count:results.length,objects:results});
  }
  const m=u.pathname.match(/^\/v1\/objects\/(.+)$/);
  if(m){const r=await env.DB.prepare("SELECT * FROM objects WHERE id=? OR external_id=? OR name=?").bind(m[1],m[1],decodeURIComponent(m[1])).first();
    return r?json(r):json({error:"not found"},404);}
  if(u.pathname==="/v1/cone"){
    const ra=parseFloat(u.searchParams.get("ra")),dec=parseFloat(u.searchParams.get("dec")),rad=parseFloat(u.searchParams.get("radius_deg")||"1");
    if([ra,dec,rad].some(isNaN)||rad<=0||rad>10) return json({error:"ra, dec, radius_deg (<=10) required"},400);
    // bounding box prefilter, exact separation refine
    const {results}=await env.DB.prepare(
      "SELECT * FROM objects WHERE merged_into_id IS NULL AND ra_deg BETWEEN ? AND ? AND dec_deg BETWEEN ? AND ? LIMIT 5000")
      .bind(ra-rad/Math.max(Math.cos(dec*Math.PI/180),0.1),ra+rad/Math.max(Math.cos(dec*Math.PI/180),0.1),dec-rad,dec+rad).all();
    const out=results.map(o=>({...o,separation_deg:sep(ra,dec,o.ra_deg,o.dec_deg)}))
      .filter(o=>o.separation_deg<=rad).sort((a,b)=>a.separation_deg-b.separation_deg).slice(0,lim(u));
    return json({count:out.length,objects:out});
  }
  return json({error:"unknown endpoint",endpoints:["/v1/health","/v1/objects","/v1/objects/:id","/v1/cone"]},404);
}};
function sep(ra1,dec1,ra2,dec2){const r=Math.PI/180;const s=Math.sin(dec1*r)*Math.sin(dec2*r)+Math.cos(dec1*r)*Math.cos(dec2*r)*Math.cos((ra1-ra2)*r);return Math.acos(Math.min(1,Math.max(-1,s)))/r;}
