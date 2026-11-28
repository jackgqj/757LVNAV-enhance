# ToLiss OANS 实现方法逆向分析

分析对象：`C:\Users\GongQ\Downloads\00_ToLissOANS`（ToLiss OANS 0.4.53，Windows x86-64）
分析日期：2026-11-13
目标读者：757LVNAVPlus / CIFPNav 项目后续实现 OANS 的开发者

---

## 1. 结论摘要

这个插件不是“读取一张机场图显示出来”，而是一套完整的**机场移动地图系统**，由四层组成：

1. **原生 XPLM 插件（C++，`64/win.xpl`）**：负责飞机识别、ND/PFD 状态判断、面板叠加、鼠标/命令、FMS 适配、数据下载与缓存。
2. **内嵌 Lua 5.4.9 地图引擎（`assets/a350/map_engine.lua`，明文 175 KB）**：负责 apt.dat 解析、机场几何构建、三角化、标记线、机位、跑道、标签、罗盘、抗锯齿，最终通过 `native_draw_*` 回调输出顶点。
3. **每机型显示配置文件（`config/<backend>/*.json`）**：定义 ND/PFD 在面板纹理中的 UV 矩形、3D 座舱四角、亮度 dataref 索引。ToLiss 机型可由插件**解析座舱 OBJ 自动生成**。
4. **数据缓存与下载**：apt.dat（机场几何）、DSF facade（建筑轮廓）、OSM Overpass（建筑兜底）。

关键结论：

- OANS 是**覆盖在 ND 上的一个完整地图画面**，不是独立窗口；它只替换 ND 的显示区域，ND 的 EFIS 距离/模式仍由飞机控制。
- 进入 OANS 的硬条件是：**物理 ND 距离 ≤ 5 NM，且 ND 处于 MAP/PLAN（或 NAV/ARC/PLAN）模式**，同时 ND 通电、IRS 对齐、亮度不为零。
- 地图引擎的坐标系统一为**局部 ENU 米制坐标**（以跑道端点为原点），渲染时再旋转/缩放到 600×600 的 ND 画布。
- 性能核心是**静态层缓存 + 分层渲染 + LOD + 顶点预算 + 时间切片**，不是每帧重建整张机场。
- 建筑数据优先用**本机 X-Plane DSF 的 facade 轮廓**，失败才用 OSM Overpass；两者都落盘缓存。

---

## 2. 插件组成与文件职责

| 文件/目录 | 作用 |
| --- | --- |
| `64/win.xpl` | 原生插件：XPLM 生命周期、飞机识别、面板叠加、输入、FMS、下载、缓存 |
| `assets/a350/map_engine.lua` | 明文地图引擎（MIT，源自 A350 BTV 2.14.3），由原生插件内嵌 Lua 5.4.9 执行 |
| `assets/a350/A350_BTV_data/font_b612_px2.bin` | B612 Mono 像素字体图集（8–14 px 大写高度 + 旋转字形） |
| `assets/wtc.json` | ICAO 机型 → 尾流类别 L/M/H，用于交通标签 |
| `config/toliss/*.json` | ToLiss A319/A320/A321/A330/A340 的 ND/PFD UV、3D 四角、亮度索引 |
| `config/zibo/b738.json` | Zibo 737 的固定显示配置 |
| `config/lr/a333.json` | Laminar A330 的显示配置 |
| `config/magknight/*.json` | Magknight 787-8/9/10 的显示配置 |
| `cache/dsf_buildings_<ICAO>.json` | 从本机 DSF 提取的建筑轮廓缓存 |
| `cache/osm2_<ICAO>.json` | OSM Overpass 建筑缓存 |
| `config.ini` | 用户设置：OANS 开关、光标样式、比例按钮、ADS-B IN、自动关闭、细节等级、语言 |

`manifest.json` 明确写着：

- `map_renderer`: "Original A350 BTV 2.14.3 Lua functions, private static Lua 5.4.9"
- `building_source_priority`: cached DSF → runtime scenery DSF facade extraction → cached OSM → Overpass download
- `dsf_reader`: Static DSFLib + LZMA SDK; raw and 7z-compressed DSFs

---

## 3. 总体架构

