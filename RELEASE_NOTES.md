# 757 LNAV/VNAV Plus — Release Notes

**Version:** `1.3.0`  
**Release date:** 2026-12-25  
**Platform:** Windows x64 (`64/win.xpl`)  
**Package:** `757LVNAVPlus-win-1.3.0.zip`  
**win.xpl size / SHA256:** 3,910,427 B / `5FE0D265E6D4C78E02980F97571BAF0D3FB483FD77850A38F2D1CC6A7C9EA269`  
**Package size / zip SHA256:** recorded in `backup/757LVNAVPlus-1.3.0.sha256`

> **建议勾选 Pre-release。** 这是模拟增强层，不是认证导航；本版改动尚未经过实飞验证。

> **使用前必做：** 至少一部 CDU 停在 **LEGS** 页（优先右 CDU）；使用 FMS `DIR` 前把
> LNAV 数据源切换为 `GPS CDI` 并保持到下一个航点。

---

## 中文

### 1.3.0 本版重点：RF 弧的径向捕获、入口与换向

1. **RF 径向瞄准距离默认 0.8 NM**（`lnav_rf_radial_lookahead_nm`，clamp 0.05–2.0）。RF 目标航迹 =
   飞机当前径向的切线 + `atan2(径向误差, L)`，限 ±30°。0.8 NM 下 0.05 / 0.07 / 0.15 NM 的径向误差
   分别转动目标约 3.6° / 5.0° / 10.6°，±30° 钳位要到 0.46 NM 误差才触发，修正量与误差成比例、
   落在坡度权限之内。本版改的是这个键的代码默认值与随包文档；RF 坡度律、±10° 航迹 trim、
   径向闭环 8/8/6、8° 反坡上限与坡度上限都没有动。
2. **反向换向只做前半程并与本弧律混合**：后继 RF 弧方向相反、且入口切线与本弧出口切线连续时，
   换向窗口按 `0.5 × omegaRev × (reqBank + nextReq) / max(rollRateRev, 0.5)` 计算，上限为本弧的 30%；
   出口切线处 blend ≤ 0.5，目标航向不冻结、径向捕获不丢；已换腿后直接使用发布的摆动坡度。
   `LNAV servo` 日志里的 `rfp=` 是预滚/摆动权重。
3. **lead-in 入口航点按 ident 重新解析**；前一段本身是 RF 弧时，lead-in 走本弧入口切线而不是弦向。
4. **圆内修正下限带误差门限**：|rerr| ≤ 0.15 NM 保持 35% 标称坡度（不许过零），0.15–0.35 NM 线性
   淡出，更大误差回到 8° 反向上限——坏入口仍拿得到反向权限把误差收回来。
5. **入口预滚 8 s 弧长**（`lnav_rf_roll_lead_sec=8`，0 关闭）：活动 RF 腿处于 lead-in 时提前按计划
   弧坡度建立坡度（同向已建坡度保持、同向截获 ≤6°、FD 杆领先 ≤8°）。
6. **版本串**：状态窗、日志启动行与 About 显示干净的 `v1.3.0`。

### 验证

- `ctest` **17/17 通过**，全量 **1030 项检查 0 失败**（guidance 683 / cdu 48 / cifp 45 /
  procedure 27 / procedure_route 27 / bank 12 / sequencing 64 / rudder 54 / rf_bank 70）；
  `rf_entry_test` 与 7 个 lr330 目标打印 PASS。
- 宿主入口模型（R6 / 375 kt / 8 s 预滚，默认 0.8 NM 前视）：有预滚最大路径误差 **0.058 NM**、
  无预滚对照 **0.083 NM**；断言为有预滚 ≤0.06 NM、无预滚 >0.05 NM。
- 以上是宿主测试，不是 X-Plane 实飞精度或 RNP 认证。实飞检查点见 `HANDOFF.md` §8.0be：
  LS608 交点入口角差、弧中 `rerr` 是否收敛、入弧 `corr` 是否仍撞 ±30° 钳位。

### 发布包

- `757LVNAVPlus-win-1.3.0.zip`：`757LVNAVPlus/64/win.xpl` 排第一，包内二进制与上表 SHA256 一致。
  安装：把 `757LVNAVPlus` 放进机模的 `plugins/` 目录。
- `757LVNAVPlus-src-1.3.0.zip`：源码、测试、构建文件、全部文档及四组复核材料
  （`analysis/rf_review_20261222/`、`analysis/rud_review_20261222/`、
  `analysis/rf_entry_late_20261222/`、`analysis/rf_containment_20261222/`）。
