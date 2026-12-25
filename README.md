# 757 LNAV/VNAV Plus

> **Experimental CIFP + RNAV1 lateral guidance for the FlightFactor 757/767.**
> ARINC 424 sequences come from `Custom Data/CIFP/<ICAO>.dat`; coordinates are
> resolved from the nav database. See [`docs/CIFP_PROCEDURE_SOURCES.md`](docs/CIFP_PROCEDURE_SOURCES.md)
> and the bilingual [`RELEASE_NOTES.md`](RELEASE_NOTES.md).

**An independent X-Plane plugin that improves LNAV/VNAV guidance for the FlightFactor 757/767 — it does not modify SASL, the aircraft files, or the FF avionics plugin.**

> 独立的 X-Plane 插件，用于增强 FlightFactor 757/767 的 LNAV / VNAV 表现。它**不修改 SASL**、不改机模文件、也不改 FF 的 avionics 插件；只读取 FF757 公开的数据引用，并写入 X-Plane 标准的导航 / 飞行指引目标数据引用。删掉一个文件夹即可完全移除。

当前版本：**v1.3.0**（完整更新见 [`CHANGELOG.md`](CHANGELOG.md)；发布说明见 [`RELEASE_NOTES.md`](RELEASE_NOTES.md)）

> ## ⚠️ 使用前必做 / BEFORE FIRST USE
>
> **必须把至少一部 CDU 停在 `LEGS` 页面（优先右 CDU）；否则插件无法扫描航路，LNAV 增强不会生效。**
>
> **使用 FMS `DIR`（直飞）前，必须把 LNAV 数据源切换为 `GPS CDI`，并保持到下一个航点；本插件不自动检测 DIR。**
>
> **At least one CDU must be on the `LEGS` page before flight (right CDU preferred). Without it the route scanner cannot read the flight plan and the LNAV enhancement will stay idle.**
>
> **Before using FMS `DIR` (direct-to), switch the LNAV source to `GPS CDI` and keep it there until the next waypoint; the plugin does not auto-detect DIR.**
>
> **LNAV 横向精度：直航段实测 ≤ 0.03 NM（一般 0.01～0.03），转弯与出弯瞬间 0.2～0.3 NM；这是模拟增强层，不是认证导航。详见「限制与免责」。**
>
> **LNAV lateral accuracy: 0.03 NM or better on straight legs in flight test (typically 0.01-0.03), 0.2-0.3 NM during and just after a turn. A simulation enhancement, not certified navigation - see Limitations.**

