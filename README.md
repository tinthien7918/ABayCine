<div align="center">

<a href="https://tinthien7918.github.io/ABayCine/">
  <img src="docs/favicon-192x192.png" alt="ABayCine Logo" width="78" height="78" />
</a>

# ABayCine
<sub>A Bảy Cine</sub>

**Open Cinema & Photo Mod Suite for Sony α7C (`ILCE-7C`, FW `2.03`)**  
*Pure-RAM · Open Gate `3:2 + LV` · 4K 200M 4:2:2 · 56 Built-in 3D LUTs · Focus Bracketing · Hardware False Color*

<br />

<p>
  <a href="https://github.com/tinthien7918/ABayCine/releases/latest">
    <img src="https://img.shields.io/badge/⬇_Download_v5.1.0_(.EXE_%2F_.DMG_%2F_.APK)-e8a838?style=for-the-badge&logoColor=090b10" alt="Download v5.1.0" height="34" />
  </a>
  &nbsp;
  <a href="https://tinthien7918.github.io/ABayCine/">
    <img src="https://img.shields.io/badge/🌐_Official_Website-2563eb?style=for-the-badge&logoColor=white" alt="Official Website" height="34" />
  </a>
  &nbsp;
  <a href="https://drive.google.com/drive/folders/16cHDz-fJT94pcRCPNQbmq9y0seTivQh6?usp=sharing">
    <img src="https://img.shields.io/badge/📂_Sample_Files_(Drive)-10b981?style=for-the-badge&logoColor=white" alt="Sample Files" height="34" />
  </a>
  &nbsp;
  <a href="https://www.reddit.com/r/SonyA7C_Open/">
    <img src="https://img.shields.io/badge/r%2FSonyA7C__Open-ff4500?style=for-the-badge&logo=reddit&logoColor=white" alt="r/SonyA7C_Open" height="34" />
  </a>
</p>

<p>
  <a href="https://github.com/tinthien7918/ABayCine/releases"><img src="https://img.shields.io/github/downloads/tinthien7918/ABayCine/total?style=flat-square&logo=github&color=e8a838&label=Downloads&cacheSeconds=3600" alt="Total Downloads" /></a>
  &nbsp;
  <a href="https://github.com/tinthien7918/ABayCine/releases/latest"><img src="https://img.shields.io/github/v/release/tinthien7918/ABayCine?style=flat-square&color=2563eb&label=Release" alt="Latest Release" /></a>
  &nbsp;
  <a href="https://github.com/tinthien7918/ABayCine/stargazers"><img src="https://img.shields.io/github/stars/tinthien7918/ABayCine?style=flat-square&color=f59e0b&label=Stars" alt="GitHub Stars" /></a>
  &nbsp;
  <a href="LICENSE"><img src="https://img.shields.io/github/license/tinthien7918/ABayCine?style=flat-square&color=475569&label=License" alt="License GPL-3.0" /></a>
</p>