```text
┌────────────────────────────── 原生 C++ (win.xpl) ──────────────────────────────┐
│ 飞机识别 / 后端选择 (ToLiss, Zibo, LR A330, Magknight)                          │
│ ND/PFD 状态机：通电、亮度、IRS、总线、EFIS 模式/距离、VSD、显示切换            │
│ 面板叠加：2D panel / 3D panel、FBO、UV、3D 四角、点击投影                       │
│ 输入：鼠标、命令、菜单、MCDU/FMS 适配                                           │
│ 数据：apt.dat 索引、DSF 提取、OSM 下载、缓存、Lua 生命周期                      │
│ 内嵌 Lua 5.4.9：加载 a350/map_engine.lua，提供 native_draw_* / native_cancelled │
└────────────────────────────────────────────────────────────────────────────────┘
                                   │
                                   ▼
┌──────────────────────────── Lua 地图引擎 ──────────────────────────────────────┐
│ apt.dat 解析 → 机场模型 (跑道/滑行道/机位/塔台/航站楼)                          │
│ 几何构建 → 三角化/抽稀/贝塞尔采样/孔洞合并/LOD                                   │
│ 绘制 → 顶点缓冲 (native_draw_tri/quad/quad4/line)                                │
│ 图层 → 静态面/标记/建筑/跑道/标签/罗盘/本机/交通/跑道告警                        │
└────────────────────────────────────────────────────────────────────────────────┘
```

---

## 4. 数据层

### 4.1 apt.dat 索引与解析

apt.dat 搜索顺序（从高到低）：

1. `Custom Scenery/*/Earth nav data/apt.dat`（按 `scenery_packs.ini` 顺序）
2. `Global Scenery/Global Airports/Earth nav data/apt.dat`
3. `Global Scenery/X-Plane 12 Global Scenery/...`
4. `Global Scenery/X-Plane 11 Global Scenery/...`
5. `Resources/default scenery/default apt dat/Earth nav data/apt.dat`

解析入口：`map_engine.lua` 的 `parse_airport_block(entry)`。

关键行格式：

| 行号 | 含义 | 解析内容 |
| --- | --- | --- |
| `1` | 机场头 | ICAO、名称、标高 |
| `100` | 跑道 | 宽度、两端 ID/经纬度、位移阈值、blast pad、标记 |
| `110` | 铺筑面多边形 | 后续 111–116 节点组成环 |
| `111`–`116` | 铺筑面/标线节点 | 经纬度、Bezier 控制点、线型/灯光属性 |
| `120` | 标线/滑行道线 | 后续节点串 |
| `1300` | 机位 | 经纬度、朝向、类型、尺寸类别、名称 |
| `1301` | 前一位置类别 | 机位 ICAO 类别 A–F |
| `1302` | 机场元数据 | `iata_code`、`city` |
| `1201` | 滑行网络节点 | 节点 ID、经纬度 |
| `1202` | 滑行网络边 | 起止节点、oneway、类型（taxiway/runway）、名称 |
| `1206` | 地面车辆道路 | 两个 1201 节点 |
| `14` | 视角点 | 塔台/观察点坐标（只在名称为空或含 tower/塔台时采用） |

解析结果（Lua 表）：

```lua
apt = {
  icao, name, elev_ft, iata, city,
  rwys   = { { width, {id, lat, lon, disp, blast, mark}, {id2, ...} }, ... },
  polys  = { { rings = { { {lat,lon,clat,clon,...}, ... }, ... } }, ... },
  lines  = { { nodes = {...}, closed = bool }, ... },
  stands = { { lat, lon, hdg, typ, cls, name, cat }, ... },
  nodes  = { [id] = {lat, lon}, ... },   -- 1201
  edges  = { {a, b, oneway, rwy, name}, ... }, -- 1202
  roads  = { {a, b}, ... },               -- 1206
  tower  = {lat, lon},
}
```

> 注意：`prepare_runway_ends()` 会为每个跑道端计算长度、单位向量、磁航向、位移阈值，供后续跑道坐标/标记/机位射线使用。

### 4.2 机场几何构建（`build_geo`）

构建顺序（也是绘制顺序）：

1. **跑道**：记录两端 ENU 坐标、宽度、位移阈值、blast pad。
2. **铺筑面**：
   - 每个环按 25 m / 8 m / 3 m 三档抽稀；
   - `fix_ring` 处理自交/退化；
   - `tri_ring` 做三角化，孔洞用 `merge_holes` 桥接；
   - 三档 LOD 分别生成 `fill/fill_m/fill_c`，孔洞用背景色覆盖；
   - 内部相邻铺筑面的公共边通过 2 m 行扫描 + 覆盖判定剔除，避免画出“棕色的内部边界”。
