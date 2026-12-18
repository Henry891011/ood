# ood (Rust crate)

Rust crate for the **Observed Objects Database (OOD)** — catalog, sky math,
telescope control. No dependencies; suitable for embedded mount control.

```rust
let cat = ood::Catalog::load_csv("catalog.csv")?;
let sedna = cat.find("90377 Sedna").unwrap();
println!("{}", sedna.source);        // every row names its source
println!("{}", ood::lx200::slew_to(sedna.ra_deg.unwrap(), sedna.dec_deg.unwrap()));
println!("{}", ood::make_request(sedna, 60.0, 10, "Clear")); // pending_review
```