<p>
  <strong>Language:</strong>
  &nbsp;&nbsp;<strong>🇬🇧 English</strong>
  &nbsp;&nbsp;·&nbsp;&nbsp;<a href="README.vi.md">🇻🇳 Tiếng Việt</a>
  &nbsp;&nbsp;·&nbsp;&nbsp;<a href="README.zh-CN.md">🇨🇳 简体中文</a>
  &nbsp;&nbsp;|&nbsp;&nbsp;<a href="https://github.com/tinthien7918/ABayCine/issues/1">💬 Feedback &amp; Bugs (#1)</a>
</p>

</div>

> [!TIP]
> **🚀 NEW STABLE RELEASE — [`v5.1.0 (Latest · Hardware-Verified)`](https://github.com/tinthien7918/ABayCine/releases/latest)**  
> Real-camera verified on Sony α7C FW 2.03: **Live IMX410 `Var. Shutter (ECS)`** (real sensor `SHR` anti-flicker dock on Live View with decimal speed + shutter angle, `[50Hz LED]`, `[60Hz LED]`, `[AUTO]` scan & large safe-zone touch buttons), **1/3-Stop Hi-Speed Silent Shutter (`1/10000s → 1/32000s`, Silent-Only)**, **Standalone `Silent Shutter FX`** (native `ObjSystemSound` click + continuous perimeter blink — zero `ShutterSound.mod` required!), **4K `4:2:2` Chroma-Stripe Guard** (automatically keeps 4K clean `4:2:0` while preserving 1080p `4:2:2`), and **`a7c_bootd` `/tmp_bt` self-mount + `ld.so` verify fix**!
>
> **Note for Auto-Boot:** Keep **Bluetooth = ON** (and **Airplane Mode = OFF**) on the α7C for cold-boot Auto-Boot; if your camera has never been paired with a phone, toggle Bluetooth OFF→ON once after a battery pull if needed. (Full Airplane Mode Auto-Boot support is planned for `v5.1.1`!)

<p align="center">
  <img src="docs/images/cam_ecs_v51.jpg" alt="ABayCine v5.1.0 Live View Variable Shutter ECS & 1/32000s Silent" width="520" />
</p>

| ✨ What You Get on Sony α7C FW 2.03 (Hardware-Verified) | Highlights |
| :--- | :--- |
| ⚡ **Live IMX410 `Var. Shutter (ECS)` & `1/10000s–1/32000s` Silent *(NEW v5.1)*** | Real hardware `C_ImagerCtrl_IMX410::SetExps` (`SHR`) control! Safe-zone Live View slider (`1/50.3s · 172.8°`, `50Hz/60Hz/AUTO`) in `3 CINE` + 1/3-stop `1/10K–1/32K` Silent in `4 PHOTO`! |
| 🔇 **Standalone `Silent Shutter FX` *(NEW v5.1)*** | `4 PHOTO → Silent Shutter FX`: native electronic shutter click (`ObjSystemSound`) + crisp continuous Frame Blink (`WHITE / GOLD / CORNERS / BLINK ONLY`) — **no `ShutterSound.mod` needed!** |
| 🎞️ **Open Gate `3:2 + LV` Live View Desqueeze *(NEW v4.7)*** | Full IMX410 3:2 readout at 4K 24p NTSC + **live 3:2 framing on Rear LCD & EVF** + auto `3:2` MP4 tag + 4K 200M 4:2:2! |
| 🎯 **In-Camera Focus Bracketing *(NEW v4.7)*** | `PHOTO → Focus Bracketing`: hardware step-focus + real `A:/DCIM/` file confirmation (`.JPG`/`.ARW`), 3–40 shots, 0% skips! |
| 🎨 **56 Built-in 3D LUTs + 10-Axis Tune + Custom `.BIN` Naming *(NEW v4.7)*** | 56 3D LUTs in RAM + 10 live axes + custom `.BIN` pack filename & fullscreen-ready Desktop LUT Studio |
| 🌈 **Hardware LCD False Color + Monitor Log Assist** | `REC.709 / S-LOG3 / ATOMOS / SKIN` + 15-step IRE Legend + `SLOG3 709 / SLOG3 CINE / HLG 709` 1D LCD Assist *(Beta, 0% file impact)* |
| 📸 **Burst-Safe 24MP Double Exposure (~2–3s) & ~4× Faster USB Deploy** | Hardware `captureStatus()` burst guard + `AVG FAST` (~2–3s) + Opt-in Mods (`All` / `Stills Minimal`) + ~25s Pure-RAM deploy |

> [!WARNING]
> **BETA SOFTWARE:** This is an experimental personal open-source project provided **"as-is"** (tested mainly on short clips; long-duration recording stability & thermals have **not** been thoroughly tested yet). Always test in **Pure RAM** mode first (writes 0 bytes to Flash; pull battery 5s to return to 100% stock).

### 📸 Screenshots & Sample

| Redesigned v4.7 Menu (`CINE · Open Gate 3:2 + LV`) | 4-Edge Translucent LookPicker (`56 LUTs + 10-Axis Tune`) |
| :---: | :---: |
| ![v4.7 On-Camera Menu](docs/images/cam_menu_cine_v47.jpg) | ![v4.7 LookPicker](docs/images/cam_look_list_v47.jpg) |

| Color & LUT Studio (Custom `.BIN` Naming · EN / VI / 中文) | Shutter Sound Studio (`.WAV/.MP3 → .BIN`) |
| :---: | :---: |
| ![Color & LUT Studio](docs/images/ui_luts_v471.jpg) | ![Shutter Sound Studio](docs/images/ui_shutter.jpg) |

| Mod & Firmware Deployer (Opt-in Mods · Pure RAM / Auto-Boot) | 🤖 Android USB-C OTG App (`.APK` · Zero-PC, Zero-Root!) |
| :---: | :---: |
| ![Mod & Firmware Deployer](docs/images/ui_deploy_v471.jpg) | <img src="docs/images/app_android_otg_v5.jpg" alt="ABayCine Android OTG App v5.0.0" width="260" /> |

| In-Camera 24MP Double Exposure Sample |
| :---: |
| ![24MP Double Exposure Sample](docs/images/sample_double_exposure_v47.jpg) |

---

## ✨ Key Features

### 1. Upgraded Video Bitrates & Pro 4:2:2 (4K + 1080p High 4:2:2 10-bit Coded)
Adjustable live inside **`3 CINE → Bitrate`** and **`3 CINE → Chroma 10b 4:2:2`** on the camera (proper HRD `c1/c2` exponent scaling + `04/06` chroma descriptor):

| Menu Display (`3 CINE → Bitrate`) | XAVC S 4K (`100M` slot) | XAVC S HD 24–60p (`50M` slot) | XAVC S HD 100p/120p (`100M` slot) |
| :--- | :---: | :---: | :---: |
| **`STOCK`** | **100 Mbps** (Stock) | **50 Mbps** (Stock) | **100 Mbps** (Stock) |
| **`150/100/150`** | **150 Mbps** ✅ | **100 Mbps** | **150 Mbps** |
| **`200/194/200`** | **200 Mbps** ✅ | **194 Mbps** | **200 Mbps** |

- **`Chroma 10b 4:2:2` (`OFF` / `1080p` / `4K + HD`):**
  - **`4K + HD` (Hardware Verified!):** Unlocks **4K 24p/25p/30p High 4:2:2 (`Profile 122`, `yuv422p10le`) @ up to 200 Mbps** (`198–207 Mb/s` MediaInfo verified on real α7C FW 2.03!) as well as all 1080p `50M` and `100p/120p 100M` presets.
  - **100% Honest Technical Details:** **True 4:2:2 chroma subsampling** + **10-bit H.264 encoder pipeline** (`yuv422p10le`, reduces compression banding). The BIONZ X ISP YUV input remains **8-bit** (not True 10-bit sensor readout like BIONZ XR bodies). **Full-Frame 0% extra crop** on `1080p 24–60p (50M)` & `1080p 100p/120p (100M)`!
  - **All Sample Files (`ABayCine_test` — Video & Photo samples on real α7C):** [Google Drive Folder](https://drive.google.com/drive/folders/16cHDz-fJT94pcRCPNQbmq9y0seTivQh6?usp=sharing)

### 2. Open Gate `3:2 + LV` (4K 24p Full-Sensor Readout + Live View Desqueeze) — UPDATED in v4.7!
- Toggle inside **`CINE → Open Gate 3:2`** (`OFF` / **`3:2 + LV`**).
- Reads the **full 3:2 height of the IMX410 sensor** at **XAVC S 4K 24p (NTSC)**, automatically **desqueezes Live View to proper 3:2 framing on both Rear LCD and EVF**, and works simultaneously with **4K 200M High 4:2:2 10-bit**!
- **How to Use Safely (IMPORTANT — Follow this exact order):**
  1. Set camera to **NTSC**, **XAVC S 4K · 24p 100M**.
  2. Switch the mode dial to a **Photo mode (`P/A/S/M`)** → open **`3 CINE`** → turn **`Open Gate 3:2 = 3:2 + LV`**.
  3. Turn the mode dial to **Movie** — the camera reloads the full 3:2 sensor readout!
  - **Why not toggle in Movie mode or switch to 30p/HD/120p/PAL while ON?** The IMX410 sensor & DFE pipeline only load these timing/window tables when entering Movie mode, and R726 targets the 4K 24p NTSC timing path. Toggling while already in Movie Live View/REC — or switching to 30p/HD/120p/PAL while ON — causes mismatched sensor/FE timing, leading to **no effect, glitches, or a camera freeze**. *(100% Pure RAM: if it ever freezes, run a Full Cold Reset: pull battery → flip power ON 5s → OFF → wait 10s → reinsert battery.)*
- **Auto `3:2 File Aspect Tag` (Hardware Verified!):** Automatically hooks `libmpr.so`'s MP4 `tkhd` serializer at runtime to tag Open Gate clips as **`Display aspect ratio : 3:2` (`3840 × 2560`)** (and proxy `1280 × 853`), so media players & NLEs automatically display proper 3:2 proportions! *(For editors that ignore the MP4 display tag, e.g. Premiere Pro: create a `3840 × 2560` sequence, uncheck Uniform Scale, and set Scale Height = `118.52%`.)*

| Stock 16:9 (`C2168.MP4` — Top & Bottom Cropped) | Open Gate 3:2 + 4K 200M 4:2:2 (`C2169.MP4` — Full 3:2 Sensor) |
| :---: | :---: |
| ![Stock 16:9](docs/images/cam_opengate_stock_169.jpg) | ![Open Gate 3:2](docs/images/cam_opengate_32_422.jpg) |

### 2b. Hardware LCD False Color + Monitor-Only Log Display Assist
- Toggle inside **`2 LOOK → LCD Monitor`** (`OFF` / **`REC.709`** / **`S-LOG3`** / **`ATOMOS`** / **`SKIN`** / **`SLOG3 709`** / **`SLOG3 CINE`** / **`HLG 709`**).
- **100% Monitor-Only (Rear LCD Hardware VPH `0xF3445000`):**
  - **False Color (`REC.709 / S-LOG3 / ATOMOS / SKIN`):** Zeroes LCD chroma (`R = G = B = Y`) and loads a 3×33-knot exposure palette with a live **15-step greyscale IRE Legend (`20 · 40 · 60 · 80 · 100`)**.
  - **Monitor-Only Log Display Assist (`SLOG3 709 / SLOG3 CINE / HLG 709`, Beta):** Composes a 1D S-Log3/HLG contrast curve directly through Sony's native LCD calibration (`fc_bak_lut`) for exposure & contrast preview while recording flat Log — **zero impact on recorded video, photos, or HDMI!** *(Note: 1D VPH curve, approximate preview rather than a full 3D matrix transform.)*

| Hardware LCD False Color — `REC.709` | Hardware LCD False Color — `S-LOG3` |
| :---: | :---: |
| ![False Color Rec.709](docs/images/cam_falsecolor_rec709.jpg) | ![False Color S-Log3](docs/images/cam_falsecolor_slog3.jpg) |

### 2c. In-Camera Focus Bracketing (`PHOTO → Focus Bracketing`) — NEW in v4.7!
- Automated focus-shift shooting right on your α7C (`3 / 5 / 7 / 10 / 15 / 25 / 40` shots, step width `2 / 5 / 10 / 20 / 35 / 50`, direction `FAR (+)` / `NEAR (-)`).
- Uses Sony's native `ObjCamera MSG_ID_STEP_FOCUS` motor command (`libObj.so`) paired with **real `A:/DCIM/` file confirmation (`.JPG` or `.ARW`)** — supports RAW-only, JPG-only, RAW+JPG, long exposures, and any SD card speed with **0% skipped shots** (verified 5/5 & 15/15 on real α7C).
- **Recommended Setup:** Set Drive Mode to **Single Shooting**, focus on the **nearest point** of your subject, switch to **MF**, then start Focus Bracketing. Stack the resulting frames in Photoshop (*Auto-Blend Layers → Stack Images*) or Helicon Focus.
- **Sample RAW + JPG Sets (5-shot & 15-shot on real α7C):** [Google Drive Folder](https://drive.google.com/drive/folders/1-8CKo8ry77F7uJsFEuXA9Dcv7o2U-_jQ)

### 3. 56 Built-in 3D LUTs + 10-Axis Live Tune + Custom 3D `.CUBE` Studio
- **56 Built-in Hardware 3D LUT Film Simulations (Embedded in RAM — No SD Card Required!):**
  - Full **405-word (`5×9×9`) YCbCr hardware 3D LUTs** baked into the BIONZ X ISP pipeline (saved directly into out-of-camera JPEGs & MP4 video; RAW `.ARW` stays 100% untouched): **Sony Creative Look (12, readable names)** · **Fuji & Ricoh GR (18)** · **Kodak / Leica / Lumix (18)** · **ARRI / Hasselblad HNCS (8)**.
  - Swap or format SD cards freely on shoots without ever losing your 56 built-in film looks!
- **10 Live Hardware Color Tune Axes (Unlimited Updates via `/proc/cine_lut`):**
  - **Page 1/2 (Base ISP):** `STR (10–100%)`, `CON (-9..+9)`, `HI (-9..+9)`, `SHD (-9..+9)`, `FAD (0..9)`, `SAT (-9..+9)`.
  - **Page 2/2 (Extended Real-Time):** `B-A` (Blue↔Amber WB), `G-M` (Green↔Magenta Tint), `SP-S` (Shadow Split Tone), `SP-H` (Highlight Split Tone), plus instant `RESET` and `A/B` compare.
- **LookPicker Luxury Cinema HUD v3:** Translucent Obsidian Glass 4-edge docks (`alpha=215`) leaving the center Live View 100% open (tap center for instant A/B compare), 10–12px bezel touch safe margins for α7C LCD edges, and smooth 3-zone D-pad/Control Wheel controls.
- **Desktop 3D `.CUBE` Studio (`Color & LUTs` tab, EN / VI / 中文):** Convert any internet **3D `.CUBE` (17/33/65)** into a full **405-word hardware 3D LUT** (`ZVLOOK01` `.BIN` on `SD:/ZVC/`) with custom pack naming, live A/B preview, and 1-click **`Install 56 3D Film Packs → SD`**.

### 4. In-Camera 24MP Double Exposure Studio (`4 PHOTO` Tab)
- **Full 24MP (`6000×4000`) In-Camera Blending** saved directly to **`SD:/DOUBLE/DBL_XXXX.JPG`** (zero PC needed, < 1.2 MB streaming RAM, hardware `captureStatus()` burst guard).
- **Auto 2-Shot Mode + Live View Ghost Overlay:** Shoot Photo 1 → translucent 55% **Ghost Overlay** appears right over Sony Live View for precision framing → shoot Photo 2 → auto-blends (`AVG FAST` ~2–3s) and pops up **In-Camera Preview**!
- **5 Standard Blend Modes + 10%–100% Opacity:** `SCREEN`, `AVERAGE` (`AVG FAST` 4:2:2 DCT-domain path), `BRIGHT` (Lighten), `ADDITIVE` (Add), and `DARK` (Darken).

### 5. Sony VENICE / FX6 `BIG 6 (Home)` Screen & `REC Auto AWB/AE Lock`
- **Authentic Sony VENICE / FX6 `BIG 6 (Home)` Full-Screen UI (`1 HUD → Cinema HUD → BIG 6 HOME`):**
  - Displays live **Bitrate**, **ISO** (incl. `AUTO`), **Shutter Speed**, **Iris (F-stop)**, **Active Look/LUT**, **White Balance (Preset / Kelvin)**, **Timecode (`TCG`)**, **Live `Stby` / `REC`**, **Exact Battery `%`**, and **30fps 2-Channel Audio VU Meter (15 dB segments + Sony hardware Peak Hold)**.
  - **One-Tap Native Menu Jump + Auto-Return:** Tap **ISO**, **Shutter**, or **WB** to jump straight into Sony's native adjustment screen — press **OK** or **MENU** to automatically return to **BIG 6** with updated values!
  - **Direct Controls:** Tap **Bitrate** to cycle `STOCK / 150M / 200M`, tap **Look** to open **LookPicker**, select **Iris** and turn the **Control Wheel** to adjust F-stop live right on Big 6, or tap **Lock** to cycle `OFF / AWB / AE / BOTH`.
- **Live View `MINI HUD` + Real `REC Tally` (`1 HUD → Cinema HUD → MINI HUD / REC TALLY`):** Clean cinema status bar on Live View + bright red border tally while recording.
- **REC Auto AWB/AE Lock (`3 CINE → REC Auto Lock`):** Automatically locks White Balance (`AWB`), Exposure (`AE`), or both (`AWB+AE`) when recording starts, and unlocks when recording stops *(implemented, testers welcome)*.

| Sony VENICE / FX6 `BIG 6 (Home)` Screen on α7C (Live Audio VU + Telemetry) |
| :---: |
| ![BIG 6 Home Screen](docs/images/cam_big6_home.jpg) |

### 6. Redesigned 5-Tab On-Camera Menu & LookPicker (56 LUTs + 10-Axis Live Tune)
- **5-Tab Floating Menu** (Open via **Trash/C** in Live View or **Swipe Down** from top edge; never replaces Sony's stock menu):
  - **`HUD`:** 16 transparent **Aspect Guides** (`2.76:1`, `2.39:1`, `16:9`, `4:5`, `9:16`, etc.), **Guide Matte** (`LINE` / `DIM 50%`), **Markers** (`CROSS`, `CORNERS`, `BOTH`), and **Cinema HUD** (`OFF`, `BIG 6 HOME`, `MINI HUD`, `TALLY`).
  - **`LOOK`:** Open **LookPicker (56 Film LUTs)**, quick **LUT Strength** (`10%–100%`), **A/B Bypass LUT** (`STOCK` vs `LUT ON`), and **LCD Monitor** (False Color + Monitor-Only 1D Log Display Assist).
  - **`CINE`:** **Bitrate** (`STOCK`, `150/100/150`, `200/194/200`), **Chroma 10b 4:2:2** (`OFF / 1080p / 4K + HD`), **REC Auto Lock** (`OFF / AWB / AE / AWB+AE`), and **Open Gate 3:2** (`OFF / 3:2 + LV`).
  - **`PHOTO`:** **Double Exposure (24MP)**, **Auto 2-Shot**, **Preview Double**, and **Focus Bracketing** (`3–40 shots`).
  - **`SYSTEM`:** Toggle **Trash/C Menu**, **Swipe Left Look**, **Swipe Top Menu**, and **Reset All Mods**.

| `LOOK` Tab (`LCD Monitor · SLOG3 CINE`) | `CINE` Tab (`Open Gate 3:2 + LV`) | 4-Edge LookPicker (`56 LUTs + 10-Axis`) |
| :---: | :---: | :---: |
| ![Look Tab v4.7](docs/images/cam_menu_look_v47.jpg) | ![Cine Tab v4.7](docs/images/cam_menu_cine_v47.jpg) | ![LookPicker v4.7](docs/images/cam_look_list_v47.jpg) |

| `HUD` Aspect Guide (`2.76:1 + Dim 50%`) | In-Camera JPEG Sample (`Leica High-Contrast BW` LUT) |
| :---: | :---: |
| ![HUD](docs/images/cam_aspect_276.jpg) | ![JPEG Sample 1](docs/images/sample_lut_jpeg_1.jpg) |

### 7. `Menu A7C2` + Bundled Community FW 2.03 Suite (`Tab 7 Mods`) & Shutter Sound Studio
> *Attribution & Testing Note: **`MenuA7C2`** is an original module by ABayCine (`tinthien7918`). The other modules below (`ScreenCal`, `SoftSkinMenu`, `ShutterSound`, `AspectCrop`, `MenuTouchFull`) are **ported/bundled and translated to English from community open-source projects** (see Credits). Testing status: **`SoftSkinMenu`** verified working ✅; **`ScreenCal`** opens cleanly (needs deeper testing); **`ShutterSound`** and **`AspectCrop`** are **not yet hardware-tested**.*
- **How to Access:** Press **MENU → Tab 7 (`Mods` ★)** on the camera.
- **Menu A7C2 (`MenuA7C2.mod`):** Adds an α7C II-style modern vertical tab layout overlay inside the camera menu.
- **Screen Cal (`ScreenCal.mod`):** 8-axis hardware LCD color calibration (`R/G/B` gain, `Temp`, `Gamma`, `Sat`, `Hue`, `Bright`) + sRGB D65 presets (monitor-only, 0 effect on JPEG/RAW/Video).
- **Soft Skin Menu (`SoftSkinMenu.mod`):** Unlocks Sony's hidden native `Soft Skin Effect` (`Off / Low / Mid / High`) inside `📷1 → Tab 14 (Shooting Assist)` — *verified working ✅*. *(⚠️ Important: set `Soft Skin Effect → Off` on camera before restoring stock or pulling the battery!)*
- **Shutter Sound Studio (`ShutterSound.mod` + Desktop Tab):** Convert any `.WAV / .MP3` shutter sound to **Sony SDS ADPCM (24 kHz)**, preview on PC, and push to **`SD:/SOUNDS/*.bin`**.
- **Aspect Crop (`AspectCrop.mod`):** In-camera lossless JPEG aspect crop (`XPan 65:24`, `2.39:1`, `4:5`, `9:16` → `SD:/CROP/`).
- **Full Touch Menu (`MenuTouchFull` v0.5.1) & Native Playback Trash/Delete Fix:** Enables touch navigation across Sony's stock menus, paired with ABayCine's hardware Playback guard (`libObj + 0x13E90D0 == 0x100`) so **Trash/C** opens Cine Menu in Live View and always acts as native **Delete** in Playback!

| `Tab 7 (Mods)` | `Screen Cal` (8-Axis) | `Shutter Sound` | `Aspect Crop` |
| :---: | :---: | :---: | :---: |
| ![Tab Mods](docs/images/cam_tab_mods.jpg) | ![Screen Cal](docs/images/cam_screencal.jpg) | ![Shutter Sound](docs/images/cam_shuttersound.jpg) | ![Aspect Crop](docs/images/cam_aspectcrop.jpg) |

| `Soft Skin` (`📷1 → Shooting Assist`) | `Soft Skin` (ON) | `Menu A7C2` |
| :---: | :---: | :---: |
| ![Soft Skin Menu](docs/images/cam_softskin_menu.jpg) | ![Soft Skin On](docs/images/cam_softskin_on.jpg) | ![Menu A7C2](docs/images/cam_menu_a7c2.jpg) |

---

## 🚀 Installation & Safety

1. **Requirements:** Sony α7C (`ILCE-7C`) on **FW 2.03**, Windows 10/11, **macOS** (Apple Silicon & Intel), or **Android phone with USB-C OTG** (`.APK`, zero-PC!), USB-C data cable, camera set to `USB Connection → Mass Storage`:
   - **Windows:** Bind **Zadig** (`WinUSB` or `libusb-win32`) to **BOTH** camera USB PIDs:
     - **`054C:0D29`** (`ILCE-7C` — Mass Storage mode)
     - **`054C:0336`** (`Sony USB Device` — Service Mode; appears in Zadig/Device Manager the first time ABayCine switches the camera to Service Mode!)
   - **macOS:** Download the `.dmg` (`arm64` for M1–M4, `x64` for Intel), drag `ABayCine.app` to `Applications`, then launch via Terminal with `sudo` (required so macOS allows detaching `IOUSBMassStorageDriver`):
     ```bash
     sudo /Applications/ABayCine.app/Contents/MacOS/ABayCine
     ```
2. **CRITICAL USB Boot Order:**
   - **Unplug USB first**, power on the camera, and **wait until Live View appears (3–5 seconds)**.
   - **Then plug in the USB cable.** *(Booting with USB already plugged in prevents Sony from clocking the ISP, causing `zvc_fl4.ko` to reboot the camera during loading).*
3. Run **`ABayCine_v491.exe`** (or macOS via `sudo` above) → choose optional mods (`All Mods` or `Stills Minimal`) → choose **`Pure RAM (Recommended)`** or **`Auto-Boot`** → click **`Install to Camera`** (~25s!) → unplug USB when complete.
   - **First-Time Pure-RAM Tip:** After unplugging USB, press **MENU** once on the camera (to initialize `mlv2` Tab 7 Mods) and exit — **Trash/C** will open the ABayCine Menu immediately!
   - **Auto-Boot Note & Freeze Recovery:** After installing **Auto-Boot**, pull the battery for ~5s, reinsert it, power ON, and wait ~5–10s for `Tab 7 (Mods)` and the mods to load. If the camera ever **freezes while using Auto-Boot** (e.g. from wrong Open Gate mode switching), **do not panic** — Open Gate, 4:2:2, Bitrate, and False Color **always boot `OFF` (stock)** in RAM; simply run a **Full Cold Reset** (**pull battery → flip power ON 5s to drain capacitor → flip OFF → wait 10s → reinsert battery**) to boot cleanly back to normal. To uninstall Auto-Boot completely, click **`Restore Stock`** in the app. *(Always test new Beta features in **Pure RAM** first, and never unplug USB or pull the battery mid-install during Auto-Boot setup — there is no emergency brick-recovery flasher.)*
4. **Controls on Camera:**
   - **Trash/C button** (in Live View) or **Swipe down from top edge** = Open/close **ABayCine Menu** (`1 HUD · 2 LOOK · 3 CINE · 4 PHOTO · 5 SYS`). In **Playback**, Trash works 100% natively as **Delete**!
   - **Swipe right from left edge** = Open **LookPicker (56 Built-in 3D LUTs + 10-Axis Live Tune)**.
   - **MENU → Tab 7 (`Mods`)** = Access `Screen Cal`, `Soft Skin Menu`, `Shutter Sound`, `Aspect Crop`, `Menu Touch Full`, `Menu A7C2`, and `CineA7C v3`.
   - **Half-press shutter** = Exit overlay immediately.

### 🤖 Not Tech-Savvy? Copy-Paste This Prompt Into ChatGPT / Gemini / Claude
If you are new to Zadig, Terminal, or USB troubleshooting, copy the box below and paste it into any AI assistant (or local coding agent). It will walk you through installing and debugging **one simple step at a time**:

```text
I am a beginner (not tech-savvy) and I want to safely install ABayCine (https://github.com/tinthien7918/ABayCine) on my Sony a7C (ILCE-7C).
Please act as my patient step-by-step guide and follow these strict rules:
1. First, ask me ONLY 3 quick questions:
   - What computer am I using? (Windows / Mac Apple Silicon M1-M4 / Mac Intel)
   - Is my Sony a7C confirmed on Firmware 2.03? (Menu -> Setup -> Version)
   - Have I downloaded the latest v5.0.0+ release yet?
2. Guide me ONE step at a time in plain, non-technical language. Wait for me to confirm before moving to the next step.
3. ALWAYS start with **Pure RAM mode** (0 bytes written to camera Flash; pulling the battery for 5s restores 100% stock). Do NOT ask me to install Auto-Boot until Pure RAM works cleanly.
4. Key troubleshooting facts you must enforce:
   - Camera USB Connection MUST be set to "Mass Storage".
   - CRITICAL boot order: Unplug USB -> Power ON camera -> Wait 3-5 seconds until Live View shows -> THEN plug in USB-C cable (prevents camera reboot during zvc_fl4.ko load).
   - On Windows: Use Zadig (Options -> List All Devices) to bind WinUSB to BOTH `054C:0D29` (ILCE-7C) AND `054C:0336` (Sony USB Device, which appears when switching to Service Mode).
   - On macOS: Drag ABayCine.app to Applications, then launch via Terminal with `sudo /Applications/ABayCine.app/Contents/MacOS/ABayCine` (do NOT eject the camera disk in Finder; ABayCine unmounts it automatically via ioreg + diskutil).
   - After Pure-RAM deploy finishes: Unplug USB -> press MENU once on the camera (to initialize Tab 7 Mods) -> exit Menu -> press Trash/C to open the ABayCine Menu.
5. If I paste an error log or screenshot, explain what went wrong in simple terms and give me the exact next click/command to fix it. Never ask me to run risky flash commands or share my password in chat.
```

---

## 🗺️ Roadmap

*All future features will strictly remain **Pure-RAM / safety-first** with hardware signature verification:*

- [x] **v4.0 – v4.3:** `ScreenCal`, `ShutterSound` + Studio, `AspectCrop`, `SoftSkinMenu`, Native Playback Trash Guard, 24MP Double Exposure Studio, Sony VENICE `BIG 6 (Home)` Screen + `REC Auto AWB/AE Lock`.
- [x] **v4.4 – v4.6.1:** 4K 200M High 4:2:2 (10-bit coded), Open Gate 3:2 + Auto `3:2` MP4 tag, Hardware LCD False Color + Beta 1D Log Display Assist, 56 Built-in 3D LUTs + 10-Axis Live Tune + 3D `.CUBE` Studio, Burst-Safe ~2–3s Double Exposure (`AVG FAST`), Opt-in Optional Mods.
- [x] **v4.7 / v4.7.1:** Open Gate `3:2 + LV` Live View Desqueeze (LCD + EVF), In-Camera Focus Bracketing (`PHOTO`, real `/DCIM` `.JPG`/`.ARW` confirmation), ~4× Faster USB Deploy (~25s), Custom `.BIN` Pack Naming & Readable Sony Creative Look Names.
- [x] **v4.8.0:** 3-layer Auto-Boot safety (`SD:/ABAYCINE_OFF` kill-switch + `boot.guard` + atomic `mv` + Battery ≥ 30%), In-Camera `Uninstall Auto-Boot`, **`BIG 6` Live Remaining Recording Time**, **Movie NR (Sharp) OFF**, On-SD 10-Axis LUT Recipe Persistence (`recipes.bin`), Selectable On-Camera Language Packs (`EN / VI / 中文`), Chinese Desktop/Web/README UI & automated macOS `.dmg` CI builds.
- [x] **v4.9.0 / v4.9.1:** **Hardware Rear LCD Anamorphic Desqueeze (`1.33× / 1.5× / 1.6×`)** via RTOS VPH (works in both 16:9 and Open Gate 3:2!), **Sticky BIG 6 Home** (`STBY` + SD card icon), **Native Tab 7 in `MenuA7C2`**, **8-Preset LCD Tint / WB Compensation**, **SD Settings & Active LUT Persistence (`settings.bin` v2)**, and **Hardware-Verified macOS USB Deploy (`ioreg` + `unmountDisk`)**.
- [x] **v5.0.0 (Current Latest):** **`XAVC S-I` (True All-Intra / Short-GOP + `300M V90`)** across all 25 XAVC S 4K & 1080p presets (ffprobe-verified `4K 24p 10-bit 4:2:2 + Open Gate 3:2 + All-Intra`!), **ABayCine Android USB-C OTG App (`.APK`)** (zero-PC, zero-Root deployer), **Open Gate 3:2 Auto-Disarm Safety Guard**, and **Native `Playback → Half-Shutter` Auto-Reload**.
- [ ] **v5.1+ — Future R&D:** **HDMI Both Screens**, **Face Track 120p**, **ARRI Curves**, **Android Mobile LUT Push**, and **Signed Windows Builds**.

---

## 🙏 Credits & Acknowledgments

ABayCine builds upon the incredible open-source reverse-engineering work of the Sony camera modding community:

- **[Sony-PMCA-RE](https://github.com/ma1co/Sony-PMCA-RE)** (`ma1co` & contributors, MIT License) — USB Mass Storage / Senser protocol (`vendor/pmca`).
- **[waisiwei17/sony-a7c-open-plugin](https://github.com/waisiwei17/sony-a7c-open-plugin)** (v0.5.1, PolyForm Noncommercial 1.0.0) & **[yyffqq261020-yu/sony-a7c-fw203-adapter](https://github.com/yyffqq261020-yu/sony-a7c-fw203-adapter)** — FW 2.03 runtime modules (`ScreenCal`, `ShutterSound`, `AspectCrop`, `MenuTouchFull`, `SoftSkinMenu` by `@reproducepark` PR #5), Sony SDS ADPCM encoder spec, and `zvc_fl4` interface.
- **[chanhf/sony-a7c-menu-touch-2.03](https://github.com/chanhf/sony-a7c-menu-touch-2.03)** — FW 2.03 live Playback state flag (`libObj + 0x13E90D0`).
- **[abetllacer/a7iii-mods-private](https://github.com/abetllacer/a7iii-mods-private)** (GPL-3.0) & **[AlphaPrism-dev/prism-research](https://github.com/AlphaPrism-dev/prism-research)** (`ivica00`, `AlexAzarcoya97`, MIT) — Pro 4:2:2 HRD `c1/c2` & `04/06` chroma descriptor, Open Gate 3:2 (`R726`) IMX410 sensor & Live View Desqueeze (`VphCalcPanelAutoAspectBars`) research, Focus Bracketing (`MSG_ID_STEP_FOCUS`) protocol, and Hardware LCD False Color palettes (`Rec.709`, `S-Log3`, `Atomos`, `Skin`) & 15-step greyscale legend design.
- **[nolan2628/ZVE10-Plugin](https://github.com/nolan2628/ZVE10-Plugin)** (GPL-3.0) & **Sony BIONZ X Modding Community** (`QAQLeonard` and contributors) — 56 pre-trained 3D LUT film simulations (`ZPLOOK01`), 10-axis color adjustment concept, and BIONZ X firmware research.
- **[MDHan/a7c2-fl23-macos](https://github.com/MDHan/a7c2-fl23-macos)** (MIT License) & **[libusb](https://libusb.info)** (LGPL-2.1) — macOS `ioreg` exact camera-disk unmount & `libusb` USB ownership capture sequence (`detach_kernel_driver` + `claim_interface`) adapted for ABayCine's macOS `.dmg` deployer.
- See [LICENSE](LICENSE) (GPL-3.0) and [NOTICE](NOTICE) for full license & non-commercial third-party module details.
- *Built with **Google Antigravity**.*

---

## 💬 Feedback, Testers & Update Cadence

Have feedback, suggestions, or bug reports after trying **ABayCine**? Drop a comment directly in the **[Feedback Thread (#1)](https://github.com/tinthien7918/ABayCine/issues/1)**!

> **🤝 Testers & Contributors Welcome:** Feedback, PRs, and real-world test reports are always welcome! Areas where extra testing helps most right now: long-duration **4K 200M 4:2:2 / Open Gate** stability & thermals, community modules (**`ShutterSound`**, **`AspectCrop`**, **`ScreenCal`**, **`REC Auto Lock`**), macOS `.dmg` pre-releases, and **Chinese (`中文`) translation** improvements.

> **Update Cadence:** ABayCine is a personal side project maintained in my spare time — I still check and reply to questions/bug reports during the week, while coding and new builds mostly happen on weekends. Thanks for your patience!

---

## ⚠️ Disclaimer

This project is an independent, non-commercial open-source research tool and is **not affiliated with, endorsed by, or connected to Sony Corporation** or any camera manufacturer. All trademarks belong to their respective owners. Software is provided **"AS-IS"** without any warranty of any kind. Modifying camera runtime memory or flash (Auto-Boot) carries inherent risks including crashes, data/SD corruption, overheating, or voiding your warranty. **You use this software entirely at your own risk**; the author and contributors accept no liability for any damage or loss.