3. **标线**：
   - 按节点属性映射到 `cl`（中心线）、`dy`（虚线）、`wd/ws`（白色道路/线）、`hold`、`taxi_hold`、`ils_hold`；
   - 中心线额外生成 6 m / 20 m 抽稀版本；
   - 如果整场几乎没有绘制中心线（`n_cl < 50`），用 1201/1202 滑行网络补线。
4. **地面车辆道路**：1206 网络按度数连接成折线；没有白色标线时作为道路绘制。
5. **机位**：
   - 按 ICAO 类别 A–F 给span/len：A(15,15)、B(24,22)、C(36,40)、D(52,56)、E(65,72)、F(80,75)；
   - 沿机位朝向向后发射射线，命中滑行道中心线得到后边界；
   - 与相邻机位做宽度收缩，避免矩形重叠；
   - 用并查集合并 MARS/相邻机位，再用凸包生成停靠区；
   - 机位名称按 MARS 组拼接（如 `29_29A_29B`）。
6. **滑行网络**：1201/1202 转成带名称的线段，长名称优先做标签；网络同时作为机位射线和后续路线规划的数据源。

坐标投影：

```lua
-- 局部 ENU，单位米
x = (lon - lon0) * D2R * 6371000 * cos(lat0)
y = (lat - lat0) * D2R * 6371000

-- 跑道局部坐标：s 沿跑道，d 横向（左正）
s = x*ux + y*uy
d = ux*y - uy*x
```

### 4.3 建筑数据：DSF → OSM

优先级：

1. `cache/dsf_buildings_<ICAO>.json`（本机 DSF facade 提取结果）
2. 运行时扫描 scenery DSF（DSFLib + LZMA，支持原始和 7z 压缩）
3. `cache/osm2_<ICAO>.json`
4. Overpass 下载（`overpass-api.de`、`overpass.private.coffee`）

DSF 缓存 schema：

```json
{
  "schema": "oans-dsf-buildings-v1",
  "icao": "ZUCK",
  "source": "x-plane-dsf-facade",
  "dsf_tile": "+29+106",
  "bounds": { "min_lat": ..., "max_lat": ..., "min_lon": ..., "max_lon": ..., "margin_m": 800 },
  "filter": { "min_area_m2": 150 },
  "counts": { "building_facade_candidates": 290, "ignored_instances": 6046, "outside_bounds": 0, "below_min_area": 204, "kept": 86 },
  "buildings": [
    {
      "kind": "terminal",
      "resource": "lib/airport/Modern_Airports/Terminal_kit/term_building_Tall_02.fac",
      "facade_height_m": 15.0,
      "area_m2": 2664.8,
      "points": [[lon, lat], ...]
    }
  ]
}
```

OSM Overpass 查询（从字符串还原）：

```text
[out:json][timeout:...];
(
  way["building"](area.a);
  way["aeroway"="terminal"](area.a);
  rel["building"](area.a);
  rel["aeroway"="terminal"](area.a);
);
out tags geom;
```

限制：响应超过 32 MiB 丢弃；机场 ICAO 必须合法；缓存写入采用临时文件 + 原子提交。

### 4.4 缓存与异步

- 缓存目录固定在插件 `cache/`，文件名为 `dsf_buildings_<ICAO>.json` / `osm2_<ICAO>.json`。
- 下载在后台线程/异步任务中执行，主线程通过 `native_cancelled()` 取消。
- 解析大文件时用协程 `coroutine.yield()` 分帧，避免卡顿。

---

## 5. 渲染层

### 5.1 坐标系与画布

- 地图引擎内部使用 **300×300、y 向下** 的 A350 画布；宿主使用 **600×600**。
- 通过仿射矩阵 `H = {2,0,0,0,-2,600,0,0}` 映射到 600 画布（`DL.begin`）。
- `DL.map()` 把局部坐标映射到面板坐标；`DL.pad` 允许几何超出视口，用于转向时的纹理重投影。
- `MAPX.setup(C)` 定义：

```lua
C.XY(x,y)  = 锚点 + R(angle) * (world - center) * scale
C.INV(px,py)= 反变换，用于点击命中
C.Rr       = 罗盘半径
C.vminx... = 视锥范围（用于裁剪）
```