**目录**： [中文](#中文) | [English](#english)

---

## 中文

### 功能概览

- **精度（先读这条）**：这是叠加在机模自动驾驶上的增强层，不是 FMS / 认证导航。**直航段横向偏差实测 ≤0.03 NM**（一般 0.01～0.03，靠 CDI 收敛律收尾，不再有 0.1 NM 的平行偏移）；转弯与出弯瞬间可到 0.2～0.3 NM。大侧风或 FMS CDI 读数静默的航段仍可能差一些，飞 RNP 0.05 类进近请自行评估。
- **RF 定半径弧段（CIFP-only）**：从 X-Plane `Custom Data/CIFP/<ICAO>.dat` 读取 ARINC 424 RF 航段（圆心、半径、左/右转、扫掠角），坐标由 nav database 解析。插件沿入弧航道带飞，弧上按“切线 + 径向修正”跟踪；RF 段完全绕过普通 LNAV 的路段锁存，避免弧后跳回旧腿。直腿后面若接 RF，不按出口弦做普通 flyby 预转；FMS 页/Airnav 一旦已排序到下一 RF 腿，活动点就在入口释放（不再等过点 1.5 NM），飞机先沿入口切线直飞，再由 RF 分支在弧入口前接管，避免 ROUTE→RF ARC 晚切；进入 RF 前还按 `lnav_rf_roll_lead_sec`（默认 8 s 弧长、`rfp` 权重）提前建立坡度，且活动 RF 弧未到出口径向时几何 fallback 不得提前切腿。RF 弧内由专用坡度律闭环（不被通用方向门丢前馈），弧末按出口切线卸载并用物理弧身份桥接 FMS 排序窗口。
- **横向控制：直滚默认，航向直写兜底**：默认 `lnav_bank_direct=1`，插件写绝对 FD 滚转角（航迹误差 + 坡度前馈，限 25°），同时保留航向直写路径。FD 滚转不可写或直滚关闭时，回退到 `override_nav_heading=1` + `nav_steer_deg_mag` 航向直写（风补角 `hdg−trk` + 航迹阻尼，限 ±10°），同一时间只允许一个横向控制器。机模每帧把 override 清 0 属正常，插件会重新置位。`lnav_heading_direct=0` 时直飞段交还机模、override 只保留在 RF 段；`lnav_rf_nav_override=0` 让 RF 段退回 ±4° FD 滚转修正。
- **LNAV 转弯（fly-by）：FD 主导的路径转弯**（`lnav_turn_mode=1`，默认）：坡度前馈在切点前 12 s 起淡入（`lnav_turn_fd_roll_in_lead_sec`；滚转慢的机模按 |弧坡度|/有效滚转率自动加 `lnav_turn_fd_roll_in_lag_sec`），**改出由剩余转角决定** —— 离出航向还差 `lnav_turn_fd_roll_out_err_deg`（默认 8°）以外时前馈权重保持 1，进到 8° 内才按比例卸坡，机翼不会在弯没转完时就平掉；叠加对弧切线的航迹误差阻尼项：弧前 22% 用入口增益 `lnav_turn_fd_k_track_entry` 0.5，22%–44% 平滑过渡到主增益（实机 `lnav_turn_fd_k_track` 1.6，默认 2.5）；小半径大转角弯（半径 <1.8 NM 且 ≥75°）另把 lead 坡度上限压到 12°（`lnav_turn_fd_tight_lead_bank_deg`），避免 90° 小弯进弧前就转过 24°。**FD 杆领先机翼不超过 8°**，稳态滚转约 1.6 °/s，杆不会被顶在 25° 限幅。计划坡度 22°、半径按地速算、弧与两段相切。浅弯按转角缩放坡度（`Δ/25°`，下限 15%），几度的航向修正不再用满坡度。**FMS 在弧上切腿时守住正在飞的角**，直到机翼对出站航向 2° 内才交还直航段律；前馈被方向检查丢掉时保持计划转向（不反向），目标航迹钳在出航向（不过头）。方向舵在弧上做贴弧辅助（`rudder_coord_arc_k` 0.25、限幅 `rudder_coord_arc_max` 0.08，随弧权重淡入淡出、0.05 NM 死区）：弧外把机头收进圆、弧内放宽，只加性叠加在协调转弯的舵偏上，不做覆盖。`lnav_turn_mode=0` 恢复前馈律。
- **LNAV 转弯（RF 弧）**：目标航迹 = 飞机当前径向的切线 + 到计划圆的径向误差修正（`atan2`，限 ±30°），RF 径向瞄准距离 `lnav_rf_radial_lookahead_nm`（默认 **0.8 NM**；`lnav_flyby_rf_lookahead_nm` 仅用于普通 flyby 的 RF-style 试验律）。**入口前**：若下一腿是 RF，取消普通 flyby 的提前转弯，直飞到弧切线入口，避免把 RF 出口弦当成转角。**弧内专用坡度律**（`rf_bank.h`，参考 LR330 RF 并适配 FF757 慢滚转）：不再被通用方向/趋势门关掉前馈；航迹误差 trim 内外都限 ±10°，圆内增益从 `0.3×kTrack` 随径向误差平滑升到 `kTrack`（到 0.15 NM 满增益）；带阻尼的径向项在圆内外均生效（`lnav_bank_arc_radial_gain/damp/max_deg`，现机 8/8/6，速率钳 ±2 NM/s），其自身限幅不超过 `|turnBank|-0.5`，且总指令相对计划转弯最多反 8°。**弧末按滚转率提前卸载坡度**（`omega × 坡度 / 有效滚转率`，上限 45% 弧长；下一腿同向 RF 不卸载）。若 guidance 已退出 RF 而 CDU 仍在同一物理弧上，出口桥保持有界 ±10° 的退出切线或同向链式弧实时切线，直到 FMS 真换腿；CDU 重扫重编号不丢桥。换段瞬间坡度目标冻结 `lnav_bank_leg_hold_sec`（默认 0.2 s）。反向换向（后继 RF 弧方向相反、且入口切线与本弧出口切线连续）时，本弧末段只做摆动前半程并与 RF 律混合（出口切线处 blend ≤0.5），不冻结目标航向、不丢径向捕获；lead-in 入口航点按 ident 重新解析，前一段是 RF 弧时用本弧入口切线代替弦；圆内修正下限带误差门限（≤0.15 NM 保持 35% 标称坡度、0.15–0.35 NM 线性淡出、更大误差保留 8° 反向上限）。
- **自定义导航数据路径（`+navpaths`，1.2.113）**：GNS430 数据现在同时支持 FF757 的 `Custom Data/STSFF/navdata/`（优先）和标准 X-Plane 的 `Custom Data/GNS430/navdata/`；`Waypoints.txt`、`Navaids.txt`、`Airports.txt`、`Proc` 和 `cycle_info.txt` 都从同一选中根读取。`NavDatabase` 另按 `Custom Data/earth_fix.dat` → `Resources/default data/earth_fix.dat` 读 custom earth_fix；CIFP/程序建造的机场匹配也回退 GNS430 的 `Airports.txt`。启动日志新增 `navdata paths: STSFF=… GNS430=… custom_earth_fix=… CIFP=…`，cycle 来源可为 `[GNS430]`。这修的是 1.2.90 日志里显示 `[Custom Data]` 而非 `[FF757 STSFF]` 的路径缺口（HANDOFF §8.0aw）。
- **RF 收敛收紧（`+rftight`，1.2.96）**：实飞 LS610→LS614 的 0.48 NM 外偏先由“上一 RF 弧被几何 fallback 提前放掉”和“无入口预滚、慢滚转跟不上”叠加导致（`bankCmd` 早已顶在 −25° 上限）。现在 `ActiveFixReached` 不会在活动腿本身为 RF 时被下一 RF 提前放行，几何 fallback 也先过 `ClampAdvancePastRfArcs`。RF 径向瞄准距离 `lnav_rf_radial_lookahead_nm` 默认 **0.8 NM**（0.05 / 0.07 / 0.15 NM 误差约转 3.6° / 5.0° / 10.6° 目标，±30° 钳位要到 0.46 NM 才触发），并在入口前按 `lnav_rf_roll_lead_sec=8` 做 8 s 弧长的 FD 预滚（同向已建坡度保持、同向截获≤6°、FD 杆领先≤8°）。`LNAV servo` 追加 `rfp=` 预滚权重。0.48 NM 不是“允许限幅太宽”；25° 坡度已打满，收紧的是提前量与径向响应。宿主模型 R6/375kt 入口最大路径误差 0.058 NM（无预滚 0.083）；这是回归目标，不是实飞/RNP 认证。
- **方向舵协调权限（`+rudauth`，1.2.95）**：总限幅保持 **0.25**、杆速率 0.4/s；协调三增益提高 1.6 倍（`rudder_coord_k_bank=0.0096`、`k_beta=0.048`、`k_roll=0.0192`）。1.2.93 实飞日志里旧增益最大只输出 0.163；新增益在约 25–26° 大坡度/有径向偏差时可真正用到 0.25，而在 10° 坡度约 0.096、不会全程满舵。弧度贴弧辅助仅在普通 flyby 弧生效，RF 弧依靠上述协调配平权限与横侧律。不新增 cfg 键。
- **LNAV 直航段回中线**：横向偏移不进控制链（`lnav_xtk_control_enable=0`）。直航段的目标航向 = 航段航向 + GPS CDI 收敛角 `clamp(lnav_cdi_converge_gain_deg_per_nm × CDI 偏差, ±lnav_cdi_converge_max_deg)`，默认 20 °/NM、上限 8°，与到点距离无关，偏差按约 2.9 NM 的 e 折距离衰减、不过零。只在直航段生效，FMS 航向与航段航向差超过 10° 时自动停用；`lnav_cdi_converge_enable=0` 为纯航向保持。**安全网**：横向偏差超过 1 NM 时，不论 `lnav_xtk_control_enable` 是否关闭，插件都用自算几何拦截，并**锁存到偏差回到 0.1 NM**（在 1 NM 处释放会让目标航向在门槛上跳 12–30°，机翼跟着满坡度反打；转弯期间自动让路，不会把弧的切线转歪）。CDI 指错腿、越界或航路重载后，不会再平行着飞；伺服行 `net=1` 表示安全网在工作。横向偏移仍保留在日志、dataref 与 RNP/ANP 监控里。
- **航点识别与排序**：以 CDU LEGS 第 1 页第 1 行为"下一个航点"，双向校正索引；辅以 FF757 `AirnavDis/AirnavBrg` 同步与沿航迹投影排序。**已过判定要求越过入航垂线且横向偏差 <2 NM**，6 NM 正横不再被当成已飞过；airnav 与 CDU 页同时卡在一个已飞过的点上时，`StallEscapeTarget` 会把它推走（出航弦投影与角点守卫都同意才动作）。**转弯完成按机翼判定**：航迹进入出航向 ±15° 且该点已到/过正横即视为弯已飞完（宽转弯、提前转弯滚出后平行飞也能解锁）；机翼离开入航向 ≥25° 时允许该点仍在机头前方 4 NM（浅弯伪造不出 25°，仍守 −1 NM）。**几何守卫**：要飞的腿起点还在机头前方 >0.5 NM 且转角 >5° 时直接拒绝、退回前一腿（伺服行 `ref=`）。重扫只能把活动索引往前推；航向锚定仅在 FMS 与自算航向差 ≤8° 时使用；CDI 校验需连续 ~2 s 不一致才降级，并有 `ROUTE HOLD` 兜底。RF 标注只在（入口→终点）在程序库中确为 RF 对时才成立。
- **CIFP 离场程序补全**：按航路前几个航点自动匹配最近机场（60 NM 内）的 CIFP SID；如果 CDU 路由从程序中间开始，允许 2 个航点且位于程序末尾的后缀匹配。程序航段、RF 圆弧和坐标在第一个公共航点处接回 FMS 航路；`cifp_procedure_route=0` 可关闭。CIFP 无跑道入口坐标，且跑道过渡与公共航段仍是分开的 CIFP 块，离场起始段可能从第一个可解析航点开始。
- **RNAV1 直接滚转**：`lnav_bank_direct=1`（默认）由插件写绝对 FD 滚转角，而不是只给航向目标；坡度按航迹误差 + 坡度前馈计算（`lnav_xtk_control_enable=1` 时再加偏航距项），限 25°，杆的转动速率 3°/s（`lnav_bank_rate_deg_s`），带 0.5°/0.02 NM 死区、0.08 s 低通和 0.5 的航迹转率阻尼。飞机实际滚转率是最终约束：FF757 的 AP 约为 0.2 °/s 每 1° 杆-坡度差，所以转弯律把杆的领先量限在 8°。fly-by 圆弧有坡度前馈，并在符号与当前目标航向误差相反时本帧不使用；RF 弧改走专用律（见上条），通用方向门不再关闭 RF 的前馈与径向闭环。菜单 **LNAV bank direct (RNAV1)** 可开关。RF 段不使用普通 LNAV 的路段锁存。
- **VNAV 垂直路径**：按约束高度/垂直路径计算所需升降率，路径归队按 `ROD_cmd = ROD_path + (h_actual − h_path) / τ`，默认 `τ=1.5 min`（`vnav_path_tau_min`）。`vnav_des_takeover=1`（1.2.63 起默认开启）时下降段走本版的连续剖面并接管俯仰，命令为 `俯仰 = γ_req + α + KP × VS误差 / (1.767 × GS) + 积分项`；α 用实测迎角（1.5 s 低通 + 0.5°/s 斜率限幅，低于冻结 bias 时保持最后有效值并缓慢向 bias 衰减），并叠加 VS 误差积分消除静差，优先权锁存到改平或落地。剖面终点取航线中**最低的已发布高度**（跑道/进近终点），复飞段约束不参与反推；`(500)/(520)` 等 50,000 ft 伪点已过滤。剖面坡度随**实时地速**在 **2.8–3.2°** 之间（`3.0 + (GS − 300 kt) × 0.004`，15 s 低通），TOD 之前用 −500 / −200 ft 滞回保持巡航高度，MCP 高度钳位跨过重扫帧并允许飞机在 MCP 下方 150 ft 内仍算在高度上。VNAV SPD（爬升/控速）阶段完全透传。CDU 高度限定符 `A`/`B` 按 ±200 ft 边界处理：`A` 表示最高不超过限制高度 +200 ft，`B` 表示最低不低于限制高度 −200 ft；已满足的边界不产生目标，否则以显示高度为目标。
- **VNAV 速度限制**：自动处理 250 KT / 10000 ft 硬限制，并按 1 NM / 10 KT 计算减速提前量（`vnav_speed_limits_enabled` 可关）；自动 250 KT 只在进入减速窗口后激活，不会在巡航高度提前几十海里点亮。
- **RNP / ANP 监控**：按飞行阶段给出 RNP（巡航 2.0 / 终端 1.0 / 最后进近 0.3 NM），ANP 按**正在飞的路径**量（弧上为相对计划圆的径向误差，弧后为出站段偏移）；持续超限约 2 s 显示 `NAV UNABLE RNP` 并写日志（仅提示，不干预操纵）。
- **航路读取**：优先读 FF757 私有 `rteData`；没有时扫描 CDU LEGS 页面（优先右 CDU），解析航点、高度、速度与航段距离，扫完恢复原页面。
- **性能**：插件启动时预建导航索引（FF757 Waypoints/Navaids/Airports + X-Plane `earth_fix.dat`，合计约 700k 条 / 11 MB 每实例；CDU 与 CIFP 各一份，约 1.3 s），之后按 ident 二分查找；飞行循环里没有磁盘扫描。
- **可观察、可关闭**：状态窗实时显示模式、航段来源、XTK、目标航向、RF 弧度进度、RNP/ANP、导航数据 AIRAC 周期与短版本号；每个增强层都能用菜单、配置或 dataref 单独关闭。

### 工作原理

| 层 | 读取 | 写入 | 作用 |
| --- | --- | --- | --- |
| **航路** | 优先 FF757 私有 `rteData`；否则通过公开 CDU 显示 dataref 读 LEGS 页面 | 仅在扫描期间按 CDU 翻页键，扫完恢复原页面 | 航点坐标、高度、速度、距离、当前/下一航段 |
| **LNAV** | 航路几何、当前航段、GPS CDI、FD 滚转、航迹/航向 | 默认 `flight_director_roll` + `override_flightdir_roll=1`（绝对滚转角，直滚模式）；回退为 `override_nav_heading=1` + `nav_steer_deg_mag` 航向直写 | 更平滑、带提前转弯和坡度保持的目标；避免转弯过早回正 |
| **RF 弧** | X-Plane CIFP `Custom Data/CIFP/<ICAO>.dat` 的 RF 行；坐标由 nav database 解析 | 同 LNAV 直滚/航向路径；RF 专用有界坡度律、弧末出口桥 | 插件带飞入弧与真实定半径弧；入口前不按出口弦预转，RF 不走普通 LNAV 路段锁存 |
| **VNAV** | 航路约束、垂直路径、FD 俯仰、MCP 高度 | `flight_director_pitch` + `override_flightdir_ptch`；cockpit2 FD 俯仰仅在可写时 | 带阻尼、限速率的垂直路径修正；SPD 模式透传 |
| **RNP/ANP** | 航路几何 | 不写 | 仅状态窗与日志提示 |

插件按**透传**原则设计：只在 FF757 自动驾驶接通且识别到对应 LNAV/VNAV 模式时写入；VNAV 只在 ±2.5° 俯仰限幅内修正，绝不逆着 MCP 高度主动爬升/下降；缺少必要 dataref 时对应层自动待命，飞机行为与未装插件时一致。

不读取、不修改任何机模文件、SASL 脚本、`.secured` 模块或 FF 二进制。唯一写入的 `757Avionics/*` dataref 是扫描期间用到的 CDU 翻页键。

### 兼容性

- **X-Plane 12**（主要目标）。XP11.30+ 可能可用（只用稳定 XPLM API），但未测试。
- **FlightFactor 757 v2**（所有使用 `757767Avionics` 的 -200/-300/F 型号）。767 共用 avionics，也会被识别，但不是主要目标。
- 当前发布包 `757LVNAVPlus-win-1.3.0.zip` 为 **Windows x64**；其他平台按源码构建。

FF757 私有航路 dataref 是**未公开**的：插件做尽力绑定，并始终用标准 GPS CDI 校验。如果某版本完全不暴露私有航路树（本机测试的 FF757 v2 就是如此），插件改读 CDU **LEGS 页面**：抓取显示的航点、高度、速度与航段距离，用 FF757 navdata 解析坐标，扫完恢复原页面。如果连 CDU 显示也不可用，LNAV 回退到 GPS CDI，仍可工作。

扫描需要两台 CDU 中至少一台停在 LEGS 页，优先使用右 CDU 以保留机长 CDU。扫描期间插件会短暂翻页，结束后回到原页面。默认按**可见页面内容变化**触发；内容不变不重复扫描，默认没有定时扫描。`MOD` 页内容变化会扫一次但保留原 ACT 缓存；`EXEC`（ACT RTE）后再扫描替换。菜单 **Rescan CDU route** 可手动扫描；**Dump diagnostics** 只写日志、不触发扫描。

当前航点每 0.5 s 用 FF757 `AirnavDis` + `AirnavBrg` 同步；CDU LEGS 第 1 页第 1 行（下一个航点）双向权威；几何回退只在飞机真正沿出航方向越过该点时才推进；FMS 在转弯起始点提前推进 TO 航点时守住当前活动点；重扫只能把活动索引往前推，不会拨回已飞过的点。每次扫描都会在 `Output/757LVNAVPlus.log` 写 `CDU scan begin` / `CDU scan done`。

### 安装

1. **完全退出 X-Plane。**
2. 解压发布包（根目录就是 `757LVNAVPlus/`），把整个文件夹复制到 757 机型的 `plugins/` 下：

   ```
   X-Plane 12/Aircraft/<你的 757 机型目录>/plugins/757LVNAVPlus/
   ```

   最终结构：

   ```
   Boeing757-Full/
     plugins/
       757LVNAVPlus/
         64/
           win.xpl   (mac 为 mac.xpl，Linux 为 lin.xpl)
         docs/
         licenses/
         README.md
         RELEASE_NOTES.md
         CHANGELOG.md
         LICENSE
         NOTICE.md
         THIRD_PARTY_NOTICES.md
   ```

   不要多套一层同名文件夹——`.xpl` 必须直接位于 `757LVNAVPlus/64/` 下；若 `plugins/` 下直接有残留的 `64/win.xpl`，删掉它。

3. 启动 X-Plane 并加载 FF757，`Plugins → 757 LNAV/VNAV Plus` 应出现。`Log.txt` 中应能看到：

   ```
   [757LVNAV+] 757 LNAV/VNAV Plus v1.3.0 starting
   [757LVNAV+] FF avionics datarefs: found
   ```

   判断插件有没有起来只搜 `757LVNAV+]`（不要带版本串，版本串含多段标记）。

   可能出现"未签名插件"提示；若模拟器设置为阻止未签名插件，请在插件安全设置里放行。

4. 打开 **Plugins → 757 LNAV/VNAV Plus**，按需启用各层。

插件会生成：

```
X-Plane 12/Output/preferences/757LVNAVPlus.cfg
X-Plane 12/Output/757LVNAVPlus.log
```

删除配置文件即可恢复默认。

### 首次使用

1. 在 FF757 FMS 里装载航路，并让一台 CDU 停在 LEGS 页（优先右 CDU）。
2. 正常接通 LNAV/VNAV，从菜单打开状态窗。
3. 普通航段显示 `src=ROUTE`，notes 通常为 `direct bank ±xx.x (RNAV1)`；RF 段显示 `src=RF ARC` 和 `RFarc=..%`。如果直滚不可用或关闭，notes 会回到 `nav target + FD roll` / heading-direct 一类提示。航路行下面还会显示 `CIFP: <SID> <transition>, n/n fixes, n RF`。
4. 飞行中改航路后用菜单 **Rescan CDU route**。
5. 若你的构建报告的模式值与默认不符，调整配置里的 `lnav_roll_mode`、`vnav_pitch_mode_a/b/c`、`ap_cmd_mode` 后重新加载配置。

### 状态窗阅读

| 行 | 含义 |
| --- | --- |
| `AP : mode / roll / pitch / vnavPhase` | FF757 原始自动驾驶模式值 |
| `LNAV : ACTIVE src=ROUTE / RF ARC / ROUTE HOLD / GPS CDI` | LNAV 层状态与航路来源 |
| `CIFP: <SID> <transition>, n/n fixes, n RF` | 当前 CIFP 离场覆盖：程序名、过渡、解析航点数、RF 段数；无匹配时显示 `no CIFP departure match` |
| `base / target / corr` | 基准航向、目标航向、滚转修正 |
| `turn=..% / RFarc=..%` | 转弯进度 / RF 弧度进度 |
| `BankD=1`（Config 行） | 直滚模式开关状态；`1` 表示写绝对 FD 滚转角，`0` 表示航向直写/回退 |
| `active #n -> next #n` | 当前与下一航点索引 |
| `RNP=.. ANP(trk)=.. OK / NAV UNABLE RNP` | RNP 要求与航迹保持估计（`ANP(trk)` 是代理量，不是 FMS 的 GPS/IRS ANP） |
| `VNAV : PTH ACTIVE / SPD STBY` | FF757 VNAV 子模式；`ACTIVE` = 正在修正，`STBY` = 已识别但不干预 |
| `reqVS / vs / corr` | 所需升降率、实际升降率、俯仰修正 |
| `Notes` | 直滚/航向直写、RF 入弧/弧段、俯仰优先权、只读 dataref、保持状态 |

### 默认行为

- **LNAV** 开启：改善航向跟踪、提前转弯与 RF 弧。
- **VNAV** 开启：小幅垂直路径修正 + FD 俯仰平滑。
- **VNAV smoothing** 开启：无垂直路径时只平滑 FD 俯仰基线（不做修正）。
- **直滚默认开启**（`lnav_bank_direct=1`）：写绝对 FD 滚转角，限 25°、杆速率 3°/s、低通 0.08 s、转率阻尼 0.5；FD 滚转不可写时自动回退到航向直写。`lnav_heading_direct=0` 则直飞段交还机模、override 只用于 RF 段；`lnav_rf_nav_override=0` 让 RF 段退回 ±4° FD 滚转；`lnav_rf_enabled=0` 则 RF 段完全透传。
- **CIFP 离场覆盖**默认开启（`cifp_procedure_route=1`）；不匹配时自动使用原始 FMS 航路。
- 地面、AP 断开、未识别到导航/垂直模式、航路或 CDI 无效时自动待命。

### 安全限值（默认）

| 限值 | 默认 |
| --- | --- |
| LNAV 横向精度 | 直航段实测 **≤0.03 NM**；转弯 / 出弯 0.2～0.3 NM（见「限制与免责」） |
| 直航段 CDI 收敛角 | 20 °/NM × CDI 偏差，上限 8°（`lnav_xtk_control_enable=1` 时另加 30° 截获 / 45° 直飞上限） |
| LNAV 航向误差钳位 | 60° |
| LNAV 转弯律（fly-by） | FD 主导（`lnav_turn_mode=1`），计划坡度 22°，提前量 12 s，改出按剩余转角（出航向 8° 内开始卸坡） |
| 弧中切点误差增益 | 入口 0.5（`lnav_turn_fd_k_track_entry`），22%–44% 过渡到主增益（实机 `lnav_turn_fd_k_track` 1.6，默认 2.5）；只做航向阻尼 |
| 小半径弯 lead 坡度 | 半径 <1.8 NM 且转弯 ≥75° 时上限 12°（`lnav_turn_fd_tight_lead_bank_deg`） |
| 方向舵贴弧辅助 | `rudder_coord_arc_k` 0.25 trim/NM、限幅 0.08；随弧权重淡入淡出，0.05 NM 死区 |
| RUD 协调配平 | 总限幅 `rudder_coord_max=0.25`（不变）、slew 0.4/s；`k_bank/k_beta/k_roll=0.0096/0.048/0.0192`（1.6×）；大坡度约 25–26° 可达到 0.25，10° 坡度约 0.096 |
| FD 杆领先机翼 | ≤ 8°（`lnav_turn_fd_max_lead_deg`，0 = 不限） |
| 浅弯坡度缩放 | `clamp(Δ/25°, 0.15, 1.0)` × 计划坡度 |
| 换腿保持 | 到出站航向 2° 内；距离保护 `max(3 NM, 2.5 × 半径)` |
| LNAV fly-by 弧引导（仅 `lnav_turn_mode=0` 的普通 flyby；RF 用专用律） | 当前径向切线 + 径向误差修正，限 ±30°，前视 1 NM |
| LNAV 换段坡度冻结 | 0.2 s |
| LNAV 提前转弯使用坡度 | 22°（`lnav_turn_bank_deg`，全速域） |
| RF 出弧提前量 | `omega × 坡度 / 有效滚转率`，上限 45% 弧长；同向下一 RF 弧不卸坡 |
| RF 航迹 trim / 反坡上限 | 内外均限 ±10°；圆内增益到 0.15 NM 平滑升至 `kTrack`；总反坡 ≤ 8° |
| RF 径向闭环 | 内外均生效，8/8/6（`lnav_bank_arc_radial_*`），速率钳 ±2 NM/s，自身不可反坡 |
| RF 径向瞄准距离 | **0.8 NM**（`lnav_rf_radial_lookahead_nm`，clamp 0.05–2.0）；0.05 / 0.07 / 0.15 NM 误差 → 约 3.6° / 5.0° / 10.6° 目标修正 |
| RF 入口预滚 | `lnav_rf_roll_lead_sec=8` s 弧长；线性 `rfp` 权重；FD lead ≤8°、同向截获 ≤6° |
| RF 出口桥 | 同物理弧（出口点+半径+后继点）FMS 排序未换腿时 ±10°；同向链式弧跟实时切线 |
| 直滚坡度上限 | 25° |
| 直滚指令速率 | 3°/s（`lnav_bank_rate_deg_s`） |
| 直滚低通 / 死区 | 0.08 s；0.5° / 0.02 NM |
| 直滚转率阻尼 | 0.5°/（°/s），上限 6° |
| VNAV 俯仰修正 | ±2.5° |
| VNAV 俯仰变化率 | 3°/s |
| VNAV 所需升降率 | ±4000 fpm |
| VNAV 平滑时间常数 | 0.12 s |
| VNAV 硬限速 | 10000 ft 以下 250 KT |
| VNAV 减速提前量 | 每 10 KT 提前 1 NM |

均可在 [`docs/CONFIG.md`](docs/CONFIG.md) 中调整；双语操作说明见 [`docs/USAGE.md`](docs/USAGE.md)。

### 菜单、命令与 dataref

菜单项：

- `Enable plugin`
- `LNAV enhancement`
- `VNAV enhancement`
- `VNAV smoothing`
- `LNAV FD roll (experimental)`
- `CIFP departure route`
- `LNAV bank direct (RNAV1)`
- `Rescan CDU route`
- `Show status window`
- `Reload config`
- `Reset defaults`
- `Dump diagnostics`
- `About`

可绑定命令：

| 命令 | 作用 |
| --- | --- |
| `757lvnv/toggle` | 总开关 |
| `757lvnv/toggle_lnav` | LNAV 增强开关 |
| `757lvnv/toggle_vnav` | VNAV 增强开关 |
| `757lvnv/toggle_fd_roll` | 实验性 LNAV FD 滚转开关 |
| `757lvnv/toggle_cdi_source` | LNAV 数据源在 route / GPS CDI 之间切换 |
| `757lvnv/status_window` | 显示/隐藏状态窗 |
| `757lvnv/dump` | 把 dataref 诊断写入 `Output/757LVNAVPlus.log` |

发布的 dataref（前缀 `757lvnv/`）：

| dataref | 类型 | 说明 |
| --- | --- | --- |
| `enabled` | int RW | 总开关 |
| `lnav_enabled` | int RW | LNAV 层 |
| `vnav_enabled` | int RW | VNAV 层 |
| `status` | int R | 0 关闭，1 待命，2 工作，3 非 FF757 |
| `lnav_active` | int R | LNAV 正在写入 |
| `vnav_active` | int R | VNAV 正在写入 |
| `route_valid` | int R | 航路模型有效 |
| `route_source` | int R | 0 无，1 私有 `rteData`，2 CDU LEGS 页 |
| `route_legs`, `route_wpts` | int R | 航路规模 |
| `active_wpt`, `active_leg`, `next_leg` | int R | 当前索引 |
| `route/first_lat`, `route/first_lon` | float R | 航路首个有效航点坐标（航路无效时为 0） |
| `route/last_lat`, `route/last_lon` | float R | 航路最后一个有效航点坐标（航路无效时为 0） |
| `ap_mode`, `roll_mode`, `pitch_mode`, `vnav_phase` | int R | FF757 原始模式值 |
| `ap_engaged`, `lnav_override` | int R | 检测状态（含插件在 RF 段持有的 override） |
| `xtk_nm`, `distance_nm` | float R | 偏航距 / 距离 |
| `base_course_deg`, `desired_course_deg` | float R | 航向目标 |
| `lnav_correction_deg` | float R | LNAV 修正量 |
| `target_alt_ft`, `required_vs_fpm`, `vs_error_fpm` | float R | VNAV 路径 |
| `vnav_correction_deg` | float R | VNAV 修正量 |
| `cdi_xtk_nm` | float R | CDI 原始偏航距 |

可用于 DataRefTool、硬件绑定或自定义 UI。

### 故障排查

- **菜单里没有插件**：当前发布包仅 Windows x64；确认放在**当前加载机型**的 `plugins/757LVNAVPlus/64/win.xpl`、复制时 X-Plane 已关闭、插件管理器中未禁用。检查 `Log.txt` 里的 `757LVNAVPlus` / `dlerror` / `Failed to load`。
- **`written=1` 但无效果**：X-Plane 按加载顺序执行插件回调。把文件夹改名为 `zzz_757LVNAVPlus` 后重启，让插件回调晚于 FF757 自身的写入。
- **CDU 未扫描**：必须有一台 CDU 停在 LEGS 页；插件不会从任意页面自动导航到 LEGS，装载航路后用 **Rescan CDU route**。
- **RF override 提示**：机模每帧把 `override_nav_heading` 清 0 是正常现象，插件会重新置位。若更希望只用滚转，设 `lnav_rf_nav_override=0`。
- **直滚没有跟随**：确认 Config 行 `BankD=1`，且日志中 `LNAV servo` 的 `bankCmd` 有值。若 FD roll 不可写，插件会回退到航向直写并在 notes 提示；此时可关闭直滚（菜单或 `lnav_bank_direct=0`）。
- **RF 段航向卡住**：先看 `tb=` 与 `ff=`。`ff=0` 表示前馈方向与目标航向误差相反、已忽略，属正常保护；若仍卡住，附上 `src=RF ARC` 那几行日志。
- **CIFP 没匹配**：检查最近机场是否在 60 NM 内、CIFP 文件是否存在，以及状态窗 `CIFP:` 行；程序从中间开始时至少要匹配到程序末尾 2 个航点。
- **`NAV UNABLE RNP`**：ANP 相对本插件正在飞的路径计算（弧上为径向误差），不是 FMS 的 GPS/IRS ANP；仅提示，不参与操纵。切入航路时偏得较多、或大弯出弯刚切到下一段时，可能出现持续几秒的短促告警并自动清除。
- **直航段不回中线 / 左右摆动**：看 `LNAV servo` 行的 `cdi=` 与 `corr=`（应约为 10 × cdi）。不回中线先确认 `lnav_cdi_converge_enable=1`；收敛太慢把 `lnav_cdi_converge_gain_deg_per_nm` 调到 15；有摆动调到 5，或设 `lnav_cdi_converge_enable=0` 改为纯航向保持。
- **转弯中途改了方向**：附上日志里该段前后各 30 行（含 `CDU active` 与 `route:` 行），重点看 `arc`、`rerr`、`bankCmd`；弧上 `base` 应保持旧航段直到弧飞完，`note` 带 `(leg latch)`。
- **转弯摆过头 / 出弯过冲**：看 `rerr` 是否在 ±0.3 NM 内、`fd` 与 `bank` 的差是否超过 8°。出弯偏早把 `lnav_turn_fd_roll_out_err_deg` 加 2（到 10–12）；进弯太早把 `lnav_turn_fd_roll_in_lead_sec` 降到 8。弧外/弧内的持续偏差先看 `rudder_coord_arc_k` 是否在 0.2–0.4。
- **小角度修正却压了大坡度**：确认版本串含 `fdlead`；`tot` 很小（<10°）时坡度应同比例缩小，若仍给满 22° 请附该段日志。

### 从源码构建

需要 CMake 3.20+、C++17 编译器与 [X-Plane SDK](https://github.com/X-Plane/xpsdk)（未设置 `XPLANE_SDK_DIR` 时 CMake 会自动拉取）。

```bash
cmake -S . -B build -DXPLANE_SDK_DIR=/path/to/xpsdk -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

产物位于 `build/dist/64/`：`win.xpl`、`mac.xpl` 或 `lin.xpl`。复制到机型的 `plugins/757LVNAVPlus/64/`。

也可用 Zig 作为便携 C++ 编译器本地构建：

```powershell
zig c++ -std=c++17 -O2 -shared -DIBM=1 -DXPLM200=1 -DXPLM210=1 -DXPLM300=1 `
  -DXPLM301=1 -DXPLM303=1 -I xpsdk/CHeaders/XPLM -I xpsdk/CHeaders/Widgets `
  -I src src/plugin.cpp src/config.cpp src/route_reader.cpp src/guidance.cpp `
  src/cdu_parser.cpp src/cdu_reader.cpp src/nav_database.cpp src/cifp_parser.cpp `
  src/procedure_parser.cpp src/procedure_route.cpp src/bank_controller.cpp `
  xpsdk/Libraries/Win/XPLM_64.lib -o win.xpl
```

### 为什么不改 SASL

SASL 是机模使用的加密脚本环境。修改它脆弱、涉及许可，并且每次 FF757 更新都会失效。本插件刻意与机模**进程外隔离**：

- 它是 `plugins/757LVNAVPlus/64/` 下的普通 XPLM 插件；
- 从不加载、解密、替换或修补 `.secured` 文件；
- 只使用公开的 X-Plane dataref 和 avionics 插件已发布的 FF757 dataref；
- 删除一个文件夹即可移除。

因此它不能新增 FMS 页面或修改 FF757 CDU，只增强现有自动驾驶已经消费的引导。

### 限制与免责

- **实验性**：已编译并通过单元测试（935 项），LNAV 横向引导在一台机器、四条航线上实飞验证过，未在所有 FF757 变体上验证；请先在可弃档或带安全员的情况下试飞。
- **LNAV 横向精度**：直航段稳态偏差已压到 **≤0.03 NM**（实测 0.01～0.03），转弯与出弯瞬间仍是 0.2～0.3 NM。做法：直航段 CDI 收敛律（20 °/NM、上限 8°，e 折 2.9 NM）不再在 0.05 NM 处自动停用（`lnav_cdi_converge_min_nm=0.008`），且存在收敛偏置时直航段死区不再把坡度清零；`lnav_xtk_control_enable` 仍为 0，没有引入 xtk 直控。限制：收敛依赖 FMS 的 `cdi`，读数静默（报 0 而实际有偏差）的航段会慢一些；测试基于一台机器、四条航线。
- 其他已知残留：高速度 + 逆风时大转弯的坡度会顶到 25° 限幅（计划半径按地速算，是指令饱和不是失步）；零星短促的 `NAV UNABLE RNP`（几秒内自动清除）。详见 [`RELEASE_NOTES.md`](RELEASE_NOTES.md)。
- FF757 航路 dataref 未公开；以 CDI 校验为护栏。私有树缺失时改读 CDU LEGS 页（扫描会短暂翻页再恢复）。
- RF 弧依赖 X-Plane CIFP：CIFP 没有对应 RF 行时按普通直飞段处理。CIFP 不含跑道入口坐标，且跑道过渡与公共航段是分开的块，离场第一段可能从第一个可解析航点开始。
- CIFP SID 检测基于航点 ident：平行跑道的程序如果共享很长前缀可能并列选中，状态窗会显示实际选中的程序名；CIFP 周期也可能与 FF757 navdata 不同，使用前对照 FMS 航路。
- VNAV 效果取决于机模是否走旧版 FD 俯仰路径；若 `written=0`，VNAV 未到达伺服层，可只用 LNAV 或反馈 dataref 值。
- 若私有航路高度/`vtk` 不可用，VNAV 以 FD 俯仰平滑层运行（`src=FD SMOOTH`，修正量 0）。
- 与 FlightFactor、StepToSky、Laminar Research、Boeing 无关联；757/767 名称为各自商标。
- 风险自负：这是飞行模拟增强，不是认证导航或自动驾驶系统。

### 许可证

MIT，版权 **JACKGONG**。详见 [`LICENSE`](LICENSE)。

允许自由再分发（原始或修改版，含商业分发），但必须在文档、关于框或致谢中保留作者署名 **JACKGONG**，不得删除或替换。每次启动都会在 `Output/757LVNAVPlus.log` 记录该声明。完整双语声明见 [`NOTICE.md`](NOTICE.md)。第三方构建依赖与声明见 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)。

### 致谢

- **JACKGONG** — 757 LNAV/VNAV Plus 作者与维护者。
- FlightFactor / StepToSky — 757/767 Professional 系列。
- Laminar Research — X-Plane SDK。
- FF757 社区 — dataref 观测与试飞反馈。

测试后请附上状态窗内容与 `Log.txt` 中的 `[757LVNAV+]` 行，这是改进模式识别与增益默认值最快的方式。

---

## English

### What it does

The FlightFactor 757 has a deep custom FMS and autopilot. Its LNAV can cut
corners, overshoot turns or fly RF legs as polygons, its VNAV pitch can be
noisy, and it does not monitor RNP. This plugin adds a **supervisory guidance
layer** on top of the aircraft's own autopilot.

- **Accuracy (read this first)**: this is a supervisory layer over the model's
  autopilot, not an FMS-grade or certified guidance system. The straight-leg
  cross-track offset measures **0.03 NM or better** in flight test (typically
  0.01-0.03, closed by the CDI convergence law; the old 0.1 NM parallel offset
  is gone), with 0.2-0.3 NM during and just after a turn. Strong crosswinds or
  legs where the FMS CDI reads silent can still do worse - judge for yourself
  before an RNP 0.05-style approach.
- **RF constant-radius arcs (CIFP-only)**: geometry comes from X-Plane
  `Custom Data/CIFP/<ICAO>.dat` ARINC 424 RF rows (centre, radius, left/right,
  sweep); coordinates are resolved through the nav database. The plugin flies
  the lead-in, captures the circle and tracks the tangent with a bounded radial
  correction. RF legs bypass the ordinary LNAV leg latch completely. A straight
  leg ending at an RF arc no longer treats the exit-fix chord as a fly-by
  corner; it flies to the tangent entry. RF arcs use a dedicated bank law with
  bounded track trim, radial capture inside and outside the circle, and a
  bounded exit bridge (reference: LR330 RF, adapted for the FF757 roll lag).
- **Lateral control: direct bank by default, heading-direct fallback**:
  `lnav_bank_direct=1` writes an absolute FD roll target (track error +
  bank feed-forward, 25° cap). If FD roll is not writable or direct bank is disabled,
  the plugin falls back to `override_nav_heading=1` +
  `nav_steer_deg_mag` heading guidance (wind-correction angle plus track
  damping, ±10°). Only one lateral controller is active at a time. The model
  clearing the override every frame is normal and is re-asserted.
  `lnav_heading_direct=0` hands straight legs back to the FF757 and keeps the
  override RF-only; `lnav_rf_nav_override=0` uses the ±4° FD-roll nudge on RF.
- **LNAV turns (fly-by): FD-led path turn** (`lnav_turn_mode=1`, default). The
  bank feed-forward fades in from 12 s before the tangent point
  (`lnav_turn_fd_roll_in_lead_sec`, extended by `lnav_turn_fd_roll_in_lag_sec`
  when the aircraft rolls slowly) and **rolls out on the turn still to be flown**:
  the weight stays 1 until the outbound course is within
  `lnav_turn_fd_roll_out_err_deg` (8°), then falls in proportion to the
  remainder, so the wings do not level before the corner is finished. A
  track-error term damps the heading against the arc tangent: the first 22% of
  the arc uses the entry gain (`lnav_turn_fd_k_track_entry` 0.5), blending by
  44% to the main gain (`lnav_turn_fd_k_track`, live 1.6, default 2.5). Tight
  large-angle corners (radius < 1.8 NM and at least 75°) also cap the lead bank
  at 12° (`lnav_turn_fd_tight_lead_bank_deg`) so a 1.5 NM 90° corner does not
  enter the arc 24° pre-turned. **the FD bar leads the wings
  by at most 8°**, giving a steady ~1.6 °/s roll instead of pinning the bar at
  the 25° cap. Planned bank 22°, radius from groundspeed, arc tangent to both
  legs. Shallow corners scale the bank with the turn size (`Δ/25°`, floor 15%),
  so a few degrees of course change is not flown with full bank. **When the FMS
  advances its active leg on the arc, the corner being flown is held** until the
  wings are within 2° of the outbound course. No reversal (the planned direction
  is kept when the direction check drops the feed-forward) and no over-turn
  (clamped at the outbound course). The rudder adds an arc-tracking trim
  (`rudder_coord_arc_k` 0.25, capped by `rudder_coord_arc_max` 0.08, faded with
  the arc weight, 0.05 NM dead band): it tightens the arc from outside and eases
  it from inside, added on top of the coordinated-turn rudder without
  overriding it. `lnav_turn_mode=0` restores the feed-forward law.
- **LNAV turns (RF arcs)**: the target course is the tangent at the aircraft's
  current radial plus a correction for the radial error to the planned circle
  (`atan2`, clamped ±30°), radial look-ahead `lnav_rf_radial_lookahead_nm`
  (**0.8 NM** default; `lnav_flyby_rf_lookahead_nm` is only for
  the RF-style experimental law on ordinary fly-by arcs).
  **Entry:** when the next leg is an RF arc, ordinary fly-by anticipation is
  suppressed, so the straight leg reaches the tangent entry without banking
  toward the arc's exit chord.  As soon as the FMS page/anchor sequences to
  that RF leg, the active index is released at the entry fix instead of
  waiting for the ordinary fly-by 1.5 NM overflight guard; guidance's RF
  lead-in flies the inbound tangent line and takes over before/at the entry
  radial (live 1.2.93 could otherwise switch only at arc 7.5°). Before capture
  an 8 s-of-arc **RF pre-roll** (`lnav_rf_roll_lead_sec`, `rfp=` in the servo
  log) starts rolling toward the arc's bank using the FF757 FD lead law.
  An active RF arc is never released early by the next-RF entry rule, and the
  geometric fallback calls `ClampAdvancePastRfArcs` before its chord test.
  **Dedicated RF bank law** (`rf_bank.h`, referencing LR330 RF and adapted to
  the FF757's slow roll): the generic direction/trend gates no longer remove
  feed-forward or radial capture. Track-error trim is bounded to ±10° inside
  and outside; the inside gain blends smoothly from `0.3*kTrack` to `kTrack`
  as the inside error reaches 0.15 NM. The rate-damped radial term uses
  `lnav_bank_arc_radial_gain/damp/max_deg` (8/8/6 in the aircraft config) with
  radial rate clamped ±2 NM/s; on its own it cannot reverse the turn, and the
  total command is capped at 8° against the planned turn.
  The arc bank is **unloaded before the end** at the rate the wings can follow
  (`omega * bank / effective roll rate`, at most 45% of the arc; a
  same-direction next RF leg keeps it).
  **Exit bridge:** if guidance leaves `RF ARC` before the CDU sequences, the
  same physical arc (exit fix + radius + successor, independent of rescan
  leg numbers) holds a bounded ±10° exit tangent; adjacent same-direction
  arcs follow the live tangent instead. A real leg advance releases it. The
  bank target is frozen for `lnav_bank_leg_hold_sec` (0.2 s) at a leg change.
  **Tangent-continuous reversal:** when the next RF arc turns the opposite way and its
  entry tangent equals this arc's exit tangent, only the first half of the bank swing
  happens before the junction and it is blended with this arc's own law (blend at most
  0.5 at the exit tangent), so the target course is not frozen and radial capture is not
  dropped.  The lead-in entry waypoint is re-resolved by ident, and a chained RF
  predecessor uses this arc's entry tangent instead of the chord.  The inside-correction
  floor is band-limited: 35% of the nominal bank up to 0.15 NM, fading linearly to
  nothing at 0.35 NM, beyond which the bounded 8 deg reverse bank is back.
- **Custom navdata path support (`+navpaths`, 1.2.113)**: GNS430 data can now
  live under either `Custom Data/STSFF/navdata/` (preferred) or the standard
  `Custom Data/GNS430/navdata/`.  Waypoints, navaids, airports, Proc and
  cycle_info are selected as one complete root.  `NavDatabase` also reads
  `Custom Data/earth_fix.dat` before the default earth_fix, and CIFP/procedure
  airport matching falls back to GNS430 `Airports.txt`.  Startup now logs
  `navdata paths: STSFF=… GNS430=… custom_earth_fix=… CIFP=…`; the cycle source
  can show `[GNS430]`.  This closes the path gap behind the v1.2.90 log's
  `[Custom Data]` source (HANDOFF §8.0aw).
- **RF containment tightening (`+rftight`, 1.2.96)**: the 0.48 NM LS610→LS614
  excursion in the 1.2.95 flight came from the previous RF arc being released
  early by the geometric fallback plus no entry pre-roll on the FF757's slow
  roll (bankCmd was already saturated at -25°).  `ActiveFixReached` now keeps an
  active RF arc until its exit radial even when the next leg is RF; the
  geometric fallback is RF-clamped; RF radial look-ahead defaults to **0.8 NM**
  (0.05 / 0.07 / 0.15 NM errors rotate the target about 3.6° / 5.0° / 10.6°); and an
  **8 s** pre-roll establishes bank before entry.  The 25° bank cap, ±10°/6°
  trims, 8° reverse-bank cap and RNP autopilot gates are unchanged.  Host model
  for R6/375 kt: max path error **0.058 NM** with pre-roll (0.083 without).
  This is a regression guard, not flight or RNP certification.
- **Rudder coordination authority (`+rudauth`, 1.2.95)**: the total bias cap
  stays **0.25** with the 0.4/s slew. The three coordination gains are 1.6x
  (`rudder_coord_k_bank=0.0096`, `k_beta=0.048`, `k_roll=0.0192`). In the
  1.2.93 flight log the old gains produced a maximum |out| of only 0.163.
  With the new gains a steep 25-26° turn with radial deviation can use the
  full 0.25, while a 10° bank still asks about 0.096 rather than full rudder.
  Arc-tracking assist remains for ordinary fly-by arcs only; RF arcs rely on
  this coordination authority and the lateral law. No new cfg key.
- **LNAV straight-leg convergence**: cross-track is not in the control chain
  (`lnav_xtk_control_enable=0`). On a straight leg the desired course is the
  leg course plus a GPS CDI convergence angle
  `clamp(lnav_cdi_converge_gain_deg_per_nm * CDI deviation, +/-lnav_cdi_converge_max_deg)`
  — 20 deg/NM and an 8° cap by default, independent of the distance to the fix,
  with an exponential decay (e-fold about 2.9 NM) that does not cross over.
  Straight legs only, disabled when the FMS course differs from the leg by more
  than 10°; `lnav_cdi_converge_enable=0` is pure heading hold. Cross-track is
  still reported in logs, datarefs and RNP/ANP monitoring.  **Safety net**: past
  1 NM of cross-track the plugin's own geometry intercepts regardless of
  `lnav_xtk_control_enable`, so a CDI on the wrong leg (or off scale after a
  route reload) can no longer leave the aircraft paralleling its own leg.
  It **latches until the offset is back under 0.1 NM**: releasing at the 1 NM
  threshold steps the target course by 12-30 deg, which the wings answer with
  a full bank reversal and which parks the capture at ~0.9 NM.  It is dropped
  while a planned turn is flown so it can never rotate an arc tangent;
  `net=1` in the servo line shows it active.
- **Waypoint recognition and sequencing**: CDU LEGS page 1 line 1 (the next
  waypoint) is authoritative in both directions, backed by `AirnavDis/AirnavBrg`
  sync and along-track sequencing.  A fix counts as overflown only when the
  aircraft is past the inbound perpendicular **and** within 2 NM of that line,
  so an aircraft 6 NM abeam no longer skips a corner it has not turned.  When
  both the Airnav anchor and the CDU page sit on a fix already flown past,
  `StallEscapeTarget` moves it on, requiring the outbound-chord projection and
  the corner guard to agree.  **A flown corner is recognised by the wings**:
  track within 15° of the outbound course and the fix at or past the beam
  (`TurnedOntoOutbound`), which releases wide or early turns that rolled out
  parallel; once the wing is 25° or more off the inbound course the fix may
  still be up to 4 NM ahead.  **Geometric refusal**: a leg whose start fix is
  more than 0.5 NM ahead and whose corner is a real turn (>5°) is refused and
  the previous leg is flown (`ref=` in the servo line).  A rescan can only move
  the active index forward; FMS course anchoring is used only within 8°; CDI
  validation needs ~2 s of sustained disagreement before downgrading, with
  `ROUTE HOLD` as the fallback.  A leg is annotated as RF only when its
  entry->exit pair really is RF in the procedure database.

- **CIFP departure completion**: the active SID is matched from the route's
  first fixes against the nearest airport CIFP (60 NM). A route that starts
  mid-procedure may match with the last two SID fixes only. The procedure
  sequence, RF arcs and resolved coordinates are merged at the first common fix;
  `cifp_procedure_route=0` disables it. Runway thresholds are not in CIFP, and
  runway transitions are still separate CIFP blocks, so the very first
  departure leg may start at the first resolved fix.
- **RNAV1 direct bank**: `lnav_bank_direct=1` (default) writes an absolute FD
  roll target from track error + bank feed-forward (plus the cross-track term
  when `lnav_xtk_control_enable=1`), capped at 25°, bar slewed at 3°/s
  (`lnav_bank_rate_deg_s`), with a 0.5° / 0.02 NM deadband, 0.08 s low-pass and
  0.5 track-rate damping. The aircraft's own roll rate is the real limit: the
  FF757 AP rolls at about 0.2 °/s per degree of bar-to-bank gap, which is why the
  turn law caps the bar's lead at 8°.
  Fly-by arcs publish a bank feed-forward that is rejected when its sign
  opposes the current target-course error. RF arcs instead use the dedicated
  RF law above, whose feed-forward and radial loop are never disabled by that
  generic gate. Menu **LNAV bank direct (RNAV1)** toggles direct bank.
- **VNAV path**: required vertical speed from constraints or the vertical path;
  path re-capture uses `ROD_cmd = ROD_path + (h_actual − h_path) / τ` with
  `τ = 1.5 min` by default (`vnav_path_tau_min`).  With `vnav_des_takeover=1` (default since 1.2.63) the descent follows this
  build's continuous profile and the plugin owns pitch for the whole descent:
  `pitch = gamma_req + alpha + KP × VS error / (1.767 × GS) + integral`,
  where alpha is the measured AoA (1.5 s low-pass and 0.5°/s slew; a sample
  below the frozen bias is held and decays toward it) plus a VS-error integral.
  The profile end is the lowest published altitude in the route (the runway or
  approach end), so missed-approach constraints no longer lift the descent;
  `(500)/(520)` 50,000 ft pseudo-fixes are filtered.  The profile slope
  follows **live ground speed** between **2.8° and 3.2°**
  (`3.0 + (GS − 300 kt) × 0.004`, 15 s low-pass); before TOD a −500 / −200 ft
  hysteresis holds cruise altitude; the MCP floor survives rescan frames and
  counts the aircraft as "at the MCP" down to 150 ft below it.  VNAV SPD passes
  through.  CDU altitude qualifiers use a ±200 ft boundary: `A` means "never
  above the limit +200 ft", `B` means "never below the limit −200 ft"; a
  satisfied boundary is skipped, otherwise the displayed altitude is the target.

- **VNAV speed limits**: 250 KT below 10000 ft and a 1 NM per 10 KT decel lead
  (`vnav_speed_limits_enabled` turns it off); the automatic 250 KT target arms
  only inside the deceleration window, not tens of miles early at cruise.
- **RNP/ANP monitoring**: RNP by phase (2.0 enroute / 1.0 terminal / 0.3 final);
  ANP is measured against the **path being flown** (radial error to the planned
  circle on an arc, the outbound cross-track after it); sustained exceedance shows
  `NAV UNABLE RNP` and logs it (monitoring only).
- **Route source**: private FF757 `rteData` first; otherwise the CDU LEGS page
  (right CDU preferred) is scanned for idents, altitudes, speeds and distances,
  then the page is restored.
- **Performance**: the nav index is prebuilt at plugin start (FF757
  Waypoints/Navaids/Airports plus X-Plane `earth_fix.dat`, about 700k entries
  and 11 MB per instance; CDU and CIFP each hold one, about 1.3 s total), with
  binary-search lookups and no disk scans in the flight loop.
- **Observable and optional**: the status window shows modes, source, XTK,
  target course, RF progress, RNP/ANP, the navdata AIRAC cycle and the short
  version; every layer can be disabled from the menu, config or datarefs.

### How it works

```
FF757 avionics (read only)                 Standard X-Plane (write only)
┌────────────────────────────────┐         ┌─────────────────────────────────┐
│ route arrays (rteData/...)     │         │ nav_steer_deg_mag               │
│ or CDU LEGS page (fallback)    │  ────►  │ override_nav_heading (RF)       │
│ AirnavDtk / AirnavDis / ...     │         │ flight_director_pitch / roll    │
│ 757Avionics/ap/* modes         │         │ override_flightdir_ptch/roll    │
│ FD pitch / roll (cockpit2)     │         │                                 │
└────────────────────────────────┘         └─────────────────────────────────┘
                 ▲                                        │
                 │                                        ▼
          ┌──────┴──────────────────────────────────────────────────┐
          │  757 LNAV/VNAV Plus (this plugin, separate XPLM DLL)   │
          │  - route parser + CDU/navdata resolution               │
          │  - RF arc geometry from X-Plane CIFP                  │
          │  - course capture, turn anticipation, RF tracking      │
          │  - VNAV path VS error + acceleration damping           │
          │  - RNP/ANP monitoring, rate limits, mode gating        │
          └─────────────────────────────────────────────────────────┘
```

| Layer | Reads | Writes | Effect |
| --- | --- | --- | --- |
| **Route** | private FF757 route arrays when exposed; otherwise the CDU LEGS page via public CDU display datarefs | CDU page keys only while scanning, then restores the page | Waypoint coordinates, altitudes, speeds, distances, active/next leg |
| **LNAV** | route geometry, active-leg data, GPS CDI, FD roll, track/heading | default `flight_director_roll` + `override_flightdir_roll=1` (absolute bank, direct-bank mode); fallback `override_nav_heading=1` + `nav_steer_deg_mag` heading | Smoother, turn-anticipating target with bank held through the turn |
| **RF arcs** | X-Plane CIFP `Custom Data/CIFP/<ICAO>.dat` RF rows; coordinates resolved via the nav database | same direct-bank/heading path; dedicated bounded RF bank law and end-of-arc exit bridge | Plugin-flown lead-in and true constant-radius arc; no exit-chord fly-by anticipation; RF legs bypass the ordinary LNAV latch |
| **VNAV** | route constraints, vertical path, FD pitch, MCP altitude | `flight_director_pitch` + `override_flightdir_ptch`; cockpit2 FD pitch only if writable | Damped, rate-limited vertical-path correction; SPD passes through |
| **RNP/ANP** | route geometry | nothing | Status/log monitoring only |

The plugin is a **pass-through** by design: it writes only when the FF757
autopilot is engaged and the corresponding mode is detected. VNAV never
initiates a climb/descent against the MCP altitude and stays inside a ±2.5°
pitch limit. Missing datarefs make that layer idle, leaving the aircraft exactly
as it was.

No aircraft files, SASL scripts, `.secured` modules or FF binaries are read or
modified. The only `757Avionics/*` datarefs written are the CDU page keys used
while a route scan is running.

### Compatibility

- **X-Plane 12** (primary target). XP11.30+ may work (only stable XPLM APIs),
  but XP11 is not tested.
- **FlightFactor 757 v2** (all -200/-300/F variants using `757767Avionics`).
  The 767 shares the avionics and is detected too; it is not the primary target.
- The current release (`757LVNAVPlus-win-1.3.0.zip`) is **Windows
  x64**. macOS/Linux can be built from source.

The FF757 private route datarefs are **undocumented**. They are read
best-effort and validated against the standard GPS CDI. If a build does not
expose the private route tree (the FF757 v2 build tested here does not), the
plugin reads the CDU **LEGS page** instead: it captures displayed waypoint
idents, altitudes, speeds and leg distances, resolves coordinates from the
FF757 navdata, and restores the CDU page it started from. If even the CDU
display is unavailable, LNAV falls back to the GPS CDI and remains usable.

A route scan needs one of the two CDUs to show a LEGS page when scanning starts.
The right CDU is preferred so the captain's CDU stays free. While scanning, the
plugin briefly pages through the LEGS pages and returns the CDU to the page it
found. By default the scanner triggers on **visible page content changes**; the
same content is never rescanned until it changes, and there is no periodic
timer by default. A MOD page is scanned once when its content changes, but the
previous ACT cache is kept; the EXEC (`ACT RTE`) content then replaces it.

The active waypoint is synchronised from `AirnavDis` + `AirnavBrg` every 0.5 s;
CDU LEGS page 1 line 1 is authoritative in both directions; the geometric
fallback advances only when the aircraft is genuinely past a fix along the
outbound leg; the active fix is held when the FMS sequences its TO waypoint early
at a turn start; a rescan can only move the active index forward, never back to a
fix already flown. Every scan writes `CDU scan begin` / `CDU scan done` to
`Output/757LVNAVPlus.log`.

### Installation

1. **Close X-Plane completely.**
2. Unzip the release (its root is already `757LVNAVPlus/`) and copy the whole
   folder into your 757 aircraft folder's `plugins/`:

   ```
   X-Plane 12/Aircraft/<your Boeing 757 folder>/plugins/757LVNAVPlus/
   ```

   Final layout:

   ```
   Boeing757-Full/
     plugins/
       757LVNAVPlus/
         64/
           win.xpl   (or mac.xpl / lin.xpl)
         docs/
         licenses/
         README.md
         RELEASE_NOTES.md
         CHANGELOG.md
         LICENSE
         NOTICE.md
         THIRD_PARTY_NOTICES.md
   ```

   Do not add an extra nested folder with the same name - the `.xpl` must be
   directly inside `757LVNAVPlus/64/`. If a stray `64/win.xpl` sits directly
   under `plugins/`, delete it.

3. Start X-Plane, load the FF757, and check `Log.txt` for:

   ```
   [757LVNAV+] 757 LNAV/VNAV Plus v1.3.0 starting
   [757LVNAV+] FF avionics datarefs: found
   ```

   To check that the plugin started, search for `757LVNAV+]` only (do not match
   the whole version string, it carries several build tags).

   X-Plane may show an unsigned-plugin warning; allow this plugin in the
   security settings if you block unsigned plugins.

4. Open **Plugins → 757 LNAV/VNAV Plus** and enable the layers you want.

The plugin creates:

```
X-Plane 12/Output/preferences/757LVNAVPlus.cfg
X-Plane 12/Output/757LVNAVPlus.log
```

Delete the config file to restore defaults.

### First flight

1. Load a route in the FF757 FMS and leave one CDU on a LEGS page (right CDU
   preferred) so the plugin can scan it.
2. Engage LNAV/VNAV normally and open the status window.
3. On a normal leg `src=ROUTE`, usually with the note
   `direct bank ±xx.x (RNAV1)`; on an RF leg `src=RF ARC` with
   `RFarc=..%`. If direct bank is unavailable/disabled the note falls back to
   heading-direct wording. The route block also shows
   `CIFP: <SID> <transition>, n/n fixes, n RF`.
4. Use **Rescan CDU route** after changing the route while running.
5. If your build reports different raw mode values, adjust
   `lnav_roll_mode`, `vnav_pitch_mode_a/b/c` or `ap_cmd_mode` and reload.

### Reading the status window

| Line | Meaning |
| --- | --- |
| `AP : mode / roll / pitch / vnavPhase` | Raw FF757 autopilot mode values |
| `LNAV : ACTIVE src=ROUTE / RF ARC / ROUTE HOLD / GPS CDI` | LNAV state and path source |
| `CIFP: <SID> <transition>, n/n fixes, n RF` | Active CIFP departure overlay, resolved fixes and RF count; `no CIFP departure match` when none |
| `base / target / corr` | Base course, commanded course, roll correction |
| `turn=..% / RFarc=..%` | Turn progress / RF arc progress |
| `BankD=1` (Config line) | Direct-bank switch: `1` = absolute FD roll target, `0` = heading-direct/fallback |
| `active #n -> next #n` | Active and next waypoint indices |
| `RNP=.. ANP(trk)=.. OK / NAV UNABLE RNP` | RNP requirement vs track-keeping estimate (`ANP(trk)` is a proxy, not the FMS GPS/IRS ANP) |
| `VNAV : PTH ACTIVE / SPD STBY` | FF757 VNAV submode; `ACTIVE` = correcting, `STBY` = recognised but hands off |
| `reqVS / vs / corr` | Required VS, actual VS, pitch correction |
| `Notes` | Direct-bank / heading-direct, RF lead-in/arc, pitch priority, read-only datarefs, holds |

### Default behaviour

- **LNAV** enabled: course tracking, turn anticipation and RF arcs.
- **VNAV** enabled: small vertical-path correction plus FD pitch smoothing.
- **VNAV smoothing** enabled: filters the FD pitch baseline when no path exists.
- **Direct bank** enabled (`lnav_bank_direct=1`): absolute FD roll target,
  25° cap, 3°/s bar slew, 0.08 s low-pass, 0.5 track-rate damping. Falls back to
  heading-direct when FD roll is not writable. `lnav_heading_direct=0` hands
  straight legs back to the FF757 and keeps the override RF-only;
  `lnav_rf_nav_override=0` uses the ±4° FD-roll path on RF;
  `lnav_rf_enabled=0` passes RF legs through.
- **CIFP departure overlay** enabled (`cifp_procedure_route=1`); an unmatched
  route stays on the original FMS route.
- Idle on the ground, with AP off, when the mode is not detected, or when
  route/CDI data is invalid.

### Safety limits (defaults)

| Limit | Default |
| --- | --- |
| LNAV lateral accuracy | **0.03 NM or better** on straight legs in flight test; 0.2-0.3 NM in and just after a turn (see Limitations) |
| Straight-leg CDI convergence | 20 deg/NM x CDI deviation, cap 8 deg (30 deg intercept / 45 deg direct cap apply only with `lnav_xtk_control_enable=1`) |
| LNAV course error clamp | 60° |
| LNAV turn law (fly-by) | FD-led (`lnav_turn_mode=1`), planned bank 22°, 12 s lead, roll-out on the turn remaining (starts inside 8° of the outbound course) |
| Mid-arc tangent error gain | Entry 0.5 (`lnav_turn_fd_k_track_entry`), blending by 44% to the main gain (live `lnav_turn_fd_k_track` 1.6, default 2.5); heading damping only |
| Tight-corner lead bank | Radius < 1.8 NM and turn at least 75° capped at 12° (`lnav_turn_fd_tight_lead_bank_deg`) |
| Rudder arc assist | `rudder_coord_arc_k` 0.25 trim/NM, cap 0.08; faded with the arc weight, 0.05 NM dead band |
| RUD coordination trim | Cap `rudder_coord_max=0.25` (unchanged), slew 0.4/s; `k_bank/k_beta/k_roll=0.0096/0.048/0.0192` (1.6x); steep 25-26° turns can reach 0.25, a 10° bank asks about 0.096 |
| FD bar lead over the wings | ≤ 8° (`lnav_turn_fd_max_lead_deg`, 0 = off) |
| Shallow-corner bank scale | `clamp(Δ/25°, 0.15, 1.0)` × planned bank |
| Corner hold across a sequence | until 2° off the outbound course; distance guard `max(3 NM, 2.5 × radius)` |
| LNAV fly-by arc guidance (ordinary fly-by only with `lnav_turn_mode=0`; RF has its own law) | tangent at the current radial + radial-error correction, clamp ±30°, look-ahead 1 NM |
| LNAV leg-change bank freeze | 0.2 s |
| LNAV bank for turn anticipation | 22° (`lnav_turn_bank_deg`, all speeds) |
| RF roll-out lead | `omega × bank / effective roll rate`, at most 45% of the arc; a same-direction next RF arc keeps the bank |
| RF track trim / reverse-bank cap | ±10° inside and outside; inside gain blends to `kTrack` by 0.15 NM; total reverse bank ≤ 8° |
| RF radial loop | active inside and outside, 8/8/6 (`lnav_bank_arc_radial_*`), rate clamp ±2 NM/s; cannot reverse the turn by itself |
| RF radial look-ahead | **0.8 NM** (`lnav_rf_radial_lookahead_nm`, clamp 0.05-2.0); 0.05 / 0.07 / 0.15 NM error -> ~3.6 deg / 5.0 deg / 10.6 deg target rotation |
| RF entry pre-roll | `lnav_rf_roll_lead_sec=8` s of arc; linear `rfp` weight; FD lead law with ≤6° same-sign intercept and ≤8° bar lead |
| RF exit bridge | same physical arc (exit + radius + successor) holds ±10° until sequencing; chained same-direction arcs follow the live tangent |
| Direct-bank limit | 25° |
| Direct-bank slew | 3°/s (`lnav_bank_rate_deg_s`) |
| Direct-bank filter / deadband | 0.08 s; 0.5° / 0.02 NM |
| Direct-bank track-rate damping | 0.5° per °/s, max 6° |
| VNAV pitch correction | ±2.5° |
| VNAV pitch rate | 3°/s |
| VNAV required VS | ±4000 fpm |
| VNAV smoothing time constant | 0.12 s |
| VNAV hard speed limit | 250 KT below 10000 ft |
| VNAV decel lead | 1 NM per 10 KT |

All configurable - see [`docs/CONFIG.md`](docs/CONFIG.md); operator guide in
[`docs/USAGE.md`](docs/USAGE.md).

### Menu, commands and datarefs

Menu items:

- Enable plugin
- LNAV enhancement
- VNAV enhancement
- VNAV smoothing
- LNAV FD roll (experimental)
- CIFP departure route
- LNAV bank direct (RNAV1)
- Rescan CDU route
- Show status window
- Reload config
- Reset defaults
- Dump diagnostics
- About

Commands (bindable in X-Plane):

| Command | Action |
| --- | --- |
| `757lvnv/toggle` | Toggle the whole plugin |
| `757lvnv/toggle_lnav` | Toggle LNAV enhancement |
| `757lvnv/toggle_vnav` | Toggle VNAV enhancement |
| `757lvnv/toggle_fd_roll` | Toggle the experimental LNAV FD-roll bridge |
| `757lvnv/toggle_cdi_source` | Toggle the LNAV source between route and GPS CDI |
| `757lvnv/status_window` | Show/hide the status window |
| `757lvnv/dump` | Write a dataref diagnostic dump to `Output/757LVNAVPlus.log` |

Published datarefs (prefix `757lvnv/`):

| Dataref | Type | Notes |
| --- | --- | --- |
| `enabled` | int RW | Master switch |
| `lnav_enabled` | int RW | LNAV layer |
| `vnav_enabled` | int RW | VNAV layer |
| `status` | int R | 0 disabled, 1 idle, 2 active, 3 not FF757 |
| `lnav_active` | int R | LNAV writing |
| `vnav_active` | int R | VNAV writing |
| `route_valid` | int R | Route model validated |
| `route_source` | int R | 0 none, 1 private `rteData`, 2 CDU LEGS page |
| `route_legs`, `route_wpts` | int R | Route size |
| `active_wpt`, `active_leg`, `next_leg` | int R | Active indices |
| `route/first_lat`, `route/first_lon` | float R | First positioned waypoint of the route (0 when the route is invalid) |
| `route/last_lat`, `route/last_lon` | float R | Last positioned waypoint of the route (0 when the route is invalid) |
| `ap_mode`, `roll_mode`, `pitch_mode`, `vnav_phase` | int R | Raw FF757 values |
| `ap_engaged`, `lnav_override` | int R | Detected state (`lnav_override` includes an RF override held by the plugin) |
| `xtk_nm`, `distance_nm` | float R | Cross-track / distance |
| `base_course_deg`, `desired_course_deg` | float R | Course target |
| `lnav_correction_deg` | float R | LNAV correction |
| `target_alt_ft`, `required_vs_fpm`, `vs_error_fpm` | float R | VNAV path |
| `vnav_correction_deg` | float R | VNAV correction |
| `cdi_xtk_nm` | float R | Raw CDI cross-track |

Useful for DataRefTool, hardware bindings or a custom UI.

### Troubleshooting

- **Menu entry missing**: current release is Windows x64 only; make sure the
  plugin is in the *currently loaded* aircraft's
  `plugins/757LVNAVPlus/64/win.xpl`, that X-Plane was restarted after copying,
  and that it is not disabled in Plugin Admin. Search `Log.txt` for
  `757LVNAVPlus` / `dlerror` / `Failed to load`.
- **`written=1` but no effect**: flight loops run in load order. Rename the folder
  to `zzz_757LVNAVPlus` and restart so the callback runs after the FF757's own
  write.
- **CDU not scanned**: one CDU must be on a LEGS page; use **Rescan CDU route**
  after loading the route.
- **RF override note**: the model clearing `override_nav_heading` every frame is
  normal; the plugin re-asserts it. Set `lnav_rf_nav_override=0` for the ±4°
  FD-roll path.
- **Direct bank not following**: check `BankD=1` in the Config line and a
  non-zero `bankCmd` in `LNAV servo`. If FD roll is not writable the plugin
  falls back to heading-direct and says so in the notes; disable direct bank
  from the menu or `lnav_bank_direct=0` if the model fights it.
- **RF heading appears stuck**: check `tb=` and `ff=`. `ff=0` means the
  feed-forward sign opposed the target-course error and was correctly ignored.
  Include the `src=RF ARC` lines in a report if it still does not turn.
- **CIFP not matched**: check the airport is within 60 NM, the CIFP file
  exists, and the status `CIFP:` line. A route starting mid-procedure needs at
  least the last two SID fixes to match.
- **`NAV UNABLE RNP`**: ANP is measured against the path this plugin is flying
  (radial error on an arc), not the FMS GPS/IRS ANP; it monitors only and never
  commands. A brief self-clearing alert can appear when joining the route well
  off-track, or at the leg switch right after a large turn.
- **Straight leg does not return to the centreline / oscillates**: read `cdi=`
  and `corr=` in the `LNAV servo` lines (`corr` should be about 10 x `cdi`).
  Check `lnav_cdi_converge_enable=1` first; if convergence is too slow raise
  `lnav_cdi_converge_gain_deg_per_nm` to 15; if it oscillates set it to 5, or
  set `lnav_cdi_converge_enable=0` for pure heading hold.
- **Turn reverses direction mid-arc**: include the 30 log lines before and after
  the event (`CDU active` and `route:` lines included); `arc`, `rerr` and
  `bankCmd` are the fields to look at. On an arc `base` must stay on the old leg
  until the arc is finished and `note` ends with `(leg latch)`.
- **Turn overshoots / rolls out late**: check `rerr` stays within ±0.3 NM and the
  `fd`-to-`bank` gap stays within 8°. Roll out later with
  `lnav_turn_fd_roll_out_err_deg` +2 (to 10-12); start the turn later with
  `lnav_turn_fd_roll_in_lead_sec=8`. For a steady bias inside or outside the
  arc, check `rudder_coord_arc_k` sits in 0.2-0.4.
- **Full bank for a tiny correction**: make sure the version string contains
  `fdlead`; with a small `tot` (<10°) the bank must scale down with the turn angle.
  Include the log lines if it still asks for 22°.

### Build from source

Requirements: CMake 3.20+, a C++17 compiler, and the
[X-Plane SDK](https://github.com/X-Plane/xpsdk) (fetched automatically when
`XPLANE_SDK_DIR` is not set).

```bash
cmake -S . -B build -DXPLANE_SDK_DIR=/path/to/xpsdk -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The binary is written to `build/dist/64/`: `win.xpl`, `mac.xpl` or `lin.xpl`.
Copy it into `plugins/757LVNAVPlus/64/`.

Local Zig build:

```powershell
zig c++ -std=c++17 -O2 -shared -DIBM=1 -DXPLM200=1 -DXPLM210=1 -DXPLM300=1 `
  -DXPLM301=1 -DXPLM303=1 -I xpsdk/CHeaders/XPLM -I xpsdk/CHeaders/Widgets `
  -I src src/plugin.cpp src/config.cpp src/route_reader.cpp src/guidance.cpp `
  src/cdu_parser.cpp src/cdu_reader.cpp src/nav_database.cpp src/cifp_parser.cpp `
  src/procedure_parser.cpp src/procedure_route.cpp src/bank_controller.cpp `
  xpsdk/Libraries/Win/XPLM_64.lib -o win.xpl
```

### Why no SASL changes

SASL is the encrypted scripting environment used by the aircraft. Modifying it
would be fragile, license-sensitive, and would break on every FF757 update.
This plugin is deliberately **out-of-process with respect to the aircraft**:

- it is a normal XPLM plugin in `plugins/757LVNAVPlus/64/`;
- it never loads, decrypts, replaces or patches `.secured` files;
- it uses only public X-Plane datarefs and the FF757 datarefs the avionics
  plugin already publishes;
- it can be removed by deleting one folder.

It cannot add new FMS pages or change the FF757 CDU. It improves the guidance
the existing FF757 autopilot already consumes.

### Limitations and disclaimer

- **Experimental.** Compiled and unit-tested (ctest 17/17, 1030 host checks); the LNAV lateral
  guidance has been flight-tested on one machine and four routes, not in every
  FF757 variant. Fly with a safety pilot or in a disposable session first.
- **LNAV lateral accuracy.** The straight-leg steady cross-track offset is now
  **0.03 NM or better** (0.01-0.03 measured), with 0.2-0.3 NM during and just
  after a turn. The CDI convergence law (20 deg/NM, 8 deg cap, e-fold 2.9 NM)
  no longer stops at 0.05 NM (`lnav_cdi_converge_min_nm=0.008`), and the straight-leg deadband
  no longer levels the wings while a convergence bias is commanded;
  `lnav_xtk_control_enable` stays 0, so there is still no direct xtk term.
  Limitation: the closure runs on the FMS `cdi`, so a leg where it reads silent
  (0 while the aircraft is actually off) closes more slowly. Tested on one
  machine and four routes.
- Other known residuals: at high speed with a headwind the bank of a large turn
  sits at the 25° cap (the plan radius comes from groundspeed, so this is
  command saturation, not a tracking failure); brief self-clearing
  `NAV UNABLE RNP` alerts. See [`RELEASE_NOTES.md`](RELEASE_NOTES.md).
- FF757 route datarefs are undocumented; CDI validation is the guardrail. If
  the private tree is missing, the CDU LEGS page is read instead (the scanner
  briefly pages the CDU and restores it).
- RF arcs depend on the X-Plane CIFP database. If the CIFP file has no RF row,
  the leg is flown as a normal straight leg. CIFP has no runway-threshold
  coordinates, and runway transitions/common legs are separate CIFP blocks, so
  the first departure leg may begin at the first resolved fix.
- CIFP SID detection is ident-based: parallel-runway procedures with a long
  shared prefix can tie, and the status `CIFP:` line shows the procedure that
  was actually selected. The CIFP cycle can also differ from the FF757 navdata;
  cross-check the FMS route before use.
- VNAV effectiveness depends on the FF757 using the legacy FD pitch path. If
  `written=0`, VNAV is not reaching the servo layer; use LNAV or report dataref
  values.
- If the private route altitude/`vtk` data is unavailable, VNAV remains active
  as an FD-pitch smoothing layer (`src=FD SMOOTH`, correction 0).
- Not affiliated with FlightFactor, StepToSky, Laminar Research or Boeing.
  Boeing 757/767 names are trademarks of their respective owners.
- Use at your own risk. This is a flight-simulation enhancement, not a
  certified navigation or autopilot system.

### License

MIT, copyright **JACKGONG**. See [`LICENSE`](LICENSE).

This plugin may be redistributed freely - original or modified, including
commercial redistribution - but the author name **JACKGONG** must stay credited
in the documentation, about box, or credits, and may not be removed or replaced.
The startup line in `Output/757LVNAVPlus.log` records this notice on every run.
The full bilingual statement is in [`NOTICE.md`](NOTICE.md). Third-party build
dependencies and notices are listed in
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

### Credits

- **JACKGONG** — author and maintainer of 757 LNAV/VNAV Plus.
- FlightFactor / StepToSky for the 757/767 Professional series.
- Laminar Research for the X-Plane SDK.
- The FF757 community for dataref observations and flight-testing feedback.

If you test this plugin, please include the status-window contents and the
`[757LVNAV+]` lines from `Log.txt` in your report. That is the fastest way to
make mode detection and gain defaults better for everyone.
