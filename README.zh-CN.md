<div align="center">

<a href="https://tinthien7918.github.io/ABayCine/">
  <img src="docs/favicon-192x192.png" alt="ABayCine Logo" width="78" height="78" />
</a>

# ABayCine
<sub>A Bảy Cine</sub>

**Sony α7C (`ILCE-7C`, FW `2.03`) 开源电影与摄影增强套件**  
*纯内存运行 · Open Gate `3:2 + LV` · 4K 200M 4:2:2 · 内置 56 款 3D LUT · 机内景深包围 · 硬件伪色*

<br />

<p>
  <a href="https://github.com/tinthien7918/ABayCine/releases/latest">
    <img src="https://img.shields.io/badge/⬇_下载_v5.1.0_(.EXE_%2F_.DMG_%2F_.APK)-e8a838?style=for-the-badge&logoColor=090b10" alt="Download v5.1.0" height="34" />
  </a>
  &nbsp;
  <a href="https://tinthien7918.github.io/ABayCine/">
    <img src="https://img.shields.io/badge/🌐_官方网站-2563eb?style=for-the-badge&logoColor=white" alt="Official Website" height="34" />
  </a>
  &nbsp;
  <a href="https://drive.google.com/drive/folders/16cHDz-fJT94pcRCPNQbmq9y0seTivQh6?usp=sharing">
    <img src="https://img.shields.io/badge/📂_实拍样片_(Drive)-10b981?style=for-the-badge&logoColor=white" alt="Sample Files" height="34" />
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
  <strong>语言：</strong>
  &nbsp;&nbsp;<a href="README.md">🇬🇧 English</a>
  &nbsp;&nbsp;·&nbsp;&nbsp;<a href="README.vi.md">🇻🇳 Tiếng Việt</a>
  &nbsp;&nbsp;·&nbsp;&nbsp;<strong>🇨🇳 简体中文</strong>
  &nbsp;&nbsp;|&nbsp;&nbsp;<a href="https://github.com/tinthien7918/ABayCine/issues/1">💬 反馈与建议 (#1)</a>
</p>

</div>

> [!TIP]
> **🚀 全新正式版 — [`v5.1.0 (Latest · 实机验证通过)`](https://github.com/tinthien7918/ABayCine/releases/latest)**  
> 已在 Sony α7C FW 2.03 实机验证：**实时 IMX410 传感器 `Var. Shutter (ECS)` 可变电子快门**（取景界面大按钮悬浮滑块、小数快门+快门角度、`50Hz/60Hz/AUTO` 抗频闪扫描）、**1/3 档超高速静音快门（`1/10000s → 1/32000s`，仅限静音模式）**、**独立 `Silent Shutter FX` 静音快门反馈**（原生 `ObjSystemSound` 快门声+边框闪烁，无需 `ShutterSound.mod`）、**4K `4:2:2` 色度条纹自动防护**（4K 保持纯净 `4:2:0`，1080p 保留 `4:2:2`）以及 Auto-Boot 修复！
>
> **Auto-Boot 提示：** 冷启动自动加载请保持机身 **蓝牙 = 开**（**飞行模式 = 关**）；若机身从未配对过手机，拔电池开机后如未出现菜单可开关一次蓝牙（`v5.1.1` 将完善飞行模式自启）。

<p align="center">
  <img src="docs/images/cam_ecs_v51.jpg" alt="ABayCine v5.1.0 实时可变电子快门 ECS 与 1/32000s 静音快门" width="520" />
</p>

| ✨ Sony α7C FW 2.03 实机已验证功能 | 核心亮点 |
| :--- | :--- |
| ⚡ **实时 IMX410 `Var. Shutter (ECS)` & `1/10000s–1/32000s` 静音快门 *(v5.1 新增)*** | 直接控制 IMX410 硬件 `SHR` 寄存器！`3 CINE` 内置防误触大按钮取景滑块（`1/50.3s · 172.8°`、`50Hz/60Hz/AUTO`）+ `4 PHOTO` 1/3 档 `1/10K–1/32K` 高速静音快门！ |
| 🔇 **独立 `Silent Shutter FX` 静音快门反馈 *(v5.1 新增)*** | `4 PHOTO → 静音快门反馈`：原生电子快门音效（`ObjSystemSound`）+ 连拍边框闪烁（`WHITE / GOLD / CORNERS / BLINK ONLY`），**无需安装 `ShutterSound.mod`！** |
| 🎞️ **Open Gate `3:2 + LV` 取景反挤压 *(v4.7 新增)*** | 4K 24p NTSC 下完整读取 IMX410 3:2 高度 + **后置 LCD 与 EVF 实时 3:2 反挤压取景** + 自动写入 `3:2` MP4 标签 + 4K 200M 4:2:2！ |
| 🎯 **机内景深包围对焦 Focus Bracketing *(v4.7 新增)*** | `PHOTO → Focus Bracketing`：硬件马达步进对焦 + 真实 `A:/DCIM/` 文件确认（`.JPG`/`.ARW`），支持 3–40 张，0% 漏拍！ |
| 🎨 **内置 56 款 3D LUT + 10 轴调色 + 自定义 `.BIN` 命名 *(v4.7 新增)*** | 56 款 3D LUT 常驻内存 + 10 轴实时调色 + 自定义 `.BIN` 文件名与支持全屏的桌面端 LUT 工坊 |
| 🌈 **硬件 LCD 伪色 + 仅监看 Log 还原辅助** | `REC.709 / S-LOG3 / ATOMOS / SKIN` + 15 级 IRE 图例 + `SLOG3 709 / SLOG3 CINE / HLG 709` 1D LCD 辅助 *(Beta，0% 影响成片)* |
| 📸 **防连拍 24MP 双重曝光 (~2–3 秒) & ~4 倍提速 USB 部署** | 硬件 `captureStatus()` 防连拍保护 + `AVG FAST` (~2–3 秒) + 按需勾选模块（`All` / `Stills Minimal`）+ 约 25 秒纯内存部署 |

> [!WARNING]
> **测试版声明：** 本项目为个人非营利开源实验性测试版，按现状（**"as-is"**）提供（目前主要测试短片段，长时间录制稳定性与发热**尚未**经过深度压力测试）。建议始终优先使用 **Pure RAM（纯内存）** 模式测试（向相机闪存写入 0 字节；拔电池 5 秒即可 100% 恢复原厂状态）。

### 📸 实机截图与样片

| 全新 v4.7 机内菜单（`CINE · Open Gate 3:2 + LV`） | 四边半透明 LookPicker（`56 款 LUT + 10 轴调色`） |
| :---: | :---: |
| ![v4.7 机内菜单](docs/images/cam_menu_cine_v47.jpg) | ![v4.7 LookPicker](docs/images/cam_look_list_v47.jpg) |

| 桌面端色彩与 LUT 工坊（自定义 `.BIN` 命名 · EN / VI / 中文） | 桌面端电子快门声工坊（`.WAV/.MP3 → .BIN`） |
| :---: | :---: |
| ![Color & LUT Studio](docs/images/ui_luts_v471.jpg) | ![Shutter Sound Studio](docs/images/ui_shutter.jpg) |

| 模块与固件部署器（按需勾选 · Pure RAM / Auto-Boot） | 🤖 Android USB-C OTG 应用（`.APK` · 免电脑 / 免 Root！） |
| :---: | :---: |
| ![Mod & Firmware Deployer](docs/images/ui_deploy_v471.jpg) | <img src="docs/images/app_android_otg_v5.jpg" alt="ABayCine Android OTG App v5.0.0" width="260" /> |

| 机内 24MP 双重曝光实拍样片 |
| :---: |
| ![24MP 双重曝光样片](docs/images/sample_double_exposure_v47.jpg) |

---

## ✨ 核心功能详解

### 1. 升级视频码率 & 专业 4:2:2（4K + 1080p High 4:2:2 10-bit 编码）
可在相机内 **`3 CINE → Bitrate`** 和 **`3 CINE → Chroma 10b 4:2:2`** 实时调节（标准 HRD `c1/c2` 码率缩放 + `04/06` 色度描述符）：

| 菜单显示 (`3 CINE → Bitrate`) | XAVC S 4K (`100M` 档位) | XAVC S HD 24–60p (`50M` 档位) | XAVC S HD 100p/120p (`100M` 档位) |
| :--- | :---: | :---: | :---: |
| **`STOCK`** | **100 Mbps** (原厂) | **50 Mbps** (原厂) | **100 Mbps** (原厂) |
| **`150/100/150`** | **150 Mbps** ✅ | **100 Mbps** | **150 Mbps** |
| **`200/194/200`** | **200 Mbps** ✅ | **194 Mbps** | **200 Mbps** |

- **`Chroma 10b 4:2:2`（`OFF` / `1080p` / `4K + HD`）：**
  - **`4K + HD`（实机验证！）：** 解锁 **4K 24p/25p/30p High 4:2:2 (`Profile 122`, `yuv422p10le`) 最高 200 Mbps**（α7C FW 2.03 实机 MediaInfo 实测 `198–207 Mb/s`），同时支持所有 1080p `50M` 与 `100p/120p 100M` 档位。
  - **100% 透明技术说明：** **真 4:2:2 色度采样** + **10-bit H.264 编码管线**（`yuv422p10le`，有效减少压缩色带）。BIONZ X ISP 的 YUV 输入仍为 **8-bit**（并非 BIONZ XR 机型的真 10-bit 传感器读出）。**`1080p 24–60p (50M)` 与 `1080p 100p/120p (100M)` 均为全画幅 0% 额外裁切！**
  - **所有 α7C 实拍样片合集（`ABayCine_test` — 视频与照片原始样片）：** [Google Drive 文件夹](https://drive.google.com/drive/folders/16cHDz-fJT94pcRCPNQbmq9y0seTivQh6?usp=sharing)

### 2. 片门全开 Open Gate `3:2 + LV`（4K 24p 全传感器读出 + 实时取景反挤压）— v4.7 升级！
- 在 **`CINE → Open Gate 3:2`** 中切换（`OFF` / **`3:2 + LV`**）。
- 在 **XAVC S 4K 24p (NTSC)** 下读取 **IMX410 传感器完整 3:2 高度**，自动在**机身 LCD 与 EVF 实时反挤压显示标准 3:2 构图**，并可与 **4K 200M High 4:2:2 10-bit** 同时开启！
- **安全使用步骤（重要 — 请严格按以下顺序操作）：**
  1. 将相机设为 **NTSC**、**XAVC S 4K · 24p 100M**。
  2. 将模式拨盘转到**拍照模式（`P/A/S/M`）** → 打开 **`3 CINE`** → 开启 **`Open Gate 3:2 = 3:2 + LV`**。
  3. 再将模式拨盘转到**视频模式（Movie）** —— 相机即会重新加载完整 3:2 传感器读出！
  - **为什么不能在视频模式下直接开关，或开启时切到 30p/HD/120p/PAL？** IMX410 传感器与 DFE 管线仅在进入视频模式时加载时序/窗口表，且 R726 仅针对 4K 24p NTSC 时序路径。在视频实时取景/录制中切换，或在开启时切到 30p/HD/120p/PAL，会导致传感器与前端时序不匹配，从而**无效、花屏或死机**。*（100% 纯内存运行：若不慎死机，请执行彻底冷重置：拔出电池 → 开关拨至 ON 5 秒放完余电 → 拨回 OFF → 等待 10 秒 → 重新装入电池。）*
- **自动写入 `3:2` 视频比例标签（实机验证！）：** 运行时自动 Hook `libmpr.so` 的 MP4 `tkhd` 封装器，为 Open Gate 视频自动写入 **`Display aspect ratio : 3:2`（`3840 × 2560`）**（代理文件为 `1280 × 853`），播放器和剪辑软件可直接按 3:2 正常显示！*（若部分剪辑软件忽略 MP4 显示比例标签，如 Premiere Pro：新建 `3840 × 2560` 序列，取消勾选“等比缩放”，将“缩放高度”设为 `118.52%` 即可。）*

| 原厂 16:9（`C2168.MP4` — 上下裁切） | Open Gate 3:2 + 4K 200M 4:2:2（`C2169.MP4` — 完整 3:2 传感器） |
| :---: | :---: |
| ![原厂 16:9](docs/images/cam_opengate_stock_169.jpg) | ![Open Gate 3:2](docs/images/cam_opengate_32_422.jpg) |

### 2b. 硬件 LCD 伪色（False Color）+ 仅监看 Log 还原辅助
- 在 **`2 LOOK → LCD Monitor`** 中切换（`OFF` / **`REC.709`** / **`S-LOG3`** / **`ATOMOS`** / **`SKIN`** / **`SLOG3 709`** / **`SLOG3 CINE`** / **`HLG 709`**）。
- **100% 仅作用于机身屏幕（后置 LCD 硬件 VPH `0xF3445000`）：**
  - **伪色（`REC.709 / S-LOG3 / ATOMOS / SKIN`）：** 将 LCD 色度归零（`R = G = B = Y`）并加载 3×33 节点曝光伪色表，附带实时 **15 级灰阶 IRE 图例（`20 · 40 · 60 · 80 · 100`）**。
  - **仅监看 Log 还原辅助（`SLOG3 709 / SLOG3 CINE / HLG 709`，Beta）：** 直接在索尼原厂 LCD 校准表（`fc_bak_lut`）上叠加 1D S-Log3/HLG 反差曲线，便于在录制灰片 Log 时直观判断曝光与反差 —— **对录制视频、照片和 HDMI 输出 0% 影响！** *（说明：此为 1D VPH 曲线，提供近似色彩/反差预览，非完整 3D 矩阵转换。）*

| 硬件 LCD 伪色 — `REC.709` | 硬件 LCD 伪色 — `S-LOG3` |
| :---: | :---: |
| ![False Color Rec.709](docs/images/cam_falsecolor_rec709.jpg) | ![False Color S-Log3](docs/images/cam_falsecolor_slog3.jpg) |

### 2c. 机内景深合成包围对焦（`PHOTO → Focus Bracketing`）— v4.7 新增！
- 直接在 α7C 上自动步进对焦连拍（`3 / 5 / 7 / 10 / 15 / 25 / 40` 张，步幅 `2 / 5 / 10 / 20 / 35 / 50`，方向 `FAR (+)` / `NEAR (-)`）。
- 调用索尼原生 `ObjCamera MSG_ID_STEP_FOCUS` 对焦马达指令（`libObj.so`），配合 **真实 `A:/DCIM/` 写入文件确认机制（`.JPG` 或 `.ARW`）** —— 兼容纯 RAW、纯 JPG、RAW+JPG、长曝光及各种速度的 SD 卡，实现 **0% 漏拍**（已在 α7C 实机验证 5/5 与 15/15 全成功）。
- **推荐设置：** 驱动模式设为**单张拍摄（Single Shooting）**，先对焦至主体**最近点**，切换为 **MF（手动对焦）**，然后启动 Focus Bracketing。拍完后在 Photoshop（*自动混合图层 → 堆叠图像*）或 Helicon Focus 中合成即可。
- **实机 RAW + JPG 样片（5 张与 15 张实拍）：** [Google Drive 文件夹](https://drive.google.com/drive/folders/1-8CKo8ry77F7uJsFEuXA9Dcv7o2U-_jQ)

### 3. 内置 56 款硬件 3D LUT + 10 轴实时调色 + 桌面 3D `.CUBE` 工坊
- **内置 56 款硬件 3D LUT 胶片模拟（常驻内存 — 无需 SD 卡！）：**
  - 完整 **405-word（`5×9×9`）YCbCr 硬件 3D LUT** 直接写入 BIONZ X ISP 管线（直出到 JPEG 照片和 MP4 视频；RAW `.ARW` 保持 100% 原始无损）：**Sony Creative Look (12，可读名称)** · **Fuji & Ricoh GR (18)** · **Kodak / Leica / Lumix (18)** · **ARRI / Hasselblad HNCS (8)**。
  - 外拍随时更换或格式化 SD 卡，都不会丢失内置 56 款胶片色彩！
- **10 轴硬件实时调色（通过 `/proc/cine_lut` 无限次实时更新）：**
  - **第 1/2 页（基础 ISP）：** `STR (10–100%)` 强度、`CON (-9..+9)` 对比度、`HI (-9..+9)` 高光、`SHD (-9..+9)` 阴影、`FAD (0..9)` 褪色、`SAT (-9..+9)` 饱和度。
  - **第 2/2 页（进阶实时）：** `B-A`（蓝↔琥珀色温）、`G-M`（绿↔品红色调）、`SP-S`（阴影分离色调）、`SP-H`（高光分离色调），并支持一键 `RESET` 重置与 `A/B` 对比。
- **LookPicker 电影级 HUD v3：** 四边半透明磨砂玻璃停靠栏（`alpha=215`），中央实时取景画面 100% 无遮挡（点击画面中央可即时 A/B 对比），四周预留 10–12px 边缘防误触边距，并支持方向键/拨轮 3 区顺滑操控。
- **桌面 3D `.CUBE` 工坊（`Color & LUTs` 标签页，EN / VI / 中文）：** 可将网上任意 **3D `.CUBE`（17/33/65 点）** 转为完整 **405-word 硬件 3D LUT**（`ZVLOOK01` `.BIN` 存入 `SD:/ZVC/`），支持自定义文件名、实时 A/B 预览与一键写入 56 款胶片包。

### 4. 机内 24MP 双重曝光工坊（`4 PHOTO` 标签页）
- **全尺寸 24MP（`6000×4000`）机内合成**，直接保存至 **`SD:/DOUBLE/DBL_XXXX.JPG`**（无需电脑，流式处理内存占用 < 1.2 MB，内置硬件 `captureStatus()` 防连拍保护）。
- **自动双拍模式（Auto 2-Shot）+ 实时取景重影叠加（Ghost Overlay）：** 拍下第 1 张 → 取景画面自动叠加 55% 半透明重影方便精准构图 → 拍下第 2 张 → 自动合成（`AVG FAST` ~2–3 秒）并弹出**机内预览**！
- **5 种标准混合模式 + 10%–100% 不透明度：** `SCREEN`（滤色）、`AVERAGE`（`AVG FAST` 4:2:2 DCT 快速路径）、`BRIGHT`（变亮）、`ADDITIVE`（相加）与 `DARK`（变暗）。

### 5. Sony VENICE / FX6 风格 `BIG 6 (Home)` 主屏 & `REC Auto AWB/AE Lock`
- **原汁原味 Sony VENICE / FX6 `BIG 6 (Home)` 全屏监看界面（`1 HUD → Cinema HUD → BIG 6 HOME`）：**
  - 实时显示 **Bitrate（码率）**、**ISO**（含 `AUTO`）、**快门速度（Shutter）**、**光圈（Iris）**、**当前 Look/LUT**、**白平衡（预设/色温 K）**、**时间码（`TCG`）**、**`Stby` / `REC` 状态**、**精准电池电量 `%`**，以及 **30fps 双声道音频 VU 表（15 段 dB + 索尼硬件峰值保持）**。
  - **一键直达原厂菜单 + 自动返回 BIG 6：** 点击 **ISO**、**Shutter** 或 **WB** 可直接跳转索尼原生调节界面 —— 按 **OK** 或 **MENU** 后自动带着最新参数返回 **BIG 6**！
  - **快捷操作：** 点击 **Bitrate** 循环切换 `STOCK / 150M / 200M`，点击 **Look** 打开 **LookPicker**，选中 **Iris** 后转动**控制拨轮**即可在 Big 6 上直接调光圈，点击 **Lock** 可循环切换 `OFF / AWB / AE / BOTH`。
- **实时取景 `MINI HUD` + 真实 `REC Tally` 红框（`1 HUD → Cinema HUD → MINI HUD / REC TALLY`）：** 简洁电影参数栏 + 录制时醒目红色边框提示。
- **录制自动锁定白平衡/曝光（`3 CINE → REC Auto Lock`）：** 开始录制瞬间自动锁定白平衡（`AWB`）、曝光（`AE`）或两者同时锁定（`AWB+AE`），停止录制自动解锁*（已集成，欢迎协助实测）*。

| α7C 上的 Sony VENICE / FX6 `BIG 6 (Home)` 主屏（实时 30fps 音频 VU + 机身参数） |
| :---: |
| ![BIG 6 Home Screen](docs/images/cam_big6_home.jpg) |

### 6. 全新 5 标签悬浮菜单 & LookPicker（56 LUTs + 10 轴实时调色）
- **5 标签悬浮菜单**（实时取景下按 **垃圾桶/C 键** 或 **从顶部边缘向下滑动** 呼出，绝不替换索尼原厂菜单）：
  - **`HUD`：** 16 种透明**画幅参考线**（`2.76:1`、`2.39:1`、`16:9`、`4:5`、`9:16` 等）、**遮幅样式**（`LINE` / `DIM 50%`）、**中心标记**（`CROSS`、`CORNERS`、`BOTH`）与 **Cinema HUD**（`OFF`、`BIG 6 HOME`、`MINI HUD`、`TALLY`）。
  - **`LOOK`：** 打开 **LookPicker（56 款胶片 LUT）**、快速 **LUT 强度**（`10%–100%`）、**A/B 旁路对比** 与 **LCD Monitor**（硬件伪色 + 仅监看 1D Log 辅助）。
  - **`CINE`：** **Bitrate**（`STOCK`、`150/100/150`、`200/194/200`）、**Chroma 10b 4:2:2**（`OFF / 1080p / 4K + HD`）、**REC Auto Lock** 与 **Open Gate 3:2**（`OFF / 3:2 + LV`）。
  - **`PHOTO`：** **Double Exposure（24MP 双重曝光）**、**Auto 2-Shot**、**Preview Double** 与 **Focus Bracketing（景深包围对焦 3–40 张）**。
  - **`SYSTEM`：** 开关 **Trash/C 菜单**、**左滑 Look**、**下滑菜单** 以及 **Reset All Mods** 一键重置。

| `LOOK` 标签页（`LCD Monitor · SLOG3 CINE`） | `CINE` 标签页（`Open Gate 3:2 + LV`） | 四边 LookPicker（`56 款 LUT + 10 轴`） |
| :---: | :---: | :---: |
| ![Look Tab v4.7](docs/images/cam_menu_look_v47.jpg) | ![Cine Tab v4.7](docs/images/cam_menu_cine_v47.jpg) | ![LookPicker v4.7](docs/images/cam_look_list_v47.jpg) |

| `HUD` 画幅参考线（`2.76:1 + Dim 50%`） | 机内直出 JPEG 样张（`Leica High-Contrast BW` LUT） |
| :---: | :---: |
| ![HUD](docs/images/cam_aspect_276.jpg) | ![JPEG Sample 1](docs/images/sample_lut_jpeg_1.jpg) |

### 7. `Menu A7C2` + 内置社区 FW 2.03 扩展套件（`Tab 7 Mods`）
> *来源与测试说明：**`MenuA7C2`** 为 ABayCine（`tinthien7918`）原创模块；其余模块（`ScreenCal`、`SoftSkinMenu`、`ShutterSound`、`AspectCrop`、`MenuTouchFull`）均**移植/整合自社区开源项目并翻译为英文**（详见底部开源致谢）。实测状态：**`SoftSkinMenu`** 已验证正常 ✅；**`ScreenCal`** 可正常打开菜单（尚未深度测试）；**`ShutterSound`** 与 **`AspectCrop`** **尚未实机测试**。*
- **打开方式：** 在相机上按 **MENU → 第 7 标签页（`Mods` ★）**。
- **Menu A7C2 (`MenuA7C2.mod`)：** 为相机菜单叠加 α7C II 风格的现代化竖排标签界面。
- **Screen Cal (`ScreenCal.mod`)：** 8 轴硬件 LCD 校色（`R/G/B` 增益、`Temp`、`Gamma`、`Sat`、`Hue`、`Bright`）+ sRGB D65 预设（仅作用于屏幕，对照片/视频 0 影响）。
- **Soft Skin Menu (`SoftSkinMenu.mod`)：** 解锁索尼隐藏原生**美肤效果（`Soft Skin Effect`：`Off / Low / Mid / High`）**，位于 `📷1 → 第 14 页（拍摄辅助）` — *已验证正常 ✅*。*（⚠️ 重要：恢复原厂或拔电池前，请先在相机内将 `Soft Skin Effect` 设为 `Off`！）*
- **Shutter Sound Studio（`ShutterSound.mod` + 桌面端标签页）：** 将任意 `.WAV / .MP3` 转为 **Sony SDS ADPCM (24 kHz)** 电子快门声，支持试听并一键推送至 **`SD:/SOUNDS/*.bin`**。
- **Aspect Crop (`AspectCrop.mod`)：** 机内无损 JPEG 比例裁切（`XPan 65:24`、`2.39:1`、`4:5`、`9:16` → `SD:/CROP/`）。
- **全触控菜单（`MenuTouchFull` v0.5.1）& 回放垃圾桶原生删除修复：** 为索尼原厂菜单启用全触控操作，并结合硬件回放状态标志（`libObj + 0x13E90D0 == 0x100`）—— 实时取景按 **垃圾桶/C 键** 打开 ABayCine 菜单，进入**回放模式**时 100% 保持原厂**删除**功能！

| `Tab 7 (Mods)` | `Screen Cal`（8 轴校色） | `Shutter Sound` | `Aspect Crop` |
| :---: | :---: | :---: | :---: |
| ![Tab Mods](docs/images/cam_tab_mods.jpg) | ![Screen Cal](docs/images/cam_screencal.jpg) | ![Shutter Sound](docs/images/cam_shuttersound.jpg) | ![Aspect Crop](docs/images/cam_aspectcrop.jpg) |

| `Soft Skin`（`📷1 → 拍摄辅助`） | `Soft Skin`（开启） | `Menu A7C2` |
| :---: | :---: | :---: |
| ![Soft Skin Menu](docs/images/cam_softskin_menu.jpg) | ![Soft Skin On](docs/images/cam_softskin_on.jpg) | ![Menu A7C2](docs/images/cam_menu_a7c2.jpg) |

---

## 🚀 安全安装与操作指南

1. **准备工作：** Sony α7C（`ILCE-7C`）**固件 2.03**、Windows 10/11、**macOS**（Apple Silicon 与 Intel）或 **支持 USB-C OTG 的 Android 手机（`.APK`，免电脑！）**、USB-C 数据线，相机设置 `USB 连接 → 大容量存储（Mass Storage）`：
   - **Windows：** 使用 **Zadig**（`WinUSB` 或 `libusb-win32`）为以下**两个**相机 USB PID 安装驱动：
     - **`054C:0D29`**（`ILCE-7C` — 大容量存储模式）
     - **`054C:0336`**（`Sony USB Device` — 服务模式；首次使用 ABayCine 将相机切入服务模式时会在 Zadig / 设备管理器中出现！）
   - **macOS：** 下载对应 `.dmg`（M1–M4 选 `arm64`，Intel 选 `x64`），将 `ABayCine.app` 拖入 `Applications`，再在终端使用 `sudo` 启动（用于授权释放 `IOUSBMassStorageDriver`）：
     ```bash
     sudo /Applications/ABayCine.app/Contents/MacOS/ABayCine
     ```
2. **关键 USB 连接顺序（务必遵守）：**
   - **先拔掉 USB 线**，开启相机电源并**等待进入实时取景画面（3–5 秒）**。
   - **然后再插入 USB 数据线。** *（若插着 USB 线开机，索尼系统不会给 ISP 供时钟，会导致加载 `zvc_fl4.ko` 时相机重启。）*
3. 运行 **`ABayCine_v491.exe`**（或按上方 macOS `sudo` 命令启动）→ 勾选需要的可选模块（`All Mods` 或 `Stills Minimal`）→ 选择 **`Pure RAM（推荐）`** 或 **`Auto-Boot`** → 点击 **`Install to Camera`**（约 25 秒！）→ 完成后拔掉 USB。
   - **Pure-RAM 首次激活提示：** 拔掉 USB 线后，在相机上按一次 **MENU** 键（初始化 `mlv2` 第 7 标签页）再退出，之后按 **垃圾桶/C 键** 即可立即呼出 ABayCine 菜单！
   - **Auto-Boot 说明与死机恢复：** 安装 **Auto-Boot** 后，请拔电池约 5 秒再装回，开机等待约 5–10 秒即可自动加载 `Tab 7 (Mods)` 与插件。若在 **Auto-Boot** 下不慎**死机**（例如开启 Open Gate 时切错模式），**请勿惊慌** —— Open Gate、4:2:2、码率与伪色**每次开机在内存中均默认 `OFF`（原厂）**；只需执行一次**彻底冷重置（Full Cold Reset）**（**拔出电池 → 开关拨至 ON 5 秒放电 → 拨回 OFF → 等待 10 秒 → 装回电池**）即可恢复正常。如需彻底卸载 Auto-Boot，连接 USB 在软件中点击 **`Restore Stock`** 即可。*（强烈建议先用 **Pure RAM** 测试新功能，安装/卸载 Auto-Boot 过程中切勿拔线或断电，目前尚无硬件救砖刷机工具。）*
4. **相机端快捷操作：**
   - **垃圾桶/C 键**（实时取景下）或 **从屏幕上边缘向下滑动** = 打开/关闭 **ABayCine 菜单**（`1 HUD · 2 LOOK · 3 CINE · 4 PHOTO · 5 SYS`）。在**回放模式**下，垃圾桶键 100% 保持原厂**删除**功能！
   - **从屏幕左边缘向右滑动** = 快速打开 **LookPicker（内置 56 款 3D LUT + 10 轴实时调色）**。
   - **MENU → 第 7 标签页（`Mods`）** = 访问 `Screen Cal`、`Soft Skin Menu`、`Shutter Sound`、`Aspect Crop`、`Menu Touch Full`、`Menu A7C2` 与 `CineA7C v3`。
   - **半按快门** = 立即退出悬浮界面。

### 🤖 不懂技术？复制这段提示词发给 ChatGPT / Gemini / Claude 一步步带你装
如果不熟悉 Zadig、终端或遇到 USB 报错，只需把下面这段提示词直接发给任意 AI 助手，它会用通俗语言**一步步带你安全完成安装与排错**：

```text
我是新手（不太懂电脑技术），想在自己的 Sony a7C (ILCE-7C) 上安全安装 ABayCine（https://github.com/tinthien7918/ABayCine）。
请你作为耐心的分步指导助手，严格遵守以下规则：
1. 先只问我 3 个简单问题：
   - 我用的是什么电脑？（Windows / Apple Silicon Mac M1-M4 / Intel Mac）
   - 相机 Sony a7C 是否已确认为 2.03 固件？（菜单 -> 设置 -> 版本）
   - 是否已从 GitHub Releases 下载最新 v5.0.0+ 版本？
2. 用通俗易懂的语言【每次只教一步】，等我回复完成后再继续下一步。
3. 必须先带我用 **Pure RAM（纯内存）** 模式测试（向相机闪存写入 0 字节，拔电池 5 秒即 100% 恢复原厂）；在 Pure RAM 跑通前不要让我刷 Auto-Boot。
4. 必须严格提醒的关键排错要点：
   - 相机 USB 连接必须设为“大容量存储（Mass Storage）”。
   - 关键连接顺序：先拔 USB -> 相机开机等实时取景画面出现 3-5 秒 -> 再插 USB-C 线（避免加载 zvc_fl4.ko 时相机重启）。
   - Windows：用 Zadig（Options -> List All Devices）给 `054C:0D29`（ILCE-7C）和 `054C:0336`（Sony USB Device，切入服务模式时出现）两个设备都绑定 WinUSB。
   - macOS：把 ABayCine.app 拖进 Applications，然后用终端运行 `sudo /Applications/ABayCine.app/Contents/MacOS/ABayCine`（不要在访达里点推出磁盘，程序会自动通过 ioreg + diskutil 卸载）。
   - Pure RAM 安装完成后：拔掉 USB -> 在相机上按一次 MENU 键（激活第 7 标签页）-> 退出菜单 -> 按垃圾桶/C 键即可打开 ABayCine 菜单。
5. 如果我发给你报错日志或截图，请用简单话术解释原因并告诉我下一步具体怎么点。不要让我执行危险刷写命令，也不要在聊天里索要密码。
```

---

## 🗺️ 开发路线图

*所有后续功能都将严格遵循 **Pure-RAM / 安全优先** 原则，并进行硬件特征校验：*

- [x] **v4.0 – v4.3：** `ScreenCal`、`ShutterSound` + 工坊、`AspectCrop`、`SoftSkinMenu`、回放垃圾桶原生删除修复、24MP 机内双重曝光、Sony VENICE `BIG 6 (Home)` 主屏 + `REC Auto AWB/AE Lock`。
- [x] **v4.4 – v4.6.1：** 4K 200M High 4:2:2（10-bit 编码）、Open Gate 3:2 + 自动 `3:2` MP4 标签、硬件 LCD 伪色 + Beta 1D Log 辅助、56 款内置 3D LUT + 10 轴调色 + 3D `.CUBE` 工坊、防连拍 ~2–3 秒双重曝光（`AVG FAST`）、按需勾选模块。
- [x] **v4.7 / v4.7.1：** Open Gate `3:2 + LV` 实时取景反挤压（LCD + EVF）、机内景深包围对焦（`PHOTO`，真实 `/DCIM` 写入确认）、约 4 倍提速 USB 部署（~25 秒）、自定义 `.BIN` 命名与可读索尼创意外观名称。
- [x] **v4.8.0：** 三层 Auto-Boot 安全防线（`SD:/ABAYCINE_OFF` 急停 + `boot.guard` + 原子安装 `mv` + 电量 ≥ 30%）、机内一键卸载 Auto-Boot、**`BIG 6` 实时剩余录制时长**、**关闭视频降噪 Movie NR (Sharp)**、SD 卡 10 轴 LUT 配方记忆（`recipes.bin`）、机内语言包（`EN / VI / 中文`）、中文界面与 macOS `.dmg` 自动 CI 构建。
- [x] **v4.9.0 / v4.9.1：** **VPH 硬件级 LCD 变形镜头反挤压（`1.33× / 1.5× / 1.6×`）**（同时支持 16:9 与 Open Gate 3:2！）、**Sticky BIG 6 主界面**（`STBY` + SD 卡图标）、**`MenuA7C2` 原生第 7 标签页**、**8 档 LCD 偏色校准（Tint/WB）**、**SD 卡配置与当前 LUT 持久化（`settings.bin` v2）**，以及 **macOS USB 部署实机验证通过（`ioreg` + `unmountDisk`）**。
- [x] **v5.0.0（当前最新正式版）：** **`XAVC S-I`（真 All-Intra / Short-GOP + `300M V90`）**覆盖全部 25 个 XAVC S 4K/1080p 规格（`ffprobe` 实测通过 **`4K 24p 10-bit 4:2:2 + Open Gate 3:2 + All-Intra`**！）、**ABayCine Android USB-C OTG 应用（`.APK`）**（免电脑、免 Root）、**Open Gate 3:2 自动解除安全保护**，以及**原生 `回放 → 半按快门` 自动重载**。
- [ ] **v5.1+ — 后续研发：** **HDMI 双屏同显**、**120p 人脸追踪**、**ARRI 色彩曲线**、**Android 手机推送 LUT**，以及**签名 Windows 构建**。

---

## 🙏 开源致谢

ABayCine 立足于索尼相机开源逆向社区各位开发者的卓越成果：

- **[Sony-PMCA-RE](https://github.com/ma1co/Sony-PMCA-RE)**（`ma1co` 与贡献者，MIT 协议）— USB Mass Storage / Senser 协议（`vendor/pmca`）。
- **[waisiwei17/sony-a7c-open-plugin](https://github.com/waisiwei17/sony-a7c-open-plugin)**（v0.5.1，PolyForm Noncommercial 1.0.0）与 **[yyffqq261020-yu/sony-a7c-fw203-adapter](https://github.com/yyffqq261020-yu/sony-a7c-fw203-adapter)** — FW 2.03 运行时模块（`ScreenCal`、`ShutterSound`、`AspectCrop`、`MenuTouchFull`、`SoftSkinMenu` 由 `@reproducepark` PR #5 贡献）、Sony SDS ADPCM 编码规范与 `zvc_fl4` 接口。
- **[chanhf/sony-a7c-menu-touch-2.03](https://github.com/chanhf/sony-a7c-menu-touch-2.03)** — FW 2.03 实时回放状态标志位（`libObj + 0x13E90D0`）。
- **[abetllacer/a7iii-mods-private](https://github.com/abetllacer/a7iii-mods-private)**（GPL-3.0）与 **[AlphaPrism-dev/prism-research](https://github.com/AlphaPrism-dev/prism-research)**（`ivica00`、`AlexAzarcoya97`，MIT）— Pro 4:2:2 HRD `c1/c2` 与 `04/06` 色度描述符、Open Gate 3:2 (`R726`) IMX410 传感器与取景反挤压（`VphCalcPanelAutoAspectBars`）研究、景深包围协议（`MSG_ID_STEP_FOCUS`）以及硬件 LCD 伪色调色板与 15 级灰阶图例设计。
- **[nolan2628/ZVE10-Plugin](https://github.com/nolan2628/ZVE10-Plugin)**（GPL-3.0）与 **Sony BIONZ X 开源社区**（`QAQLeonard` 及贡献者）— 56 款预训练 3D LUT 胶片模拟（`ZPLOOK01`）、10 轴调色思路与 BIONZ X 固件研究。
- **[MDHan/a7c2-fl23-macos](https://github.com/MDHan/a7c2-fl23-macos)**（MIT 协议）与 **[libusb](https://libusb.info)**（LGPL-2.1）— 为 ABayCine macOS `.dmg` 部署器提供 `ioreg` 精准卸载相机磁盘与 `libusb` USB 接管流程（`detach_kernel_driver` + `claim_interface`）参考。
- 完整开源协议与第三方非商用模块说明请参见 [LICENSE](LICENSE)（GPL-3.0）与 [NOTICE](NOTICE)。
- *Built with **Google Antigravity**.*

---

## 💬 反馈、测试招募与更新节奏

使用 **ABayCine** 后有任何建议或 Bug 反馈，欢迎直接在 **[反馈专帖 (#1)](https://github.com/tinthien7918/ABayCine/issues/1)** 留言！

> **🤝 欢迎测试者与开源贡献者加入：** 目前最需要大家协助实测的方向包括：长时间 **4K 200M 4:2:2 / Open Gate** 录制稳定性与发热、社区模块（**`ShutterSound`**、**`AspectCrop`**、**`ScreenCal`**、**`REC Auto Lock`**）、macOS `.dmg` 预发布版，以及**中文翻译润色**与 **v4.8** PR。

> **更新节奏：** 本项目为业余时间维护的个人项目 —— 工作日仍会查看并回复问题与 Bug 反馈，代码开发与新版本构建主要在周末进行，感谢大家的耐心等待！

---

## ⚠️ 免责声明

本项目为个人独立、**非营利**的开源研究工具，**与索尼公司（Sony Corporation）或任何相机厂商无任何关联、背书或授权关系**。软件按现状（**"AS-IS"**）提供，不附带任何形式的担保。修改相机运行内存或闪存（Auto-Boot）均存在固有风险（包括但不限于死机、存储卡/数据损坏、过热或失去官方保修）。**使用本软件的全部风险由用户自行承担**，作者与贡献者不对任何损失或损坏负责。
