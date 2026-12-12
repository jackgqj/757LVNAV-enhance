# 757 LNAV/VNAV Plus — Release Notes

**Version:** `1.2.91-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead+leadhold+arcrudder+leadintercept+rolloutremain+arcdone+alphaaoa+vsint+vnavpseudo+shallowlead+vnavrwy+ktrackseg+navcycle+navpreload+shorttitle+alphafilter+tightleadbank`  
**Release date:** 2026-12-11  
**Platform:** Windows x64 (`64/win.xpl`)  
**Package:** `757LVNAVPlus-win-1.2.91.zip`  
**win.xpl SHA256:** `A9BA445F6C8CFF9135286E174FC3E620E20615A511868504444B0E0CF9B816FF`  
**zip SHA256:** computed after packaging (see the release announcement / HANDOFF)

> **建议勾选 Pre-release。** 这仍是实验分支：LNAV 转弯、VNAV 剖面的参数都可
> 在 cfg 里单独关闭或调整。

> **使用前必做 / BEFORE FIRST USE**
>
> 必须把至少一部 CDU 停在 **LEGS** 页面（优先右 CDU），否则插件无法扫描航路，
> LNAV 增强不会生效。
>
> **使用 FMS `DIR`（直飞）前，必须把 LNAV 数据源切换为 `GPS CDI` 并保持到下一个航点；本插件不自动检测 DIR。**

---

## 中文

### 本版重点

本版把 1.2.79 之后的一组实飞修复合并为一个发布包，重点在 VNAV 剖面、
迎角前馈和导航数据加载；LNAV 的转弯律只做了浅弯提前量和分段增益两处收敛，
没有改动 RF 弧分支、`FlybyArcDesiredTrueDeg` 和中段坡度律本体。

### VNAV

- **剖面从跑道/进近终点反推**（`+vnavrwy`）：`BuildVnavProfile` 不再把航线
  最后一个高度约束当终点，而是取最低的已发布高度（同值取最后一个）。ZSNJ
  航线里 `FF06 1810 -> ZSNJ06 9700 -> NJ411 3940 -> ... -> NJ116 5910`
  的复飞段不再把下降剖面抬高约 4,000 ft（旧版 FL200 的 `path` 为 41,398 ft，
  一直 `ROUTE HOLD`）。
- **迎角前馈 + VS 积分**（`+alphaaoa+vsint`）：`θ = γ_req + α`，α 用实测值、
  bias 兜底；叠加 VS 误差积分，消除纯 P 的 500–650 fpm 静差。新 cfg 键
  `vnav_takeover_alpha_ff`、`vnav_takeover_ki`、`vnav_takeover_i_max_deg`。
- **α 前馈滤波**（`+alphafilter`）：实测 α 掉点/恢复时（实飞 6.49 ↔ 2.52）
  不再让 `θ` 产生 3–4° 的方波。α 先经 1.5 s 低通，再以 0.5°/s 斜率限幅；
  低于 bias 的样本保持最后有效值并缓慢向 bias 衰减。`VNAV TAKEOVER` 日志的
  `a=` 是滤波后的有效 α，可直接看斜率。
- **伪点过滤**（`+vnavpseudo`）：`(500)/(520)` 等 50,000 ft 哨兵不再被当作
  高度约束。

### LNAV

- **浅弯提前量封顶**（`+shallowlead`）：`Δ ≤ 45°` 的弯把名义滚入提前量封顶
  到计划切线距离，避免 30° 小弯在切点前就转出 14°。新 cfg 键
  `lnav_turn_shallow_lead_factor`（默认 1.0，0 关闭）。
- **中段 kTrack 分段**（`+ktrackseg`）：弧前 22% 用 0.5、22%–44% 平滑过渡到
  主增益，之后用主增益；修掉 NJ112 90° 弯“先右、再左卸、再右”的 S 形。
  实机 `lnav_turn_fd_k_track=1.4`，新键 `lnav_turn_fd_k_track_entry=0.5`。
- **小半径 lead 坡度上限**（`+tightleadbank`）：计划半径 < 1.8 NM 且转弯
  ≥ 75° 时，lead 窗口的坡度上限为 12°（`lnav_turn_fd_tight_lead_bank_deg`）。
  NJ112 1.5 NM/90.2° 弯原来进弧前已转 24°，中段再把坡度压到 6.5°；现在
  进弧前约 12–13°，中段回到 22°，弧更圆。高速大半径 90° 弯和 RF 不变。
