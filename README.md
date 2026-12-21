# Asgore CE — TI-84 Plus CE Native C (OS 5.8+ / arTIfiCE)

Authentic recreation of the **Asgore** boss fight from *Undertale*, written in native C for the **TI-84 Plus CE** using the [CE C Toolchain (CEdev)](https://github.com/CE-Programming/toolchain).

## Included Files
- `src/main.c`, `src/patterns.c`, `src/sprites.c`, `src/font.c` — full double-buffered native C game source.
- `src/appvar_loader.h/.c` — `<fileioc.h>` loader for reading sprites & RGB1555 palette from archived `ASGDAT.8xv`.
- `bin/ASGDAT.8xv` — prebuilt binary AppVar (magic `ASGD` v1) containing all 11 sprites and the 32-color palette.
- `tools/pack_8xg.py` — checksum-verified TI-84 Plus CE `.8xg` group packer.
- `build-8xg.sh` — one-command local build script (compiles `ASGORE.8xp` + packs `bin/ASGORE.8xg`).
- `.github/workflows/build.yml` — zero-install GitHub Actions workflow that builds `bin/ASGORE.8xg` in the cloud.

## Option 1: Build Executable `ASGORE.8xg` Without Installing Anything (GitHub Actions)
1. Push this unzipped folder to a GitHub repository.
2. Open the **Actions** tab and run **Build Asgore CE (.8xg)**.
3. Download the `asgore-ti84ce-os58` artifact containing your executable **`ASGORE.8xg`**!

## Option 2: Build Locally with CEdev
```bash
chmod +x build-8xg.sh
./build-8xg.sh
```
Output: `bin/ASGORE.8xg` (contains `ASGORE.8xp` + `ASGDAT.8xv`).

## Transfer & Launch on TI-84 Plus CE OS 5.8+ (arTIfiCE)
1. Ensure CE C libraries (`clibs.8xg`: `GRAPHX.8xv`, `KEYPADC.8xv`, `FILEIOC.8xv`) are archived on your calculator. (You can also drop them into the web app's **8xg Packager** tab to bundle everything into one `ASGORE.8xg`.)
2. Send **`ASGORE.8xg`** to your calculator using **TI-Connect CE** (or **TiLP** / **CEmu**).
3. On OS 5.8+, launch **arTIfiCE** via `APPS → CabriJr → Open → ARTIFICE`, then select **ASGORE** (or launch via **Cesium** if installed).

## Controls (TI-84 Plus CE)
| Key | Action |
| --- | --- |
| Arrows (`▲ ▼ ◄ ►`) | Move Soul / Navigate menus & item pages |
| `2nd` / `Enter` | Confirm / Stop FIGHT bar / Advance text |
| `Alpha` / `Mode` | Back / Skip intro |
| `Clear` | Exit program |

## Gameplay Tuning
- **Adjustable Speed**: Defaults to `0.75×` (`75%`). Cycle between `50%`, `65%`, `75%`, and `100%` inside the **ACT** menu without ending your turn.
- **Godmode**: Toggle **Godmode** inside the **ACT** menu to ignore all fireball and trident damage.
- **Items**: Starts with **1 Butterscotch Pie** (`B.Scotch Pie`, full heal) and **6 Face Steaks** (`Face Steak`, heals 60 / full HP) across a 2-page ITEM menu.
