# Models to make: cartridge cases

The 18 empty cartridge cases for [Cartridge_Cases_Plan.md](Cartridge_Cases_Plan.md), for the computer with Sculta, Hullyeah and Blender. This page is enough to work from: the
plan is only needed for how the game uses the models. The finished files go into OpenHD2_mod.

The weapons are those of the original game and of OpenHD2_mod's item table (December 2026), taken from the tables and models by script.

## What to deliver

- **18 models,** `Models\<file>.4ds`, one for each row below.
- **One texture for all of them,** `Maps\case_brass.bmp`, 512×512, 24-bit. One picture keeps them cheap to draw.
- Optional: `Maps\case_brass_normal.dds` (BC5) and `Maps\case_brass_specular.dds` (BC3), as in the mod's `docs/Weapon_Pipeline.md`.
- **The script that builds them,** in OpenHD2_mod's `tools/`. All are the same turned shape with other numbers, so one script with the table of sizes makes them all.

## Each model

| | `shellFPV` | `shell3rd` |
|---|---|---|
| Seen | in first person, close to the eye | in third person |
| Sides | 20 to 24 | 8 |
| Vertices, as the file holds them | 600 at most | 100 at most |
| Levels of detail | one | one |

- **Two meshes in each file,** with exactly these names, both plain objects (`VIS_OBJECT`) directly below the root. The frame's own position does not matter: the game sets it.
- **Real size, in metres.** A 9×19 mm case is 0.01915 long. The game will not scale them.
- **The axis is z:** the base (with the primer) at -z, the mouth at +z. **The origin is in the middle of the length.** The game's own case is laid out so.
- **An empty case:** the mouth is open and dark inside, a few millimetres deep in `shellFPV`; in `shell3rd` a dark disc will do. No bullet.
- **Rimless cases need the groove** in front of the rim in `shellFPV`, about as wide as the rim is thick. Rimmed ones have none.
- **The primer** is painted, not modelled, with the dent of the firing pin. No headstamp: it cannot be read.
- **Smooth normals** along the body, hard edges at the rim and the mouth.

### Texture

- Light painted in, as for the mod's weapons: the picture has to look right without normal and specular maps.
- Used brass, a little darkened at the neck. Give `case_792x33` a stretch of its own in lacquered steel, a dull grey-brown: most of its cases were steel. The
  others can all be brass.

## The list

**First,** the ones that are seen in first person too:

| File | Cartridge | In first and third person | Only in third person |
|---|---|---|---|
| `case_9x19` | 9×19 mm Parabellum | P08, MP 40, Sten Mk II, Sten silenced, P08 silenced, Sten Mk V, Walther P38, Browning Hi-Power, Sten Mk VI(S), Beretta M1938A | - |
| `case_45acp` | .45 ACP | Colt M1911, M1 Thompson, M3 Grease Gun, Thompson M1928A1 | De Lisle |
| `case_762x25` | 7.62×25 mm Tokarev | Tokarev TT-33, PPSh-41, PPS-43 | - |
| `case_8x22` | 8×22 mm Nambu | Taisho 14, Type 100 SMG | - |
| `case_765x20` | 7.65×20 mm Longue | Pistolet Mle 1935 A, MAS-38 | - |
| `case_9x17` | 9×17 mm (.380 ACP) | Beretta M1934 | - |
| `case_30carbine` | .30 Carbine | M1 Carbine, M2 Carbine, M1A1 Carbine | - |
| `case_792x33` | 7.92×33 mm Kurz | MP 44 | - |
| `case_792x57` | 7.92×57 mm Mauser | ZB 26, MG 42 mounted, TK vz. 37 (bunker), tank and armoured car MG, G43, MG 34 carried, MG 34 mounted, MG 42 carried | K98k, K98k scoped |
| `case_3006` | .30-06 Springfield | M1 Garand, BAR, Browning M1919 | Springfield M1903, Springfield scoped, Springfield M1903A3, Springfield M1903A4 |
| `case_303` | .303 British | Bren, Bren Mk III | Lee-Enfield No.4, Lee-Enfield scoped, Lee-Enfield No.5, SMLE No.1 Mk III |
| `case_762x54r` | 7.62×54 mm R | DP-28, Tokarev SVT-40 | Mosin-Nagant, Mosin-Nagant PU |
| `case_65x52` | 6.5×52 mm Carcano | Breda Mod. 30 | Carcano M91/38, Carcano M91 scoped, Carcano M91 |
| `case_75x54` | 7.5×54 mm French | FM 24/29 | MAS-36 |
| `case_77x58` | 7.7×58 mm Arisaka | Type 99 LMG | - |
| `case_50bmg` | .50 BMG (12.7×99 mm) | twin .50 (PT boats), Browning M2HB | - |
| `case_20x138` | 20×138 mm B | Flak 38, Flakvierling 38, Sd.Kfz. 222 | - |

**Last,** only bolt-action rifles, which show the case of their own model in first person. The game will take a file without `shellFPV` too, so `shell3rd` is enough:

| File | Cartridge | Only in third person |
|---|---|---|
| `case_65x50` | 6.5×50 mm SR Arisaka | Arisaka Type 38, Arisaka Type 38 scoped |

## Sizes

