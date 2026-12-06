# 757 LNAV/VNAV Plus — Release 1.2.79

**Version:** `1.2.79-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead+leadhold+arcrudder+leadintercept+rolloutremain`  
**Release date:** 2026-12-06  
**Platform:** Windows x64 (`64/win.xpl`)  
**Package:** `757LVNAVPlus-win-1.2.79.zip` (1,075,603 B, 16 entries)  
**win.xpl SHA256:** `794FE93375C0C2B73FCE3EF21FCB9F072C379A198E0E8E7B08975F196892BEEC`  
**zip SHA256:** `A6E059EA1AC18B80A4A3B47D8C4C68DA7F653AC53DB58CAA9220783E68BE6CD1`

> **建议勾选 Pre-release。** 转弯律还在收敛：改出时机已经对，切点附近仍有坡度抖动
> （见「已知问题」）。所有参数都能在 cfg 里单独关闭或调整。

> **使用前必做 / BEFORE FIRST USE**
>
> 必须把至少一部 CDU 停在 **LEGS** 页面（优先右 CDU），否则插件无法扫描航路，
> LNAV 增强不会生效。
>
> **使用 FMS `DIR`（直飞）前，必须把 LNAV 数据源切换为 `GPS CDI` 并保持到下一个航点；本插件不自动检测 DIR。**

---

## 中文

### 本版改了什么

本版只动转弯的**改出时机**：机翼不再在弯还没转完的时候平掉。

实飞日志（ZSHC，NINAS 159.0 → 68.7，90.3° 左弯）：改出标志在弧 62.3/90.3 就亮，
**还剩 24.8° 没转**（航迹 93.5，出航向 68.7）；到弧 83.9 时权重已经归零、坡度 −3.4°、
航迹 77.9，**差出航向 9.2°**，最后 9° 只能靠直航段律补。同一班前面的 75° 弯也是同一种短少。

原因是改出窗按「计划转弯率 ÷ FD 杆速率 + 5 s 尾巴」折算，前提是**机翼卸坡和 FD 杆一样快**。
FF757 实测卸坡只有 1.0–1.2 °/s，约为杆速率的一半，于是窗口在还剩四分之一弯的时候就打开了。

**改法**：改出权重改由**剩余转角**驱动。

- 离出航向还差 `lnav_turn_fd_roll_out_err_deg`（默认 8°）以外时，前馈权重保持 **1.00**，机翼继续压着弯；
- 进入 8° 内才按比例卸坡；落在弧后方的飞机权重仍是 1（继续满坡度追）；
- 参考航向仍在该点切到出航向，但跳变只有这 8°，不是旧窗口那种 20°+ 的跳。

这套形状对任何卸坡速率的自动驾驶都成立：卸坡快的机模只是更晚开始卸，不需要为它单独调窗口。

### 转弯律现在怎么工作

| 环节 | 行为 |
| --- | --- |
| 起转 | 切点前 12 s 前馈淡入（`lnav_turn_fd_roll_in_lead_sec`）；滚转慢的机模按 \|弧坡度\|/有效滚转率自动加 `lnav_turn_fd_roll_in_lag_sec`（3 s），切点前 3 s 权重到 1 |
| 弧中 | 坡度 = 弧坡度前馈 + 切点误差阻尼（2.5 °坡度/°误差，`lnav_turn_fd_k_track`）+ 径向误差修正；**FD 杆领先机翼 ≤ 8°**（`lnav_turn_fd_max_lead_deg`） |
| 改出 | 离出航向 8° 内按剩余转角比例卸坡（`lnav_turn_fd_roll_out_err_deg`），servo 行 `rt=` 显示剩余转角 |
| 计划坡度 | 22°（`lnav_turn_bank_deg`，全速域），半径按地速算，弧与两段相切；浅弯按 `Δ/25°` 缩放，下限 15% |
| 切腿 | FMS 在弧上切腿时守住正在飞的角，直到机翼对出站航向 2° 内 |
| 方向舵 | 贴弧辅助：`rudder_coord_arc_k` 0.25 trim/NM、限幅 0.08，随弧权重淡入淡出、0.05 NM 死区；只加在协调转弯舵偏上，不覆盖 |

飞机实际滚转率是最终约束：FF757 的 AP 约为 **0.2 °/s 每 1° 杆-坡度差**，所以杆的领先量必须限在 8°，
否则杆会先到 25° 限幅、机翼还在慢慢跟。

### 顺带包含的修复