### 5.2 图元与顶点缓冲

Lua 不直接调用 OpenGL，而是调用宿主注入的四个函数：

```lua
native_draw_tri(ax, ay, bx, by, cx, cy, color, u, v)
native_draw_quad(ax, ay, bx, by, u0, v0, u1, v1, color)
native_draw_quad4(x1,y1, x2,y2, x3,y3, x4,y4, u0,v0, u1,v1, color)
native_draw_line(p1..p4, q1..q4, r1..r4, color, color0, u, v)
native_draw_reset()
```

宿主侧：

- 顶点/颜色/UV 打包进 VAO/VBO，一次性 `glDrawArrays`；
- 颜色为 **ABGR**（如 `0xFF3E3E3E` 为深灰）；
- 线用 6 个三角形拼成“核心 + 两侧透明渐变”，实现 1 设备像素抗锯齿；
- 三角形可外扩 0.6 像素，消除相邻三角形之间的发丝缝；
- 字体用 B612 像素图集，文字也是带 UV 的四边形；
- 容量：`cap=180000`（`detail_quality=1` 时 270000），`BULK=54000` 用于面/线预算。

### 5.3 图层与缓存

`a350_render(..., layer, ...)` 按 `layer` 拆分：

| layer | 内容 | 用途 |
| --- | --- | --- |
| 0 | 全部 | 窗口/测试/一次性渲染 |
| 1 | 铺筑面 + 建筑 + 跑道 + 标记 + 标签 + 塔台 | 静态层，可缓存到纹理 |
| 2/3 | 罗盘 | 每帧/低频更新 |
| 4 | 本机符号 + 交通 | 每帧更新 |
| 5 | 跑道告警（RWY AHEAD） | 闪烁/告警时更新 |

静态层缓存：

- `A350_cache side= builds hits last_ms mean_ms` 是缓存统计；
- `map_texture_margin=64` 主机像素：静态纹理比 ND 视口大 64 px；
- `DL.pad=32` 局部单位：保留视口外几何/文字；
- 转向时通过纹理重投影而不是重建几何，转出阈值或距离/范围变化才重建；
- 动态层始终重建，保证本机/交通/告警实时。

### 5.4 叠加到 ND/PFD（关键）

每机型 profile 定义（以 ToLiss A320 为例）：

```json
{
  "nd_brightness": [1, 3],
  "pfd_brightness": [0, 2],
  "nd_uv": [
    [ [u0,v0,u1,v1], [u0,v0,u1,v1] ],
    [ [u0,v0,u1,v1], [u0,v0,u1,v1] ]
  ],
  "pfd_uv": [ ... ],
  "nd_corners": [
    [ [x,y,z], [x,y,z], [x,y,z], [x,y,z] ],
    [ ... ]
  ]
}
```

- 第一维：左/右（机长/副驾）；第二维：正常/回退分辨率；
- `nd_uv`：ND 在面板纹理中的 UV 矩形；
- `nd_corners`：3D 座舱中 ND 显示器的四个角（3D 面板模式）；
- `nd_brightness`：ND 亮度对应的 `AirbusFBW/DUBrightness[n]` 索引。

渲染目标选择：

- 读取 `sim/graphics/view/panel_render_type`；
- 2D 面板：用 `panel_total_pnl_l/b/r/t` 得到面板纹理尺寸，按 `nd_uv` 在面板纹理/FBO 中绘制；
- 3D 面板：用 `nd_corners` + `acf_matrix`/`projection_matrix_3d` 绘制 3D 四边形；
- 读取 `sim/graphics/view/current_gl_fbo` 保存/恢复当前 FBO；
- 读取 `is_reverse_y` 处理纹理 Y 方向；
- 使用 `glGenFramebuffers`/`glFramebufferTexture2D`/`glCheckFramebufferStatus` 建立离屏渲染；
- 用 `glViewport`、`glOrtho`、`glPushMatrix/PopMatrix`、`glScissor`、混合状态控制叠加；
- `ND PROBE` 会读回 ND 像素（`read_before/pack/reverse_y/rgb_before/rgb_after`）用于诊断/亮度/有效性判定。

简单说：**把地图渲染成一张与 ND 等大的纹理，再按 profile 的 UV/四角贴到 ND 上**；黑色背景覆盖原 ND 内容，因此 OANS 打开时 ND 显示的是地图。