In millimetres. *Base* is the body just in front of the groove or the rim, *shoulder* the body where it begins to narrow.

| File | Cartridge | Shape | Length | Rim | Rim thickness | Base | Shoulder | Neck |
|---|---|---|---|---|---|---|---|---|
| `case_9x19` | 9×19 mm Parabellum | rimless, tapered | 19.15 | 9.96 | 1.27 | 9.93 | - | 9.65 |
| `case_45acp` | .45 ACP | rimless, straight | 22.8 | 12.2 | 1.2 | 12.1 | - | 12 |
| `case_762x25` | 7.62×25 mm Tokarev | rimless, bottleneck | 25 | 9.95 | 1.32 | 9.83 | 9.48 | 8.5 |
| `case_8x22` | 8×22 mm Nambu | semi-rimmed, bottleneck | 21.43 | 10.5 | 0.92 | 10.23 | 10.0 | 8.71 |
| `case_765x20` | 7.65×20 mm Longue | rimless, straight | 19.7 | 8.5 | about 1.2 | 8.53 | - | 8.5 |
| `case_9x17` | 9×17 mm (.380 ACP) | rimless, straight | 17.3 | 9.5 | 1.1 | 9.5 | - | 9.5 |
| `case_30carbine` | .30 Carbine | rimless, slightly tapered | 32.8 | 9.14 | 1.3 | 9.06 | - | 8.53 |
| `case_792x33` | 7.92×33 mm Kurz | rimless, bottleneck | 33 | 11.95 | 1.3 | 11.94 | 11.4 | 9.1 |
| `case_792x57` | 7.92×57 mm Mauser | rimless, bottleneck | 57 | 11.95 | 1.3 | 11.94 | 10.95 | 9.08 |
| `case_3006` | .30-06 Springfield | rimless, bottleneck | 63.3 | 12.04 | 1.2 | 11.96 | 11.24 | 8.65 |
| `case_303` | .303 British | rimmed, bottleneck | 56.4 | 13.7 | 1.6 | 11.7 | 10.2 | 8.6 |
| `case_762x54r` | 7.62×54 mm R | rimmed, bottleneck | 53.72 | 14.48 | 1.6 | 12.37 | 11.61 | 8.53 |
| `case_65x52` | 6.5×52 mm Carcano | rimless, bottleneck | 52.5 | 11.45 | about 1.2 | 11.41 | 10.94 | 7.55 |
| `case_75x54` | 7.5×54 mm French | rimless, bottleneck | 54 | 12.34 | 1.4 | 12.25 | 11.3 | 8.66 |
| `case_77x58` | 7.7×58 mm Arisaka | rimless, bottleneck | 57.8 | 12.07 | 1.0 | 12.02 | 11.0 | 8.58 |
| `case_65x50` | 6.5×50 mm SR Arisaka | semi-rimmed, bottleneck | 51 | 12.08 | 1.143 | 11.45 | 10.4 | 7.37 |
| `case_50bmg` | .50 BMG (12.7×99 mm) | rimless, bottleneck | 99.31 | 20.42 | 2.26 | 20.42 | 18.14 | 14.22 |
| `case_20x138` | 20×138 mm B | belted, bottleneck | 138 | 28.48 | about 3 | 26.86 | 25.5 | 20.9 |

`case_20x138` has a belt, a raised ring around the body just in front of the groove. The article does not give its width; take it from a drawing.

The figures are those of the cartridges' Wikipedia articles (read in December 2026); "about" marks an estimate, where the article has no usable
figure. The articles do not say how far along the case the shoulder is: take that from a drawing, or from the rounds that the mod's guns already have in their scripts (`tools/guns`, for example `k98k/k98k.py`).

## Not needed

| Weapon | Why |
|---|---|
| Enfield revolver, side-by-side shotgun, signal pistol | They keep their cases until they are reloaded |
| Type 92 | Its model has a case of its own, moved by the shot's animation |
| Breda M37 | The real gun puts the empty cases back into the strip |

## Check before handing over

1. `python tools/dump4ds.py Models/<file>.4ds` in OpenHD2_mod shows the two frames by name and one level each.
2. Length and rim measured in the file agree with the table to 0.1 mm, and the middle is at the origin.
3. The mouth is at +z in every file.
4. Every model names `case_brass.bmp` and nothing else.

## The mod's own ammunition

The game has the names for the original's ammunition built in. Those of OpenHD2_mod's own go into its item table, `Tables\OpenHD2\items.toml`. An item that
is there already gets only the second line:

```toml
[items.414]
case_model = "case_9x19"

[items.416]
case_model = "case_9x19"

[items.437]
case_model = "case_9x19"

[items.451]
case_model = "case_45acp"

[items.428]
case_model = "case_8x22"

[items.422]
case_model = "case_765x20"

[items.443]
case_model = "case_765x20"

[items.412]
case_model = "case_9x17"

[items.408]
case_model = "case_30carbine"

[items.446]
case_model = "case_792x57"

[items.449]
case_model = "case_762x54r"

[items.434]
case_model = "case_65x52"

[items.439]
case_model = "case_65x52"

[items.441]
case_model = "case_75x54"

[items.429]
case_model = "case_77x58"

[items.255]
case_model = "case_20x138"
```
