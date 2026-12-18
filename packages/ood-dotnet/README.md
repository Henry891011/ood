# OOD (.NET / C#)

C# package for the **Observed Objects Database (OOD)** — catalog, sky math,
telescope control via LX200 and **ASCOM Alpaca** (native Windows standard).

```csharp
using OOD;
var cat = Catalog.LoadCsv("catalog.csv");
var sedna = cat.Find("90377 Sedna")!;
Console.WriteLine(sedna.Source);     // every row names its source
Console.WriteLine(Lx200.SlewTo(sedna.RaDeg!.Value, sedna.DecDeg!.Value));
Console.WriteLine(Asteria.MakeRequest(sedna));   // pending_review

var alpaca = new AlpacaClient();     // localhost:11111
await alpaca.SlewTelescopeAsync(0, sedna.RaDeg.Value / 15, sedna.DecDeg.Value);
await alpaca.StartExposureAsync(0, 60);
```
