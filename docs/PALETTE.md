# DRENAZHA – paleta

Boje panela, dugmadi i kućišta izmjerene su na referentnoj fotografiji (instrument u orahovom kućištu,
sivi metalni panel, crna dugmad, crvene LED). Mjerila se medijana piksela na zonama panela, dugmadi i drveta.
Boje displeja, VU metara i kategorija preseta su dizajnerski izbor na toj osnovi. Konstante su u
`Source/PluginEditor.h`, `namespace drzui`.

| Uloga | Hex | Izvor |
|---|---|---|
| Panel – mat topli sivi metal | `#8b8880` | fotografija (medijana panela) |
| Panel – osvijetljen | `#a09f9b` | fotografija |
| Panel – sjena | `#74726c` | izvedeno |
| Štampani natpisi | `#1d1c1a` | izvedeno |
| Dugmad (knob) – crna | `#151515` | fotografija |
| Kvadratni tasteri | `#2b2b2b` | fotografija |
| Orah – kućište | `#683e2c` | fotografija |
| Orah – tamni | `#3d1a0f` | fotografija |
| Crveni sloj drveta | `#540909` | fotografija |
| Svijetla ivica (javor) | `#d3b797` | fotografija |
| LED crvena (upaljena / ugašena) | `#d2301f` / `#4a1210` | izbor |
| Displej – toplo bijelo pozadinsko svjetlo | `#f6f1e4` | izbor |
| Sjaj displeja | `#f3e3b8` | izbor |
| VU skala – toplo žuto osvjetljenje | `#f4dfa8` | izbor |
| AMBER / COBALT / JADE / VIOLET / CRIMSON | `#d9902b` / `#2e5aa8` / `#3f8f6b` / `#7a52a8` / `#b3262e` | izbor |

Tipografija: Montserrat (SIL OFL 1.1, `Resources/Montserrat-OFL.txt`). „DRENAZHA" je ExtraBold,
„DRON OSMOGLASNIK" je Regular sa razmaknutim slovima, a natpisi na panelu su SemiBold.

Dugme (knob) je originalan dizajn: tanak čelični prsten na panelu, crna dvanaestougaona fasetirana suknja
koja se okreće sa dugmetom, satensko-crni zaobljeni vrh i jedna duga bijela linija indikatora. Oko dugmeta su
štampana skala i tanak crveni luk položaja. Nema srebrnih umetaka ni drugih elemenata poznatih instrumenata.
