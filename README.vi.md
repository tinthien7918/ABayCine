<div align="center">

<a href="https://tinthien7918.github.io/ABayCine/">
  <img src="docs/favicon-192x192.png" alt="ABayCine Logo" width="78" height="78" />
</a>

# ABayCine
<sub>A Bảy Cine</sub>

**Bộ Mod Quay Phim & Chụp Ảnh Mã Nguồn Mở cho Sony α7C (`ILCE-7C`, FW `2.03`)**  
*Pure-RAM · Open Gate `3:2 + LV` · 4K 200M 4:2:2 · 56 Màu 3D LUT Tích Hợp · Focus Bracketing · False Color Phần Cứng*

<br />

<p>
  <a href="https://github.com/tinthien7918/ABayCine/releases/latest">
    <img src="https://img.shields.io/badge/⬇_Tải_Bản_v5.1.0_(.EXE_%2F_.DMG_%2F_.APK)-e8a838?style=for-the-badge&logoColor=090b10" alt="Download v5.1.0" height="34" />
  </a>
  &nbsp;
  <a href="https://tinthien7918.github.io/ABayCine/">
    <img src="https://img.shields.io/badge/🌐_Website_Chính_Thức-2563eb?style=for-the-badge&logoColor=white" alt="Official Website" height="34" />
  </a>
  &nbsp;
  <a href="https://drive.google.com/drive/folders/16cHDz-fJT94pcRCPNQbmq9y0seTivQh6?usp=sharing">
    <img src="https://img.shields.io/badge/📂_File_Mẫu_(Drive)-10b981?style=for-the-badge&logoColor=white" alt="Sample Files" height="34" />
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
  <strong>Ngôn ngữ:</strong>
  &nbsp;&nbsp;<a href="README.md">🇬🇧 English</a>
  &nbsp;&nbsp;·&nbsp;&nbsp;<strong>🇻🇳 Tiếng Việt</strong>
  &nbsp;&nbsp;·&nbsp;&nbsp;<a href="README.zh-CN.md">🇨🇳 简体中文</a>
  &nbsp;&nbsp;|&nbsp;&nbsp;<a href="https://github.com/tinthien7918/ABayCine/issues/1">💬 Góp ý &amp; Báo lỗi (#1)</a>
</p>

</div>

> [!TIP]
> **🚀 BẢN CHÍNH THỨC MỚI — [`v5.1.0 (Latest · Đã kiểm chứng trên máy thật)`](https://github.com/tinthien7918/ABayCine/releases/latest)**  
> Đã kiểm chứng thực tế trên Sony α7C FW 2.03: **`Var. Shutter (ECS)` điều khiển trực tiếp thanh ghi cảm biến IMX410 `SHR`** (thanh trượt Live View nút to tránh viền chết, hiện tốc lẻ thập phân + góc màn trập, preset `50Hz/60Hz/AUTO`), **Tốc siêu cao Silent 1/3-stop (`1/10000s → 1/32000s`, chỉ Silent — an toàn 100% màn trập cơ)**, **`Silent Shutter FX` độc lập** (tự phát tiếng màn trập điện `ObjSystemSound` + nháy viền liên tục, không cần `ShutterSound.mod`), **vá lỗi sọc xanh-vàng `4:2:2` trên 4K** (tự giữ 4K sạch `4:2:0`, 1080p giữ `4:2:2`), và vá `ld.so` + tự mount `/tmp_bt`!
>
> **Lưu ý Auto-Boot:** Giữ **Bluetooth = ON** (và **Chế độ máy bay = OFF**) trên α7C để Auto-Boot tự chạy khi bật nguồn *(nếu máy chưa từng ghép đôi điện thoại, bật tắt lại Bluetooth 1 lần sau khi lắp pin nếu cần; hỗ trợ Auto-Boot cả khi Airplane Mode ON sẽ có ở `v5.1.1`)*.

<p align="center">
  <img src="docs/images/cam_ecs_v51.jpg" alt="ABayCine v5.1.0 Thanh trượt Live View ECS & 1/32000s Silent" width="520" />
</p>

| ✨ Những gì bạn có trên Sony α7C FW 2.03 (Đã kiểm chứng trên máy thật) | Điểm nổi bật |
| :--- | :--- |
| ⚡ **`Var. Shutter (ECS)` & `1/10000s–1/32000s` Silent *(MỚI v5.1)*** | Điều khiển trực tiếp thanh ghi `SHR` cảm biến IMX410! Thanh trượt Live View nút to (`1/50.3s · 172.8°`, `50Hz/60Hz/AUTO`) trong `3 CINE` + 6 nấc `1/10K–1/32K` Silent trong `4 PHOTO`! |
| 🔇 **`Silent Shutter FX` độc lập *(MỚI v5.1)*** | `4 PHOTO → Âm & Viền Im Lặng`: tự phát tiếng màn trập điện gốc (`ObjSystemSound`) + nháy viền liên tục (`WHITE / GOLD / CORNERS / BLINK ONLY`) — **không cần cài `ShutterSound.mod`!** |
| 🎞️ **Open Gate `3:2 + LV` Giãn khung Live View *(MỚI v4.7)*** | Đọc full cảm biến IMX410 3:2 ở 4K 24p NTSC + **giãn khung 3:2 sống trên cả LCD & EVF** + tự gắn tag MP4 `3:2` + 4K 200M 4:2:2! |
| 🎯 **Focus Bracketing ngay trên máy *(MỚI v4.7)*** | `PHOTO → Focus Bracketing`: motor bước nét phần cứng + xác nhận file thật trong `A:/DCIM/` (`.JPG`/`.ARW`), 3–40 tấm, 0% skip! |
| 🎨 **56 Màu 3D LUT Tích Hợp + 10 Trục Sống + Đặt tên `.BIN` *(MỚI v4.7)*** | 56 màu 3D LUT nhúng sẵn trong RAM + 10 trục chỉnh màu + tự đặt tên gói `.BIN` & LUT Studio hỗ trợ toàn màn hình |
| 🌈 **False Color Phần Cứng LCD + Hỗ trợ xem Log** | `REC.709 / S-LOG3 / ATOMOS / SKIN` + thang 15 mức IRE + `SLOG3 709 / SLOG3 CINE / HLG 709` 1D LCD Assist *(Beta, 0% ảnh hưởng file)* |
| 📸 **Phơi sáng kép 24MP (~2–3s) & Nạp USB nhanh gấp ~4 lần** | Chống treo burst `captureStatus()` + `AVG FAST` (~2–3s) + chọn mod tùy thích (`All` / `Stills Minimal`) + nạp Pure-RAM chỉ ~25 giây |

> [!WARNING]
> **PHIÊN BẢN BETA:** Đây là dự án mã nguồn mở cá nhân phi lợi nhuận từ Việt Nam 🇻🇳, cung cấp nguyên trạng (**"as-is"**, chủ yếu mới test trên các clip ngắn; độ ổn định & nhiệt độ khi quay rất dài **chưa** được kiểm thử kỹ). Luôn thử trước bằng chế độ **Pure RAM** (ghi 0 byte vào Flash; tháo pin 5 giây là về zin 100%).

### 📸 Hình ảnh thực tế & Ảnh mẫu

| Menu v4.7 thiết kế mới (`CINE · Open Gate 3:2 + LV`) | Bảng chọn màu 4 cạnh kính mờ (`56 LUTs + Chỉnh 10 trục`) |
| :---: | :---: |
| ![Menu v4.7](docs/images/cam_menu_cine_v47.jpg) | ![LookPicker v4.7](docs/images/cam_look_list_v47.jpg) |

| Color & LUT Studio (Tự đặt tên `.BIN` · EN / VI / 中文) | Studio Tạo Tiếng Màn Trập (`.WAV/.MP3 → .BIN`) |
| :---: | :---: |
| ![Color & LUT Studio](docs/images/ui_luts_v471.jpg) | ![Shutter Sound Studio](docs/images/ui_shutter.jpg) |

| Bộ Nạp Mod & Firmware (Opt-in Mods · Pure RAM / Auto-Boot) | 🤖 App Android USB-C OTG (`.APK` · Không cần PC / Root!) |
| :---: | :---: |
| ![Mod & Firmware Deployer](docs/images/ui_deploy_v471.jpg) | <img src="docs/images/app_android_otg_v5.jpg" alt="ABayCine Android OTG App v5.0.0" width="260" /> |

| Ảnh mẫu Phơi sáng kép 24MP chụp trực tiếp trên máy |
| :---: |
| ![Ảnh mẫu Double Exposure 24MP](docs/images/sample_double_exposure_v47.jpg) |

---

## ✨ Tính năng chi tiết

### 1. Nâng cấp Video Bitrate & Quay Pro 4:2:2 (4K + 1080p High 4:2:2 10-bit Coded)
Chỉnh trực tiếp ngay trong **`3 CINE → Bitrate`** và **`3 CINE → Chroma 10b 4:2:2`** trên máy ảnh (chuẩn HRD `c1/c2` + chroma descriptor `04/06`):

| Hiển thị trên Menu (`3 CINE → Bitrate`) | XAVC S 4K (mức `100M`) | XAVC S HD 24–60p (mức `50M`) | XAVC S HD 100p/120p (mức `100M`) |
| :--- | :---: | :---: | :---: |
| **`STOCK`** | **100 Mbps** (Zin) | **50 Mbps** (Zin) | **100 Mbps** (Zin) |
| **`150/100/150`** | **150 Mbps** ✅ | **100 Mbps** | **150 Mbps** |
| **`200/194/200`** | **200 Mbps** ✅ | **194 Mbps** | **200 Mbps** |

- **`Chroma 10b 4:2:2` (`OFF` / `1080p` / `4K + HD`):**
  - **`4K + HD` (Đã kiểm chứng máy thật!):** Mở khóa quay **4K 24p/25p/30p High 4:2:2 (`Profile 122`, `yuv422p10le`) tới 200 Mbps** (`198–207 Mb/s` xác nhận bằng MediaInfo trên α7C FW 2.03!) cùng toàn bộ các mức 1080p `50M` và `100p/120p 100M`.
  - **Minh bạch kỹ thuật 100%:** **4:2:2 chroma subsampling thật** + **bộ mã hóa H.264 10-bit** (`yuv422p10le`, giúp giảm banding khi nén). Đầu vào YUV từ ISP BIONZ X vẫn là **8-bit** (không phải đọc cảm biến 10-bit thật như dòng BIONZ XR). **Full-Frame 0% crop thêm** trên cả `1080p 24–60p (50M)` và `1080p 100p/120p (100M)`!
  - **Thư mục tổng hợp file mẫu gốc (`ABayCine_test` — Video & Ảnh trên α7C thật):** [Google Drive](https://drive.google.com/drive/folders/16cHDz-fJT94pcRCPNQbmq9y0seTivQh6?usp=sharing)

### 2. Quay Open Gate `3:2 + LV` (Đọc Full Cảm Biến 4K 24p + Giãn Live View) — CẬP NHẬT v4.7!
- Bật/tắt trong **`CINE → Open Gate 3:2`** (`OFF` / **`3:2 + LV`**).
- Đọc **toàn bộ chiều cao 3:2 cảm biến IMX410** ở chế độ **XAVC S 4K 24p (NTSC)**, tự động **giãn Live View về đúng tỉ lệ 3:2 trên cả LCD lẫn EVF**, và chạy chung mượt mà với **4K 200M High 4:2:2 10-bit**!
- **Cách dùng an toàn (QUAN TRỌNG — Làm đúng thứ tự sau):**
  1. Đặt máy ở **NTSC**, **XAVC S 4K · 24p 100M**.
  2. Xoay vòng chế độ sang **Chụp ảnh (`P/A/S/M`)** → mở **`3 CINE`** → bật **`Open Gate 3:2 = 3:2 + LV`**.
  3. Xoay vòng chế độ sang **Movie (Quay phim)** — máy sẽ tự nạp lại chế độ đọc full 3:2!
  - **Tại sao không được bật/tắt khi đang ở Movie hoặc đổi sang 30p/HD/120p/PAL lúc đang ON?** Cảm biến IMX410 và DFE chỉ nạp bảng timing khi vừa chuyển vào chế độ Movie, và R726 nhắm đúng vào timing 4K 24p NTSC. Bật/tắt khi đang ở Movie hoặc đổi sang 30p/HD/120p/PAL lúc đang ON sẽ gây lệch timing → **không có tác dụng, lỗi hình hoặc treo máy**. *(100% Pure RAM: nếu lỡ treo, làm Full Cold Reset: tháo pin → gạt nguồn ON 5s → gạt OFF → đợi 10s → lắp pin lại là về zin 100%.)*
- **Tự gắn thẻ tỉ lệ `3:2` vào file MP4 (Đã kiểm chứng!):** Tự động hook `libmpr.so` lúc ghi MP4 `tkhd` để đánh dấu **`Display aspect ratio : 3:2` (`3840 × 2560`)** (và proxy `1280 × 853`), giúp trình phát & phần mềm dựng phim tự hiển thị đúng tỉ lệ 3:2! *(Với trình dựng bỏ qua tag MP4 như Premiere Pro: tạo sequence `3840 × 2560`, bỏ tick Uniform Scale, chỉnh Scale Height = `118.52%`.)*

| 16:9 Zin (`C2168.MP4` — Bị cắt trên/dưới) | Open Gate 3:2 + 4K 200M 4:2:2 (`C2169.MP4` — Full Cảm Biến 3:2) |
| :---: | :---: |
| ![16:9 Zin](docs/images/cam_opengate_stock_169.jpg) | ![Open Gate 3:2](docs/images/cam_opengate_32_422.jpg) |

### 2b. False Color Phần Cứng LCD + Hỗ trợ xem Log (Chỉ hiển thị màn hình)
- Chỉnh trong **`2 LOOK → LCD Monitor`** (`OFF` / **`REC.709`** / **`S-LOG3`** / **`ATOMOS`** / **`SKIN`** / **`SLOG3 709`** / **`SLOG3 CINE`** / **`HLG 709`**).
- **100% Chỉ tác động màn hình LCD (`VPH 0xF3445000`):**
  - **False Color (`REC.709 / S-LOG3 / ATOMOS / SKIN`):** Khử màu LCD (`R = G = B = Y`) và nạp bảng màu phơi sáng 3×33 nút kèm **thanh 15 mức IRE (`20 · 40 · 60 · 80 · 100`)**.
  - **Hỗ trợ hiển thị Log (`SLOG3 709 / SLOG3 CINE / HLG 709`, Beta):** Chồng đường cong tương phản 1D S-Log3/HLG trực tiếp lên bảng cân màu LCD gốc của Sony (`fc_bak_lut`) để dễ canh sáng khi quay Log — **0% ảnh hưởng file quay, ảnh chụp hay cổng HDMI!** *(Lưu ý: dùng đường cong 1D VPH để xem trước tương đối, không phải ma trận 3D đầy đủ.)*

| False Color LCD — `REC.709` | False Color LCD — `S-LOG3` |
| :---: | :---: |
| ![False Color Rec.709](docs/images/cam_falsecolor_rec709.jpg) | ![False Color S-Log3](docs/images/cam_falsecolor_slog3.jpg) |

### 2c. Focus Bracketing ngay trên máy (`PHOTO → Focus Bracketing`) — MỚI v4.7!
- Chụp tự động dịch chuyển nét ngay trên α7C (`3 / 5 / 7 / 10 / 15 / 25 / 40` tấm, bước nét `2 / 5 / 10 / 20 / 35 / 50`, chiều `FAR (+)` / `NEAR (-)`).
- Dùng lệnh motor lấy nét gốc `ObjCamera MSG_ID_STEP_FOCUS` (`libObj.so`) kết hợp **xác nhận file thật trong `A:/DCIM/` (`.JPG` hoặc `.ARW`)** — hỗ trợ thuần RAW, thuần JPG, RAW+JPG, phơi sáng lâu và mọi tốc độ thẻ nhớ với **0% skip tấm** (đã test thực tế 5/5 & 15/15 trên α7C).
- **Cách chụp khuyên dùng:** Chỉnh Drive Mode về **Single Shooting**, lấy nét vào **điểm gần nhất** của chủ thể, gạt sang **MF**, rồi bấm Start Focus Bracketing. Sau đó chồng nét bằng Photoshop (*Auto-Blend Layers → Stack Images*) hoặc Helicon Focus.
- **Bộ ảnh mẫu RAW + JPG gốc (5 tấm & 15 tấm trên α7C thật):** [Google Drive](https://drive.google.com/drive/folders/1-8CKo8ry77F7uJsFEuXA9Dcv7o2U-_jQ)

### 3. 56 Màu 3D LUT Tích Hợp + Chỉnh 10 Trục Sống + 3D `.CUBE` Studio
- **56 Màu 3D LUT phần cứng nhúng sẵn trong RAM (Không cần thẻ SD!):**
  - Đủ **405-word (`5×9×9`) 3D LUT YCbCr phần cứng** chạy thẳng trong ISP BIONZ X (ăn trực tiếp vào JPEG & MP4; file RAW `.ARW` giữ nguyên zin 100%): **Sony Creative Look (12, tên dễ đọc)** · **Fuji & Ricoh GR (18)** · **Kodak / Leica / Lumix (18)** · **ARRI / Hasselblad HNCS (8)**.
  - Đổi thẻ hay format thẻ SD thoải mái giữa buổi chụp mà không bao giờ mất 56 màu tích hợp!
- **Đủ 10 trục chỉnh màu phần cứng sống (`/proc/cine_lut`):**
  - **Trang 1/2 (Cơ bản):** `STR (10–100%)`, `CON (-9..+9)`, `HI (-9..+9)`, `SHD (-9..+9)`, `FAD (0..9)`, `SAT (-9..+9)`.
  - **Trang 2/2 (Mở rộng thời gian thực):** `B-A` (Ấm/Lạnh), `G-M` (Xanh/Hồng), `SP-S` (Tông vùng tối), `SP-H` (Tông vùng sáng), kèm `RESET` và so sánh `A/B` tức thì.
- **LookPicker Luxury Cinema HUD v3:** Dock 4 cạnh kính mờ (`alpha=215`) để trống hoàn toàn giữa Live View (chạm giữa so sánh A/B tức thì), chừa viền cảm ứng 10–12px né góc chết màn α7C, thao tác phím/vòng xoay 3 vùng mượt mà.
- **App Desktop `Màu & LUTs` (EN / VI / 中文):** Chuyển mọi file **3D `.CUBE` (17/33/65)** thành **3D LUT 405-word** (`ZVLOOK01` `.BIN` vào `SD:/ZVC/`) kèm tự đặt tên gói, xem trước A/B và nút chép nhanh 56 màu ra thẻ SD.

### 4. Phơi sáng kép 24MP ngay trên máy (`4 PHOTO`)
- **Ghép ảnh Double Exposure 24MP (`6000×4000`) trực tiếp trên máy**, lưu vào **`SD:/DOUBLE/DBL_XXXX.JPG`** (không cần PC, tốn < 1.2 MB RAM, có bảo vệ chống treo chụp liên thanh `captureStatus()`).
- **Auto 2-Shot + Bóng mờ Ghost Overlay trên Live View:** Chụp tấm 1 → tự hiện **lớp bóng mờ 55%** đè lên Live View để canh bố cục → chụp tấm 2 → tự động ghép (`AVG FAST` ~2–3s) và tự bật **Preview ngay trên LCD**!
- **5 chế độ hòa trộn + chỉnh Opacity 10%–100%:** `SCREEN`, `AVERAGE` (`AVG FAST` đường chạy DCT 4:2:2 siêu nhanh), `BRIGHT` (Lighten), `ADDITIVE` (Add), `DARK` (Darken).

### 5. Màn hình `BIG 6 (Home)` chuẩn Sony VENICE / FX6 & `REC Auto AWB/AE Lock`
- **Màn hình toàn phần `BIG 6 (Home)` (`1 HUD → Cinema HUD → BIG 6 HOME`):**
  - Hiển thị sống **Bitrate**, **ISO** (kèm `AUTO`), **Tốc màn trập (Shutter)**, **Khẩu độ (Iris)**, **Màu LUT đang bật**, **Cân bằng trắng (WB / Kelvin)**, **Timecode (`TCG`)**, trạng thái **`Stby` / `REC`**, **% Pin chuẩn xác**, và **2 cột Audio VU 30fps (15 vạch dB + Peak Hold phần cứng Sony)**.
  - **Chạm mở thẳng menu zin Sony + Tự quay lại BIG 6:** Chạm **ISO**, **Shutter** hoặc **WB** để chỉnh bằng giao diện zin của Sony — bấm **OK** hoặc **MENU** tự quay lại **BIG 6** với thông số mới!
  - **Thao tác trực tiếp:** Chạm **Bitrate** đổi `STOCK / 150M / 200M`, chạm **Look** mở **LookPicker**, chọn **Iris** rồi xoay **Control Wheel** đổi khẩu ngay trên Big 6, chạm **Lock** chọn `OFF / AWB / AE / BOTH`.
- **`MINI HUD` Live View + `REC Tally` thật (`1 HUD → Cinema HUD → MINI HUD / REC TALLY`):** Thanh thông số nhỏ gọn + viền đỏ báo quay thật.
- **Khóa tự động AWB/AE khi bấm quay (`3 CINE → REC Auto Lock`):** Tự khóa Cân bằng trắng (`AWB`), Phơi sáng (`AE`) hoặc cả hai (`AWB+AE`) khi bấm REC và tự mở khóa khi dừng *(đã tích hợp, hoan nghênh mọi người phụ test)*.

| Màn hình `BIG 6 (Home)` kiểu Sony VENICE / FX6 trên α7C (Audio VU 30fps + Thông số sống) |
| :---: |
| ![BIG 6 Home Screen](docs/images/cam_big6_home.jpg) |

### 6. Menu nổi 5 Tab thiết kế mới & LookPicker (56 LUTs + 10 Trục)
- **Menu nổi 5 Tab** (Mở bằng nút **Thùng rác/C** ngoài Live View hoặc **Vuốt từ mép trên xuống**; không làm mất Menu zin Sony):
  - **`HUD`:** 16 khung **Aspect Guides** (`2.76:1`, `2.39:1`, `16:9`, `4:5`, `9:16`...), **Guide Matte** (`LINE` / `DIM 50%`), **Markers** (`CROSS`, `CORNERS`, `BOTH`) và **Cinema HUD** (`OFF`, `BIG 6 HOME`, `MINI HUD`, `TALLY`).
  - **`LOOK`:** Mở **LookPicker (56 màu 3D LUT)**, **LUT Strength** (`10%–100%`), **A/B Bypass LUT** và **LCD Monitor** (False Color + Hỗ trợ Log 1D Beta).
  - **`CINE`:** **Bitrate** (`STOCK`, `150/100/150`, `200/194/200`), **Chroma 10b 4:2:2** (`OFF / 1080p / 4K + HD`), **REC Auto Lock** và **Open Gate 3:2** (`OFF / 3:2 + LV`).
  - **`PHOTO`:** **Double Exposure (24MP)**, **Auto 2-Shot**, **Preview Double** và **Focus Bracketing** (`3–40 tấm`).
  - **`SYSTEM`:** Bật/tắt **Trash/C Menu**, **Swipe Left Look**, **Swipe Top Menu** và **Reset All Mods**.

| Tab `LOOK` (`LCD Monitor · SLOG3 CINE`) | Tab `CINE` (`Open Gate 3:2 + LV`) | LookPicker 4 cạnh (`56 LUTs + 10 Trục`) |
| :---: | :---: | :---: |
| ![Look Tab v4.7](docs/images/cam_menu_look_v47.jpg) | ![Cine Tab v4.7](docs/images/cam_menu_cine_v47.jpg) | ![LookPicker v4.7](docs/images/cam_look_list_v47.jpg) |

| Khung tỉ lệ `HUD` (`2.76:1 + Dim 50%`) | Ảnh JPEG gốc chụp thẳng LUT (`Leica High-Contrast BW`) |
| :---: | :---: |
| ![HUD](docs/images/cam_aspect_276.jpg) | ![JPEG Sample 1](docs/images/sample_lut_jpeg_1.jpg) |

### 7. `Menu A7C2` & Bộ mở rộng cộng đồng FW 2.03 (`Tab 7 Mods`)
> *Lưu ý nguồn gốc & kiểm thử: **`MenuA7C2`** là module chính chủ do ABayCine (`tinthien7918`) phát triển. Các module còn lại (`ScreenCal`, `SoftSkinMenu`, `ShutterSound`, `AspectCrop`, `MenuTouchFull`) được **port/tích hợp lại và Anh hóa từ dự án nguồn mở của cộng đồng** (xem mục Ghi nhận nguồn mở). Trạng thái test thực tế: **`SoftSkinMenu`** đã test chạy tốt ✅; **`ScreenCal`** mở menu ổn (cần test sâu hơn); **`ShutterSound`** và **`AspectCrop`** **chưa test thực tế**.*
- **Cách mở:** Bấm **MENU → Tab 7 (`Mods` ★)** trên máy ảnh.
- **Menu A7C2 (`MenuA7C2.mod`):** Giao diện menu dọc phong cách α7C II.
- **Screen Cal (`ScreenCal.mod`):** Cân màu phần cứng màn hình LCD 8 trục (`R/G/B`, `Temp`, `Gamma`, `Sat`, `Hue`, `Bright`) + preset sRGB D65 (không ảnh hưởng file ảnh/video).
- **Soft Skin Menu (`SoftSkinMenu.mod`):** Mở khóa mục làm mịn da zin **`Soft Skin Effect`** (`Off / Low / Mid / High`) trong `📷1 → Tab 14 (Shooting Assist)` — *đã test chạy bình thường ✅*. *(⚠️ Lưu ý: nhớ tắt `Soft Skin Effect → Off` trên máy trước khi Restore Stock hoặc tháo pin!)*
- **Shutter Sound Studio (`ShutterSound.mod` + Tab Desktop):** Chuyển `.WAV / .MP3` sang **Sony SDS ADPCM (24 kHz)**, nghe thử và chép thẳng vào **`SD:/SOUNDS/*.bin`**.
- **Aspect Crop (`AspectCrop.mod`):** Crop JPEG không giảm chất lượng ngay trên máy (`XPan 65:24`, `2.39:1`, `4:5`, `9:16` → `SD:/CROP/`).
- **Cảm ứng toàn bộ Menu (`MenuTouchFull` v0.5.1) & Fix triệt để nút Thùng rác trong Playback:** Cảm ứng toàn bộ menu zin Sony, kết hợp cờ phần cứng `libObj + 0x13E90D0 == 0x100` — ngoài Live View mở Cine Menu, vào Playback trả về nút Xóa ảnh zin 100%!

| `Tab 7 (Mods)` | `Screen Cal` (8 Trục) | `Shutter Sound` | `Aspect Crop` |
| :---: | :---: | :---: | :---: |
| ![Tab Mods](docs/images/cam_tab_mods.jpg) | ![Screen Cal](docs/images/cam_screencal.jpg) | ![Shutter Sound](docs/images/cam_shuttersound.jpg) | ![Aspect Crop](docs/images/cam_aspectcrop.jpg) |

| `Soft Skin` (`📷1 → Shooting Assist`) | `Soft Skin` (Bật) | `Menu A7C2` |
| :---: | :---: | :---: |
| ![Soft Skin Menu](docs/images/cam_softskin_menu.jpg) | ![Soft Skin On](docs/images/cam_softskin_on.jpg) | ![Menu A7C2](docs/images/cam_menu_a7c2.jpg) |

---

## 🚀 Hướng dẫn cài đặt an toàn

1. **Yêu cầu:** Sony α7C (`ILCE-7C`) **FW 2.03**, Windows 10/11, **macOS** (Apple Silicon & Intel) hoặc **điện thoại Android hỗ trợ USB-C OTG** (`.APK`, không cần PC!), cáp dữ liệu USB-C, đặt máy ảnh `USB Connection → Mass Storage`:
   - **Windows:** Cài **Zadig** (`WinUSB` hoặc `libusb-win32`) cho **CẢ HAI** mã USB của máy ảnh:
     - **`054C:0D29`** (`ILCE-7C` — chế độ Mass Storage)
     - **`054C:0336`** (`Sony USB Device` — chế độ Service Mode; hiện ra trong Zadig ở lần đầu app chuyển máy sang Service Mode!)
   - **macOS:** Tải bản `.dmg` (`arm64` cho M1–M4, `x64` cho Intel), kéo `ABayCine.app` vào `Applications`, rồi mở từ Terminal bằng `sudo` (để macOS cấp quyền detach `IOUSBMassStorageDriver`):
     ```bash
     sudo /Applications/ABayCine.app/Contents/MacOS/ABayCine
     ```
2. **Thứ tự cắm cáp USB (QUAN TRỌNG):**
   - **Rút cáp USB ra trước** → bật máy chờ lên **Live View (3–5 giây)**.
   - **Sau đó mới cắm cáp USB.** *(Cắm cáp sẵn lúc bật nguồn khiến máy không cấp xung ISP, gây khởi động lại khi nạp `zvc_fl4.ko`.)*
3. Mở **`ABayCine_v491.exe`** (hoặc chạy `sudo` trên macOS như trên) → chọn các mod tùy chọn (`All Mods` hoặc `Stills Minimal`) → chọn **`Thử trên RAM (Khuyên dùng)`** hoặc **`Auto-Boot`** → bấm **`Nạp vào Máy ảnh`** (~25 giây!) → rút cáp USB khi báo hoàn tất.
   - **Mẹo Pure-RAM lần đầu:** Sau khi rút cáp USB, bấm nút **MENU** 1 lần trên máy ảnh (để `mlv2` kích Tab 7 Mods) rồi thoát ra — nút **Thùng rác/C** sẽ mở ABayCine Menu ngay lập tức!
   - **Lưu ý Auto-Boot & Cách xử lý khi treo máy:** Sau khi cài **Auto-Boot**, rút pin ~5s rồi lắp lại, bật máy đợi ~5–10 giây để mod tự nạp. Nếu chẳng may **bị treo máy khi đang dùng Auto-Boot** (ví dụ đổi nhầm mode lúc bật Open Gate), **đừng hoảng** — Open Gate, 4:2:2, Bitrate và False Color **luôn khởi động ở trạng thái `OFF` (zin)** trên RAM; chỉ cần **Full Cold Reset** (**rút pin → gạt nguồn ON 5s xả tụ → gạt OFF → đợi 10s → lắp pin lại**) là máy lên bình thường. Muốn gỡ hẳn Auto-Boot thì cắm USB bấm **`Restore Stock`** trong app. *(Khuyên test tính năng mới bằng **Pure RAM** trước, tuyệt đối không rút cáp hay tháo pin giữa chừng lúc đang nạp/gỡ Auto-Boot vì hiện chưa có công cụ cứu brick phần cứng.)*
4. **Thao tác nhanh trên máy:**
   - **Nút Thùng rác/C** (ngoài Live View) hoặc **Vuốt từ mép trên xuống** = Mở/đóng **ABayCine Menu** (`1 HUD · 2 LOOK · 3 CINE · 4 PHOTO · 5 SYS`). Trong **Playback**, nút Thùng rác hoạt động 100% như nút **Xóa ảnh zin**!
   - **Vuốt từ mép trái sang** = Mở nhanh **LookPicker (56 màu 3D LUT + 10 trục sống)**.
   - **MENU → Tab 7 (`Mods`)** = Truy cập `Screen Cal`, `Soft Skin Menu`, `Shutter Sound`, `Aspect Crop`, `Menu Touch Full`, `Menu A7C2` và `CineA7C v3`.
   - **Nhấn nửa cò chụp** = Thoát menu nổi ngay lập tức.

### 🤖 Không rành công nghệ? Copy Prompt này dán vào ChatGPT / Gemini / Claude
Nếu bạn chưa từng dùng Zadig, Terminal hay gặp lỗi lúc cắm USB, chỉ cần **copy nguyên khung dưới đây dán vào ChatGPT / Gemini / Claude** — AI sẽ cầm tay chỉ việc từng bước siêu dễ hiểu và giúp bạn sửa lỗi ngay:

```text
Mình không rành công nghệ và muốn cài ABayCine (https://github.com/tinthien7918/ABayCine) một cách an toàn cho máy ảnh Sony a7C (ILCE-7C).
Hãy đóng vai trợ lý hướng dẫn từng bước thật dễ hiểu và tuân thủ đúng các nguyên tắc sau:
1. Đầu tiên, chỉ hỏi mình đúng 3 câu ngắn gọn:
   - Mình đang dùng máy tính gì? (Windows / Mac chip M1-M4 / Mac Intel)
   - Máy ảnh Sony a7C của mình đã đúng Firmware 2.03 chưa? (Menu -> Setup -> Version)
   - Mình đã tải bản mới nhất v5.0.0+ từ GitHub Releases chưa?
2. Hướng dẫn TỪNG BƯỚC MỘT bằng ngôn ngữ đời thường (tránh thuật ngữ khó), chờ mình xác nhận xong mới qua bước tiếp theo.
3. LUÔN hướng dẫn chạy chế độ **Pure RAM** trước (ghi 0 byte vào Flash, tháo pin 5 giây là về zin 100%). Không hướng dẫn cài Auto-Boot cho đến khi Pure RAM đã chạy ngon.
4. Các quy tắc kỹ thuật bắt buộc phải nhắc đúng:
   - Trên máy ảnh: đặt USB Connection = "Mass Storage".
   - Thứ tự cắm cáp BẮT BUỘC: Rút cáp USB -> Bật máy ảnh chờ hiện Live View 3-5 giây -> RỒI MỚI cắm cáp USB-C (tránh máy bị tự khởi động lại lúc nạp zvc_fl4.ko).
   - Trên Windows: dùng Zadig (Options -> List All Devices) gắn driver WinUSB cho CẢ HAI mã `054C:0D29` (ILCE-7C) và `054C:0336` (Sony USB Device, xuất hiện khi máy chuyển sang Service Mode).
   - Trên macOS: kéo ABayCine.app vào Applications, rồi mở Terminal chạy `sudo /Applications/ABayCine.app/Contents/MacOS/ABayCine` (KHÔNG bấm Eject ổ đĩa trong Finder; app tự unmount bằng ioreg + diskutil).
   - Sau khi nạp Pure RAM xong: rút cáp USB -> bấm nút MENU 1 lần trên máy ảnh (để kích Tab 7 Mods) -> thoát Menu -> bấm nút Thùng rác/C để mở ABayCine Menu.
5. Khi mình gửi ảnh chụp màn hình hoặc dòng log lỗi, hãy giải thích ngắn gọn lý do bị lỗi và chỉ đúng thao tác tiếp theo cần bấm. Không yêu cầu mình gõ lệnh flash rủi ro hay gửi mật khẩu máy tính vào khung chat.
```

---

## 🗺️ Lộ trình phát triển

*Toàn bộ tính năng tương lai đều ưu tiên **Pure-RAM / an toàn hàng đầu** với kiểm tra chữ ký phần cứng:*

- [x] **v4.0 – v4.3:** `ScreenCal`, `ShutterSound` + Studio, `AspectCrop`, `SoftSkinMenu`, Fix nút Xóa zin Playback, Phơi sáng kép 24MP, Màn hình `BIG 6 (Home)` chuẩn VENICE + `REC Auto AWB/AE Lock`.
- [x] **v4.4 – v4.6.1:** 4K 200M High 4:2:2 (10-bit coded), Open Gate 3:2 + tự gắn tag `3:2`, False Color LCD phần cứng + Hỗ trợ Log 1D Beta, 56 màu 3D LUT + 10 trục sống + Studio `.CUBE`, Phơi sáng kép nhanh ~2–3s (`AVG FAST`), Chọn mod Opt-in.
- [x] **v4.7 / v4.7.1:** Open Gate `3:2 + LV` giãn khung Live View (LCD + EVF), Focus Bracketing trên máy (`PHOTO`, xác nhận file thật `/DCIM`), Nạp USB nhanh gấp ~4 lần (~25s), Tự đặt tên gói `.BIN` & Tên màu Sony dễ đọc.
- [x] **v4.8.0:** Bảo vệ Auto-Boot 3 lớp (`SD:/ABAYCINE_OFF` + `boot.guard` + cài nguyên tử `mv` + Pin ≥ 30%), Gỡ Auto-Boot ngay trên máy, **Thời lượng quay còn lại sống trên `BIG 6`**, **Tắt khử nhiễu quay phim Movie NR (Sharp)**, Lưu công thức LUT 10 trục lên SD (`recipes.bin`), Gói ngôn ngữ trên máy (`EN / VI / 中文`), giao diện tiếng Trung & CI build macOS `.dmg`.
- [x] **v4.9.0 / v4.9.1:** **Anamorphic Desqueeze phần cứng VPH (`1.33× / 1.5× / 1.6×`)** trên LCD (chạy ngon cả 16:9 lẫn Open Gate 3:2!), **Sticky BIG 6 Home** (`STBY` + icon thẻ SD), **Tab 7 Native trong `MenuA7C2`**, **8 preset LCD Tint / WB**, **Tự lưu cấu hình & LUT đang chọn ra SD (`settings.bin` v2)**, và **Cài USB trên macOS đã kiểm chứng thực tế (`ioreg` + `unmountDisk`)**.
- [x] **v5.0.0 (Bản mới nhất):** **`XAVC S-I` (All-Intra thật / Short-GOP + `300M V90`)** trên toàn bộ 25 preset 4K & 1080p (`ffprobe` xác nhận **`4K 24p 10-bit 4:2:2 + Open Gate 3:2 + All-Intra`**!), **App Android USB-C OTG (`.APK`)** (không cần PC, không cần Root), **Khóa an toàn tự nhả Open Gate 3:2**, và **Auto-reload `Playback → Half-Shutter` chuẩn zin**.
- [ ] **v5.1+ — R&D tiếp theo:** **HDMI Both Screens**, **Face Track 120p**, **ARRI Curves**, **Đẩy LUT trực tiếp từ Android**, và **Bản Windows ký số**.

---

## 🙏 Ghi nhận nguồn mở

ABayCine được xây dựng dựa trên công trình dịch ngược mã nguồn mở tuyệt vời của cộng đồng mod máy ảnh Sony:

- **[Sony-PMCA-RE](https://github.com/ma1co/Sony-PMCA-RE)** (`ma1co` & contributors, MIT License) — Giao thức USB Mass Storage / Senser (`vendor/pmca`).
- **[waisiwei17/sony-a7c-open-plugin](https://github.com/waisiwei17/sony-a7c-open-plugin)** (v0.5.1, PolyForm Noncommercial 1.0.0) & **[yyffqq261020-yu/sony-a7c-fw203-adapter](https://github.com/yyffqq261020-yu/sony-a7c-fw203-adapter)** — Các module FW 2.03 (`ScreenCal`, `ShutterSound`, `AspectCrop`, `MenuTouchFull`, `SoftSkinMenu` bởi `@reproducepark` PR #5), đặc tả Sony SDS ADPCM và giao diện `zvc_fl4`.
- **[chanhf/sony-a7c-menu-touch-2.03](https://github.com/chanhf/sony-a7c-menu-touch-2.03)** — Cờ trạng thái Playback trực tiếp FW 2.03 (`libObj + 0x13E90D0`).
- **[abetllacer/a7iii-mods-private](https://github.com/abetllacer/a7iii-mods-private)** (GPL-3.0) & **[AlphaPrism-dev/prism-research](https://github.com/AlphaPrism-dev/prism-research)** (`ivica00`, `AlexAzarcoya97`, MIT) — Nghiên cứu Pro 4:2:2 HRD `c1/c2` & `04/06`, Open Gate 3:2 (`R726`) IMX410 & giãn Live View (`VphCalcPanelAutoAspectBars`), giao thức Focus Bracketing (`MSG_ID_STEP_FOCUS`), bảng màu Hardware LCD False Color (`Rec.709`, `S-Log3`, `Atomos`, `Skin`) & thang 15 mức IRE.
- **[nolan2628/ZVE10-Plugin](https://github.com/nolan2628/ZVE10-Plugin)** (GPL-3.0) & **Cộng đồng Mod Sony BIONZ X** (`QAQLeonard` và contributors) — 56 màu 3D LUT (`ZPLOOK01`), ý tưởng chỉnh màu 10 trục và nghiên cứu firmware BIONZ X.
- **[MDHan/a7c2-fl23-macos](https://github.com/MDHan/a7c2-fl23-macos)** (MIT License) & **[libusb](https://libusb.info)** (LGPL-2.1) — Tham khảo quy trình gỡ ổ đĩa máy ảnh chính xác bằng `ioreg` + `diskutil unmountDisk` và chiếm quyền USB `libusb` (`detach_kernel_driver` + `claim_interface`) cho bản ABayCine macOS `.dmg`.
- Xem [LICENSE](LICENSE) (GPL-3.0) và [NOTICE](NOTICE) để biết chi tiết giấy phép & các module phi thương mại bên thứ ba.
- *Built with **Google Antigravity**.*

---

## 💬 Góp ý, Tester & Lịch cập nhật

Bạn dùng thử **ABayCine** thấy ổn hay gặp lỗi gì cứ để lại bình luận trực tiếp tại **[Luồng Góp ý (#1)](https://github.com/tinthien7918/ABayCine/issues/1)** nhé!

> **🤝 Hoan nghênh Tester & Cộng tác viên:** Rất mong mọi người phụ test quay dài **4K 200M 4:2:2 / Open Gate** (độ ổn định & nhiệt độ), các module cộng đồng (**`ShutterSound`**, **`AspectCrop`**, **`ScreenCal`**, **`REC Auto Lock`**), bản macOS `.dmg` pre-release hoặc gửi PR cải thiện bản dịch / tính năng cho **v4.8**.

> **Lịch cập nhật:** Dự án cá nhân được duy trì vào thời gian rảnh — mình vẫn xem và trả lời thắc mắc/báo lỗi trong tuần, còn việc code và ra bản build mới chủ yếu thực hiện vào cuối tuần. Cảm ơn mọi người đã thông cảm!

---

## ⚠️ Miễn trừ trách nhiệm

Dự án này là công cụ nghiên cứu mã nguồn mở cá nhân, **phi lợi nhuận**, và **không liên kết hay được ủy quyền bởi Sony Corporation** hay bất kỳ hãng máy ảnh nào. Phần mềm được cung cấp nguyên trạng (**"AS-IS"**), không đi kèm bảo hành. Việc can thiệp RAM hoặc bộ nhớ máy (Auto-Boot) luôn tiềm ẩn rủi ro (treo máy, lỗi thẻ nhớ, quá nhiệt, mất bảo hành hãng...). **Người dùng tự chịu hoàn toàn trách nhiệm khi sử dụng**; tác giả và cộng đồng không chịu trách nhiệm cho bất kỳ hư hại hay mất mát dữ liệu nào phát sinh.