### 5.5 颜色、字体、标签

调色板（ABGR）：

```lua
bg=0xFF000000, apron=0xFF3E3E3E, shoulder=0xFF1C3F7C, runway=0xFFC8C8C8,
terminal=0xFFF0D200, taxiline=0xFF00D4F2, hold=0xFF2828E6,
label=0xFF00D4F2, white=0xFFFFFFFF, green=0xFF00FF00, sel=0xFFFFE633,
acft=0xFFFF5AFF, building=0xFFC8641E, ...
```

标签：

- 跑道 ID、跑道对（`07C-25C`）、滑行道名、机位名；
- 用 `placed` 矩形做碰撞检测，`text_w`/`FONT_H` 计算包围盒；
- 跑道标签沿跑道旋转（`DL.text_rot`）；
- 滑行道标签最多 110 个，同名标签保持 170 px 间距；
- 机位标签在 ND 上按缩放阈值显示（`sc >= 0.33`）；
- 支持简单机位名（`stand_name=simple`，只保留末段数字/字母）。

字体：

- `BTVFONT2` 图集：`W,H,ns,...`，每种大写高度 8–14 px，另有旋转字形（`cap+100`）；
- 原生侧上传纹理，Lua 侧用 UV 四边形绘制；
- 找不到字体图集时回退到笔画字体（`sf_draw`）。

### 5.6 性能预算

- LOD：`sc < 0.35` → 25 m；`sc < 0.9` → 8 m；否则 3 m。
- 面/线顶点预算：`BULK=54000`；超预算时优先降低铺筑面 LOD，再抽稀线条。
- 三角形外扩 0.6 px 消缝；建筑轮廓单独画 AA 边，不对三角剖分对角线画边。
- 折线按 24 点分块，带包围盒，先做视锥剔除。
- 标签/罗盘/本机/交通有独立预算，避免地图面把顶点吃光。
- `detail_quality` 0–5：0=最高（无限铺筑面预算），1=1.5 倍，2–5 按范围和 LOD 调整。
- 构建用协程 + `geo_tick`（每 15000 次几何操作让出）避免长帧。

---

## 6. 交互、状态与飞机适配

### 6.1 鼠标与命令

- ND 上的 OANS 按钮：`OANS_R = {255,36.5,297,47.5}`（上游坐标），文字/复选框由 `a350_oans_switch` 绘制；
- 左键点击菜单，左/右拖动平移，滚轮缩放；可选比例按钮；
- 光标独立绘制（`a350_cursor`），支持粉色/黄色、水平/垂直四种样式；
- 命令（`XPLMCreateCommand`）：
  - `toliss_oans/window`、`capt_nd`、`fo_nd`
  - `capt_panel`、`fo_panel`、`capt_airport`、`fo_airport`
  - `capt_range_in/out`、`fo_range_in/out`、`capt_center`、`fo_center`
  - `route_plan`、`nearest`、`reload`、`diagnostics`、`test_pattern`
- 点击投影：用 `acf_matrix`/`world_matrix`/`projection_matrix_3d` 把鼠标坐标映射到面板/ND 坐标，再反算到地图世界坐标。

### 6.2 OANS 状态机

进入条件（字符串还原）：

- `SET PHYSICAL ND RANGE TO 5 NM OR LESS`
- `SELECT MAP / PLAN`（Airbus）或 `SELECT NAV / ARC / PLAN`
- `ND BRIGHTNESS OFF`
- `DISPLAY SWITCHING ACTIVE`
- `DISPLAY BUS BELOW 20V`
- `ZIBO ND OFF / DISPLAY SWITCHING ACTIVE`
- `ZIBO INERTIAL POSITION UNAVAILABLE`
- `ZIBO FLIGHT PLAN EMPTY`
- `DISABLE VSD`

自动开关：

- ToLiss：ECAM 4→5 关闭两侧 OANS；ECAM 7→8 按侧打开并读取机场；`close_when_takeoff` 控制起飞关闭；
- Magknight：地面 5 NM 自动打开，离地/爬升自动关闭；
- Zibo：FMC 按钮、飞行阶段、灯光触发；
- 灯光模式：beacon/landing lights OFF→ON 触发一次，5 秒重试两次；`fms_mcdu2_sampling` 控制是否操作 MCDU2。