- **弧完成释放**（`+arcdone`）：`TurnHoldStillNeeded` 在弧完成后返回 false，
  不再把已飞完的弯重新闩住。
- 其余保留：lead intercept、roll-out 剩余转角、方向舵贴弧辅助；
  RF 弧分支与中段律本体未改。

### 显示与加载

- **导航数据周期**（`+navcycle`）：状态窗显示
  `NAVDATA : AIRAC 2612 26/NOV/2026 - 23/DEC/2026 [FF757 STSFF]`，启动日志
  同步记录；优先读 `Custom Data/STSFF/navdata/cycle_info.txt`。
- **导航索引预建**（`+navpreload`）：Waypoints/Navaids/Airports/earth_fix
  在插件启动时一次建索引，扫航点不再在主线程读 9–15 MB 文件。实测首次航线
  解析从 793 ms 降到 0.19 ms（启动期约 1.3 s，两个 NavDatabase 各一份）。
- **短标题**（`+shorttitle`）：状态窗首行只显示 `757 LNAV/VNAV Plus v1.2.90`；
  完整实验串仍在启动日志和 About 里。

### 验证

- 935 项单元测试 0 失败（683 / 48 / 37 / 25 / 27 / 12 / 58 / 45），
  `ctest` 8/8。
- 关键回退证明：去掉剖面终点截断、去掉 earth_fix 索引、改回生 α 前馈，
  都会精确触发对应的失败用例。

### 已知问题

- **VNAV 交权台阶**：`VNAV TAKEOVER → ROUTE/MCP → VNAV mode not detected`
  切换时仍可能有 1–4° 的俯仰台阶（本次只修了 α 方波，未做无扰交权）。
- **浅弯视觉**：30° 左右的弯切点前仍会略微内切；可把
  `lnav_turn_shallow_lead_factor` 调到 0.8–0.9，或把
  `lnav_turn_fd_k_track_entry` 降到 0.3–0.4。
- **A/B 语义**：VNAV 仍沿用 A=ceiling / B=floor 的 1.2.79 语义；跑道终点已
  修正，后续再对照 FMS 路径评估是否改成 A=floor。
- 转弯、VNAV 参数都是实验值，按自己的机模/手感在 cfg 里微调。

### 主要新增 cfg 键

| 键 | 默认/实机 | 说明 |
| --- | --- | --- |
| `lnav_turn_shallow_lead_factor` | 1.0 | 浅弯提前量封顶倍数，0 关闭 |
| `lnav_turn_fd_k_track` | 1.4（实机） | 中段主增益；默认 2.5 |
| `lnav_turn_fd_k_track_entry` | 0.5 | 弧前 22% 的入口增益 |
| `lnav_turn_fd_tight_radius_nm` | 1.8 | 小半径弯判定半径；0 关闭 |
| `lnav_turn_fd_tight_lead_bank_deg` | 12 | 小半径大转角弯的 lead 坡度上限 |
| `vnav_takeover_alpha_ff` | 1 | 使用实测 α；0 回到 bias |
| `vnav_takeover_ki` | 4e-5 | VS 误差积分增益 |
| `vnav_takeover_i_max_deg` | 2.0 | 积分限幅（度） |

完整键表见 `docs/CONFIG.md`。

---

## English (summary)

This release merges the post-1.2.79 fixes into one Windows x64 package:

- VNAV profile anchored on the runway/approach end (excludes the missed
  approach), measured-alpha feed-forward with a VS integral, pseudo-fix
  filtering, and a 1.5 s / 0.5 deg-per-second filter on alpha so an AoA
  dataref dropout cannot step the pitch command by 3-4 degrees.
- LNAV shallow-corner lead cap and segmented mid-arc kTrack (0.5 at entry,
  blending to 1.4); the RF arc law and the mid-arc bank function itself are
  unchanged.
- Status window shows the navdata AIRAC cycle; nav indexes are preloaded at
  plugin start; the status heading is the short numeric version.

935 unit checks, 0 failures; `ctest` 8/8.

Known: the VNAV authority handoff (`TAKEOVER -> ROUTE/MCP -> not detected`)
can still step pitch; this build only fixes the alpha square wave.

**Before first use:** leave at least one CDU on the LEGS page; switch the
LNAV source to `GPS CDI` before using FMS `DIR`.