- 实机 cfg：删掉 `757LVNAVPlus.cfg` 即回到本版默认（前视 0.8 NM）；已写入 0.8 的 cfg 无需改动。
- 设计、日志证据、cfg 备份和回退路径见 `HANDOFF.md` §8.0bd / §8.0be；本版包校验见
  `backup/757LVNAVPlus-1.3.0.sha256`。MIT，Copyright (c) 2026 JACKGONG。

---

## English

### 1.3.0 focus: RF radial capture, entry and reversal

1. **RF radial look-ahead defaults to 0.8 NM** (`lnav_rf_radial_lookahead_nm`, clamp 0.05–2.0).
   The RF target course is the tangent at the aircraft's current radial plus
   `atan2(radialErr, L)`, clamped ±30°.  At 0.8 NM a 0.05 / 0.07 / 0.15 NM radial error rotates the
   target about 3.6° / 5.0° / 10.6°, and the ±30° clamp is not reached until 0.46 NM, so the
   correction stays proportional to the error and inside the available bank authority.  This
   release changes that key's code default and the shipped documentation; the RF bank law, the
   ±10° track trim, the 8/8/6 radial loop, the 8° reverse-bank cap and the bank limits are unchanged.
2. **A tangent-continuous reversal does only its first half, blended with this arc's law:** when
   the next RF arc turns the opposite way and its entry tangent equals this arc's exit tangent, the
   swing window is `0.5 × omegaRev × (reqBank + nextReq) / max(rollRateRev, 0.5)`, capped at 30 % of
   this arc; the blend is at most 0.5 at the exit tangent, the target course is not frozen and radial
   capture is not dropped; after the leg has advanced the published swing bank is used directly.
   `rfp=` in the `LNAV servo` log is the pre-roll / swing weight.
3. **The lead-in entry waypoint is re-resolved by ident**, and a chained RF predecessor makes the
   lead-in follow this arc's entry tangent instead of the chord.
4. **The inside-correction floor is band-limited:** 35 % of the nominal bank up to 0.15 NM, fading
   linearly to nothing at 0.35 NM, beyond which the bounded 8° reverse bank is back — a bad entry
   still gets reverse authority to recover.
5. **8 s-of-arc entry pre-roll** (`lnav_rf_roll_lead_sec=8`, 0 disables): while an active RF leg is
   in lead-in the bank is established early from the planned arc bank (same-sign hold, ≤6° same-sign
   intercept, FD bar at most 8° ahead of the wings).
6. **Version string:** the status window, the startup log line and About show a clean `v1.3.0`.

### Verification

- `ctest` **17/17**, **1030 checks, 0 failures** (guidance 683 / cdu 48 / cifp 45 / procedure 27 /
  procedure_route 27 / bank 12 / sequencing 64 / rudder 54 / rf_bank 70); `rf_entry_test` and the
  seven lr330 targets print PASS.
- Host entry model (R6 / 375 kt / 8 s pre-roll, default 0.8 NM look-ahead): max path error
  **0.058 NM** with pre-roll, **0.083 NM** without; asserts with-pre-roll ≤0.06 NM and no-pre-roll
  >0.05 NM.
- Host tests only, not X-Plane flight proof or RNP certification.  Flight checks are in
  `HANDOFF.md` §8.0be: the LS608 junction entry-angle difference, whether mid-arc `rerr` converges,
  and whether the entry `corr` still hits the ±30° clamp.

### Assets

- `757LVNAVPlus-win-1.3.0.zip`: `757LVNAVPlus/64/win.xpl` comes first and the packaged binary
  matches the SHA256 above.  Install: drop `757LVNAVPlus` into the aircraft's `plugins/` folder.
- `757LVNAVPlus-src-1.3.0.zip`: sources, tests, build files, all documentation and the four review
  bundles (`analysis/rf_review_20261222/`, `analysis/rud_review_20261222/`,
  `analysis/rf_entry_late_20261222/`, `analysis/rf_containment_20261222/`).
- Aircraft cfg: deleting `757LVNAVPlus.cfg` restores this release's defaults (0.8 NM look-ahead);
  a cfg that already carries 0.8 needs no change.
- Design, log evidence, cfg backups and rollback paths are in `HANDOFF.md` §8.0bd / §8.0be; this
  release's checksums are in `backup/757LVNAVPlus-1.3.0.sha256`.  MIT, Copyright (c) 2026 JACKGONG.