### 6.3 飞机适配与 FMS

后端识别：

- ToLiss：`AirbusFBW/*`、`AirbusFBW/MCDU`、`AirbusFBW/MCDU2`、`AirbusFBW/MCDU2LSK4L`、`AirbusFBW/ECAMFlightPhase`；
- Zibo：`laminar/B738/*`（EFIS 距离/模式、显示单元、IRS、FMC 按钮、飞行阶段）；
- Laminar A330：`laminar/A333/*`（ND/PFD 显示状态、EFIS 模式、ADIRU、PFD/ND 交换）；
- Magknight：`aero787/*` + 通用 EFIS dataref；
- 通用：`sim/cockpit2/EFIS/map_range_nm`、`sim/cockpit2/EFIS/map_mode`、`sim/aircraft/view/acf_ICAO`、`acf_ui_name`。

FMS 抽象（从符号名可见）：

```cpp
oans::FmsSource
oans::McduFmsPort
oans::ZiboDatarefFmsPort
oans::toliss::McduFmsPort
oans::lr::McduFmsPort
```

能力：

- 读取 INIT FROM/TO、ALTN、跑道；
- ToLiss 通过 MCDU2 屏幕/按键采样（可选）；
- Zibo 直接读 dataref；
- 被动读取不导航 MCDU2；EXEC/按键触发可配置。

### 6.4 交通与跑道告警

- 交通：`sim/cockpit2/tcas/targets/*`（modeS_id、lat/lon、psi、V_msc、vx/vz、flight_id、icao_type）；
- 标签：航班号、机型、尾流类别（`wtc.json`）；
- ADS-B IN 可在设置中开关；
- 跑道告警（RWY AHEAD / ANF）：
  - 机体包线：`nose_m`、`tail_m`、`half_span_m`，按机型 family 取；
  - 状态：`STEADY` / `BLINK` / `ACTIVE`；
  - 可测试模式：手动输入跑道，PFD/ND 同时显示；
  - 与 OANS 地图的 runway 高亮联动。

---

## 7. 显示配置（profile）的自动生成

这是最值得借鉴的部分之一：**不依赖人工为每个机型量 UV，而是解析座舱 OBJ 自动生成**。

流程：

1. 读飞机身份：`acf/_ICAO`、`acf/_name`、`acf/_author`、`acf/_studio`、`acf_ui_name`；
2. 在 `config/<backend>/` 查找：
   - 最高优先级：按飞机 ID 生成的 profile（如 `a320-332a-ee23.json`）；
   - 其次：分发的 ICAO 兜底（如 `a320.json`）；
   - 都没有：尝试生成；
3. 解析座舱 OBJ：
   - 找 `ANIM_begin`/`ANIM_end` 块；
   - 找 `ATTR_manip_drag_axis ... AirbusFBW/DUBrightness[n]` 得到亮度索引；
   - 找六屏显示四边形批次（正常/回退两套，`AirbusFBW/DisplayResolutionFallback`）；
   - 从 OBJ 顶点 + `TEXTURE` UV 提取每个显示屏的 UV 矩形和 3D 四角；
   - 校验：UV 在 [0,1]、非反向、亮度索引在范围、字段完整；
4. 写临时文件 → 校验 → 原子提交到 `config/<backend>/<id>.json`；
5. 运行时加载并缓存；飞机切换时重新识别。

这对 757 的启示：FF757 的 ND/PFD 也可以从 cockpit OBJ 或面板纹理中提取 UV/四角，但 FF757 是 SASL 自绘纹理，面板布局与 ToLiss 不同；需要先确认 ND 是面板纹理的一部分还是 3D 屏幕。

---

## 8. 许可与可复用性

- 插件本体：**GPL-3.0**。
- `map_engine.lua`：来自 A350 BTV，**MIT**（Copyright 2026 Jason R.），文件头保留 MIT 声明。
- Lua 5.4.9：MIT。
- B612 字体：SIL OFL 1.1。
- DSFLib / xptools：MIT；LZMA SDK：public domain。
- 地图引擎是明文且 MIT，**可以在保留版权声明的前提下复用/改写**；
- 原生宿主是 GPL-3.0，若你的插件不是 GPL 兼容许可，**不要直接复制原生宿主代码**；应按本文描述的行为做独立实现（clean-room）。
- 不要分发 ToLiss 的机型文件、纹理、SASL 二进制或配置中的机型指纹；profile 只包含数值 UV/四角，属于本地派生数据。