- **短腿**：短于 0.5 NM 的腿不再自己定航向，改用 FMS CDI 的航向重建，离场程序不会反着转。
- **转弯保持按航点识别**：航路重扫删掉已过航点后，正在飞的弯不会再被错锚到别的腿（按 ident 重解析，不按裸索引）。
- **合成转弯守卫**：伪造起点漂到飞机后方时不再翻向，长腿也不会把保持中的转弯翻成反方向。
- **跨航迹安全网锁存**：偏差超过 1 NM 时用自算几何拦截，**锁存到 0.1 NM** 才释放（在 1 NM 处释放会让目标航向跳 12–30°）；转弯期间自动让路。

### 调参与开关

| cfg 键 | 默认 | 说明 |
| --- | --- | --- |
| `lnav_turn_mode` | 1 | 1 = FD 主导路径转弯；0 = 旧的前馈律 |
| `lnav_turn_bank_deg` | 22 | 计划坡度，须低于 25° 的直滚限幅 |
| `lnav_turn_fd_roll_in_lead_sec` | 12 | 起转提前量；进弯太早降到 10，太晚加到 14 |
| `lnav_turn_fd_max_lead_deg` | 8 | FD 杆领先机翼的上限，0 = 不限 |
| `lnav_turn_fd_roll_out_err_deg` | 8 | 改出 knee：离出航向多少度开始卸坡，1–30 |
| `lnav_turn_fd_k_track` | 2.5 | 切点误差的坡度增益（只做航向阻尼） |
| `rudder_coord_arc_k` / `_max` | 0.25 / 0.08 | 方向舵贴弧辅助的增益与限幅 |
| `lnav_turn_lead_factor` | 1.0 | 起转提前量的整体倍数 |

`enable_rudder_coord=0` 可整体关闭方向舵协调（含贴弧辅助）。

### 已知问题

- **切点附近的坡度抖动**：四个弯（40.6 / 49.3 / 58.8 / 74.0°）都能看到坡度命令在切点附近
  从 ~22° 掉到 ~0、机翼卸到 ~3°，随后又被拉回 25°（49° 弯：`bankCmd +22 → +15.5 → +1.1 → +25`）。
  原因是提前起转本来就让机头领先切点 4–8°，这个领先被切点误差项放大成「少压十几度坡」。
  改出时机本身已不再被抱怨；抖动还在处理，**不建议在抖动的航段上做 RNP 0.1 以下的运行**。
- **序列重扫**：CDU 重扫、航点重编号或 `NAV UNABLE RNP` 时，转弯区可能中途重启（servo 行 `rt` 跳回大值，
  等于重开一个 12 s 提前量）。属排序层老问题，本版未动。
- **横向精度**：直航段实测 ≤ 0.03 NM（一般 0.01–0.03），转弯与出弯瞬间 0.2–0.3 NM。这是模拟增强层，不是认证导航。

### 安装

1. 把 `64/win.xpl` 放进 `Aircraft/Laminar Research/Boeing757-Full/plugins/757LVNAVPlus/64/`。
2. 启动 X-Plane，确认 `X-Plane 12/Output/preferences/757LVNAVPlus.cfg` 里 `lnav_turn_mode=1`。
3. 把右 CDU 停在 LEGS 页。

日志在 `X-Plane 12/Output/757LVNAVPlus.log`；`LNAV servo` 行是排查转弯的主要依据
（`rt` = 剩余转角，`w` = 前馈权重，`fd` = FD 杆，`bank` = 实际坡度）。

---

## English

### What changed

This release only touches **when the turn is rolled out**: the wings no longer level before the corner is finished.

Flight log (ZSHC, NINAS 159.0 → 68.7, a 90.3° left turn): the roll-out flag came up at arc 62.3/90.3
with **24.8° of turn still to fly** (track 93.5 against an outbound course of 68.7). By arc 83.9 the
weight was zero, the bank was −3.4° and the track was 77.9 — **9.2° short** — and the straight-leg law
had to finish the turn. The 75° turn earlier in the same flight shows the same shortfall.

The fade used to be sized from the planned turn rate and the FD slew rate plus a 5 s tail, i.e. it
assumed the wings unload as fast as the bar. The FF757 unloads at ~1.0–1.2 °/s, about half that rate,
so the fade opened with a quarter of the turn still to fly.

**The fix**: roll-out is driven by the turn still to be flown.

- While the outbound course is further away than `lnav_turn_fd_roll_out_err_deg` (8°), the
  feed-forward weight stays at **1.00** and the wings keep holding the corner;
- inside 8° it falls in proportion to the remainder; an aircraft that lags behind the arc keeps its
  weight at 1 and keeps tracking;
- the reference course still switches to the outbound course at that point, but the jump is only the
  knee (≤ 8°), not the 20°+ step the old window produced while the wings were still rolling.

The shape is independent of the autopilot's unload rate: a faster unload simply rolls out later.

### How the turn law works now

| Phase | Behaviour |
| --- | --- |
| Roll-in | Feed-forward fades in from 12 s before the tangent point (`lnav_turn_fd_roll_in_lead_sec`); a slow-rolling aircraft extends it by \|bank\| / effective roll rate (`lnav_turn_fd_roll_in_lag_sec`, 3 s) so the weight reaches 1 three seconds before the tangent |
| Mid-arc | Bank = arc feed-forward + tangent-error damping (2.5° of bank per degree, `lnav_turn_fd_k_track`) + radial correction; **the FD bar leads the wings by at most 8°** (`lnav_turn_fd_max_lead_deg`) |
| Roll-out | Inside 8° of the outbound course the weight falls with the turn remaining (`lnav_turn_fd_roll_out_err_deg`); servo `rt=` is that remainder in degrees |
| Planned bank | 22° (`lnav_turn_bank_deg`, all speeds), radius from groundspeed, arc tangent to both legs; shallow corners scale by `Δ/25°`, floor 15% |
| Leg change | The corner being flown is held across an FMS leg advance until the wings are within 2° of the outbound course |
| Rudder | Arc-tracking trim: `rudder_coord_arc_k` 0.25 trim/NM, cap 0.08, faded with the arc weight, 0.05 NM dead band; added to the coordinated-turn rudder, never overriding it |

The airframe sets the limit: the FF757 autopilot rolls at roughly **0.2 °/s per 1° of bar-to-bank
difference**, so the bar may only lead the wings by 8° before it pins at the 25° cap.

### Also included

- **Short legs**: legs shorter than 0.5 NM are rebuilt from the FMS CDI course instead of defining
  their own, so departure procedures no longer turn the wrong way.
- **Corner identity**: a route rescan that drops overflown waypoints no longer re-anchors the corner
  being flown to a different leg (re-resolved by ident, not by raw index).
- **Synthetic turns**: a synthetic origin that drifts behind the aircraft no longer flips the turn,
  and a long leg cannot flip the corner being held.
- **Cross-track safety net latch**: beyond 1 NM of cross-track the plugin intercepts on its own
  geometry and **latches to 0.1 NM** before releasing (releasing at 1 NM jumps the target course by
  12–30°); it stands down during turns.

### Tuning

| cfg key | Default | Meaning |
| --- | --- | --- |
| `lnav_turn_mode` | 1 | 1 = FD-led path turn; 0 = feed-forward law |
| `lnav_turn_bank_deg` | 22 | Planned bank, must stay under the 25° direct-bank cap |
| `lnav_turn_fd_roll_in_lead_sec` | 12 | Roll-in lead; 10 turns in later, 14 earlier |
| `lnav_turn_fd_max_lead_deg` | 8 | Bar lead over the wings, 0 = unlimited |
| `lnav_turn_fd_roll_out_err_deg` | 8 | Roll-out knee in degrees, 1–30 |
| `lnav_turn_fd_k_track` | 2.5 | Tangent-error bank gain (heading damping only) |
| `rudder_coord_arc_k` / `_max` | 0.25 / 0.08 | Rudder arc assist gain and cap |
| `lnav_turn_lead_factor` | 1.0 | Overall scale on the roll-in lead |

`enable_rudder_coord=0` disables rudder coordination, including the arc assist.

### Known issues

- **Bank jitter around the tangent point**: all four corners flown (40.6 / 49.3 / 58.8 / 74.0°) show
  the bank command dropping from ~22° to ~0 at the tangent, the wings unloading to ~3°, then the
  command pinning at 25° (49° corner: `bankCmd +22 → +15.5 → +1.1 → +25`). Rolling in early leaves
  the nose 4–8° ahead of the tangent by design, and the tangent-error term turns that lead into
  10–20° less bank. Roll-out timing is no longer the complaint; the jitter is still being worked on,
  so **do not use this build for RNP operations tighter than 0.1 on those legs**.
- **Route rescans**: a CDU rescan, waypoint renumbering or `NAV UNABLE RNP` can restart the turn zone
  mid-corner (servo `rt` jumps back, re-arming a 12 s lead). This is the sequencing layer and is
  untouched here.
- **Lateral accuracy**: 0.03 NM or better on straight legs in flight test, 0.2–0.3 NM in and just
  after a turn. This is a simulation enhancement, not certified navigation.

### Install

1. Copy `64/win.xpl` into `Aircraft/Laminar Research/Boeing757-Full/plugins/757LVNAVPlus/64/`.
2. Start X-Plane and check `lnav_turn_mode=1` in `X-Plane 12/Output/preferences/757LVNAVPlus.cfg`.
3. Leave the right CDU on the LEGS page.

The log is `X-Plane 12/Output/757LVNAVPlus.log`; the `LNAV servo` lines are the primary evidence for
turn behaviour (`rt` = turn remaining, `w` = feed-forward weight, `fd` = FD bar, `bank` = actual bank).