---

## 9. 给 757LVNAVPlus / CIFPNav 的实现蓝图

### 阶段 1：机场几何（不依赖 X-Plane 渲染）

1. 建立 apt.dat 索引：扫描 `Custom Scenery`、`Global Airports`、默认 apt.dat，记录 `ICAO → (file, offset)`。
2. 实现解析器：100/110/120/1300/1201/1202/1206/14 行；先只做跑道、铺筑面、标线、机位。
3. 局部 ENU 投影 + 跑道局部坐标。
4. 三角化：耳切 + 孔洞桥接；先用简单多边形，后续再补自交修复。
5. 输出中性几何（顶点/索引/颜色层），与渲染后端解耦。
6. 单元测试：用 ZUCK/ZUUU 等 apt.dat 片段做黄金数据对比。

### 阶段 2：叠加到 FF757 ND

1. 确认 FF757 ND 的显示形态：
   - 面板纹理 UV（2D panel）；
   - 或 3D 座舱四角（3D panel）；
   - 或只能做屏幕空间覆盖窗口。
2. 参照 profile 结构定义 757 的 `nd_uv`/`nd_corners`/亮度索引。
3. 渲染路径：
   - 生成一张 ND 大小的 RGBA 纹理；
   - 按 UV/四角绘制到 ND；
   - 黑色背景覆盖原 ND；
   - 用亮度 dataref 调整透明度/伽马。
4. 状态门控：ND 距离 ≤5 NM、MAP/PLAN、IRS 对齐、亮度 >0。

### 阶段 3：OANS UI

1. OANS 开关按钮（ND 右上角）；
2. 菜单：MAP DATA / ARPT SEL / STATUS；
3. 平移/缩放/居中/最近机场；
4. 机场/跑道/机位选择；
5. 光标样式、比例按钮、语言。

### 阶段 4：路线与建筑

1. 滑行路线规划：用 1201/1202 建图，节点为 1201，边为 1202；支持 oneway、按名称匹配、最多 64 项；
2. 校验：未知滑行道、无法到达跑道、顺序不连通、机位歧义；
3. 建筑：先读 DSF 缓存/运行时提取，失败再 OSM；
4. 交通/告警可选。

### 坐标与公式清单

```text
ENU: x=(lon-lon0)*D2R*R*cos(lat0), y=(lat-lat0)*D2R*R
屏幕: p = anchor + R(angle) * (world - center) * scale
跑道: s = x*ux + y*uy, d = ux*y - uy*x
LOD: sc<0.35 -> 25m, sc<0.9 -> 8m, else 3m
预算: BULK=54000, cap=180000/270000
缓存: 静态层纹理外扩 64 host px
```

---

## 10. 风险与验证清单

| 风险 | 说明 | 验证 |
| --- | --- | --- |
| apt.dat 版本差异 | X-Plane 10/11/12 行格式略有不同 | 用多机场样本解析，检查跑道/机位数量 |
| 面板 UV 变化 | 机模更新后 UV/四角会变 | 启动时校验 UV 在 [0,1]，失败则禁用 OANS |
| 3D/2D 面板差异 | 两种模式渲染路径不同 | 分别截图对比 ND 位置 |
| OpenGL 状态污染 | 叠加会改 viewport/matrix/blend | 保存/恢复 FBO、矩阵、混合、scissor |
| 性能 | 大机场几何量大 | 静态缓存 + LOD + 预算，测 ZBAA/ZSPD |
| 数据许可 | OSM ODbL、GPL 宿主 | 保留版权声明，不复制 GPL 原生代码 |
| 路线规划 | oneway/同名滑行道/机位歧义 | 用真实机场做 64 项上限和连通性测试 |

---

## 11. 一句话总结

ToLiss OANS 的方法可以概括为：

> **用 apt.dat 构建机场矢量图，用 DSF/OSM 补建筑，用 Lua 做几何与绘制，用原生插件把这张图按机型 profile 贴到 ND 上，并用飞机状态机控制何时显示、何时交还 ND。**

对 757 的移植，难点不在几何算法，而在**ND 叠加位置（UV/四角）和飞机状态门控**；先把这两件事验证清楚，再谈建筑和路线规划。
