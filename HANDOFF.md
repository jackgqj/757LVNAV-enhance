# 757 LNAV/VNAV Plus — 项目交接文档

**生成日期：** 2026-11-29  
**适用源码：** 两条线。**当前包：** `757LVNAVPlus-win-1.2.79.zip`（1,075,603 B，16 项，zip sha `A6E059EA…6CD1`，12-06 10:3x 打包，含 1.2.79 发布说明）。**1.2.56 发布包（从分支 `tolix-turn` 打出，`master` 尚未合并）**：`1.2.56-EXPERIMENT+fdlead+cdi4+seqfix`，12-03 13:2x 重打、**未上传**。**当前工作区 / build**：`1.2.91-EXPERIMENT+…+alphafilter+tightleadbank`（12-11 18:1x 构建并部署，见 §8.0ap；含 1.2.87–1.2.90 全部改动）；**当前机模**：同一版本 `1.2.91-…`（sha `A9BA445F…B816FF`，14 导入 / 4 入口，**待实飞**；现役 1.2.90 已备份 `win.xpl.bak-1.2.90`，`692A4100…B03D794CF`；1.2.86 备份 `win.xpl.bak-1.2.86`；1.2.79 回退备份 `win.xpl.bak-1.2.79`）。改动前代码已备份 `757LVNAVPlus-src-1.2.87-preindex.zip`（499,580 B）+ 未提交补丁。上一版 `1.2.56+cdi4`（13:2x 部署、未飞；直航段 0.1 NM 停车修复见 §8.0f）。上一版 `1.2.55-EXPERIMENT+…+turnhold+bnkscale`（06:5x 部署，实飞四轮；浅弯满坡度见 §8.0e；`+turnhold` 06:2x 实飞一轮：换腿不再拆弯，但 AND 处 3.4° 的小弯被满 22° 坡度带出 6.8° 摆动。上一轮：`+latchfix` 21:5x 实飞一轮，卡死已消失但转弯被换腿提前拆掉、出弯过冲 1.2°/0.19 NM，见 §8.0d；`+fdturn3` 21:2x 的航向卡死见 §8.0c；第一版 `+fdturn2` 06:2x 见 §8.0b）
**文档目的：** 把当前工作区、构建/部署流程、配置、试验版设计、已知风险与回退路径交给下一个接手的人或 AI。  
**回滚记录：** 2026-12-09 21:3x — 用户「回退v1.2.79」：1.2.82 实飞 VNAV takeover 未启用（全程 `ROUTE HOLD`，`path 39640 ft / dev -28520 ft`），根因是 §8.0ae 的 A/B 下限语义让剖面反推被后段爬升抬到 4 万英尺、`beforeTod` 闩锁永不解除。按用户要求整链回退：源码/测试/文档回到 `0c9b347`（1.2.79 + 范围标注），机模由 `win.xpl.bak-vsfeed` 还原为 1.2.79，现役 1.2.82 存 `win.xpl.bak-1.2.82`。重建 3,656,909 B / `b77d5937…`（与发布包 `794FE933…`、实飞备份 `BCC09098…` 只差链接器时间戳），回归 **886 项 0 失败**、ctest 8/8。新增 §8.0af。
**最近更新：** 2026-12-11 18:1x — 用户「NJ112 小半径九十度弧仍过早转弯+反方向修正」→ `+tightleadbank`（1.2.91）。1.2.90 日志：进弧前 track 267.7 vs base 244.0（**提前转 23.7°**），弧中 kTrack 把 bankCmd 压到 6.5°（bank 最低 +6.5°，从未为负，所以反坡守卫无效）。修复：半径 <1.8 NM 且转弯 ≥75° 时，lead 坡度上限 12°（新键 `lnav_turn_fd_tight_radius_nm` / `_lead_bank_deg`）；中段仍回 22°。guidance 677→**683**、全量 **935 项 0 失败**、ctest 8/8；回退证明：禁用 cap → 精确 2 失败。构建 3,669,433 B / sha `A9BA445F…B816FF`，X-Plane 退出后已部署（备份 1.2.90）；发布包已重打 1.2.91（win 1,093,960 B / sha `370A6C3D…ED1FB35`，src 513,352 B / sha `B62D39D8…1655697`）；新增 §8.0ap。2026-12-11 15:5x — 发布包 1.2.90 已打：win 1,093,301 B / 16 项 / sha `91B44995…ADD78DD0`，src 511,667 B / 63 项 / sha `DEEACFA4…B3F2534`；详见 §8.0ao。2026-12-11 15:4x — 用户「VNAV 有时会发生升降舵上下震荡（可能是在抢控制权？」并只选「α 前馈低通+斜率限幅」→ `+alphafilter`（1.2.90）。日志 172 条 VNAV servo，`tgt` 有 10 次 ≥1.5° 阶跃、6 次 3–4.7° 方波，全部与 `aoa` 在 2.52↔6.49 之间跳变同步；`out` 每步 1–1.4°，升降舵跟随成上下震荡。另有一段 `VNAV TAKEOVER → ROUTE/MCP → VNAV mode not detected` 的交权台阶（`out` −4.39°），本次**未改**（用户只选了 α 滤波）。实现：α 一阶低通 τ=1.5 s + 0.5°/s 斜率限幅；α 低于 bias 时保持最后有效值并向 bias 缓慢衰减；首个样本初始化、释放时复位。guidance 671→**677**、全量 **929 项 0 失败**、ctest 8/8；回退证明：改回生 α → 精确 3 失败。已构建 3,668,921 B / sha `692A4100…B03D794CF`，X-Plane 退出后已部署（备份 1.2.86），新增 §8.0an。2026-12-11 15:2x — 用户截图指出状态窗标题被完整 `LVNV_VERSION` 撑满，要求「把这个标题改简短」→ `+shorttitle`（1.2.89）：`ShortVersion()` 取 `LVNV_VERSION` 第一个 `-` 之前的部分，状态窗首行只显示 `757 LNAV/VNAV Plus  v1.2.89`；日志启动行 / About / 插件描述仍保留完整实验标签。无行为/测试变化，全量 **923 项 0 失败**、ctest 8/8。已构建 3,668,409 B / sha `2DAA3AE9…F5A382B`；X-Plane 运行中未部署（1.2.87/1.2.88 也仍待部署，本版包含）；新增 §8.0am。2026-12-11 15:2x — 用户「扫航点时会有些许卡顿，查查原因」→ 实测懒加载：首次航线解析 **793 ms**（FF757 索引 ~406 ms + earth_fix 全扫 ~387 ms），第二次 0.00 ms；改为 `+navpreload`（1.2.88）：`NavDatabase::preload()` 在插件启动时把 Waypoints/Navaids/Airports/earth_fix 一次建成 700k 条有序索引（~11 MB），`scanEarthFix` 删除，`resolve` 不再读文件；`RouteReader/CduRouteReader/CifpProcedureDatabase` 提供 preload 委托，`XPluginStart` 调用并记录耗时。基准：单索引 preload **666 ms**，首次航线解析 **0.19 ms**，第二次 0.00 ms；CDU/CIFP 各一份索引，启动合计约 1.3 s / 22 MB。cifp 34→**37**、全量 **923 项 0 失败**、ctest 8/8；回退证明：删 `addEarthFixRows` → 精确 1 失败。已构建 3,667,557 B / sha `66FA1B37…1DCEF1D93`；**X-Plane 运行中未部署**（1.2.87 也仍待部署，本版包含）；改动前代码已备份 zip+patch。新增 §8.0al。2026-12-11 15:1x — 用户要求「加一个显示当前导航数据周期的功能」→ `+navcycle`（1.2.87）。新头文件 `src/navdata_cycle.h` 解析 Navigraph `cycle_info.txt`（`AIRAC cycle` / `Valid (from/to)`，处理 CRLF、去空白、支持 `Valid for AIRAC cycle` 行兜底）；启动时按 FF757 `Custom Data/STSFF/navdata/cycle_info.txt` → `Custom Data/cycle_info.txt` → `Resources/default data/cycle_info.txt` 顺序读取，日志写 `navdata: AIRAC 2612 (26/NOV/2026 - 23/DEC/2026) [FF757 STSFF]`，状态窗标题下新增 `NAVDATA : AIRAC ...` 行（窗口高度 380→400）。guidance 667→**671**、全量 **920 项 0 失败**、ctest 8/8；回退证明：parser 强制返回空 → 精确 3 失败。已构建 3,658,903 B / sha `28ADEB5E…AFF7C42A`；**X-Plane 运行中，未部署**；新增 §8.0ak。2026-12-10 22:3x — 用户「按分段方案改 cfg 到1.4」并「替换」：`+ktrackseg`（1.2.86）。中段 kTrack 分段：弧前 22% 用 0.5、22%–44% smoothstep 过渡到主增益，之后用主增益；`FdTurnArcBankDeg` 本体未动，只调度它的 kTrack 参数。新键 `lnav_turn_fd_k_track_entry=0.5`；实机 `lnav_turn_fd_k_track` 从 2.5 改为 **1.4**。servo 行加 `km=`。guidance 662→**667**、全量 **916 项 0 失败**、ctest 8/8；回退证明：强制 helper 返回主增益 → 3 个入口/过渡检查精确失败。已构建 3,660,066 B / sha `4E81B29D…05769B21`，X-Plane 退出后已部署（备份 `win.xpl.bak-1.2.85`），新增 §8.0aj。2026-12-10 22:2x — 用户确认「高度计算大问题」是 VNAV 剖面终点选到了复飞段，要求「从跑道开始反推」→ `+vnavrwy`（1.2.85）：`BuildVnavProfile` 在路线里找到**最低的已发布高度**（跑道/进近终点，同值取最后一个）截断约束表，复飞段的 ZSNJ06 9700/NJ411/NJ412/NJ116 不再影响下降剖面；被飞机越过的高度约束锚点保留。ZSNJ 例子：旧终点 NJ116 5910 把 FL200 的 path 抬到 41,398 ft（ROUTE HOLD），新终点 FF06 1810。A/B 语义仍保持 1.2.79 原样（A=ceiling），未重放 1.2.82 的 A=floor。guidance 660→**662**、全量 **911 项 0 失败**、ctest 8/8；回退证明：删掉截断 → 精确 2 失败。已构建并部署（3,659,505 B / sha `15E62E27…68A40B82`；备份 `win.xpl.bak-1.2.83`，实机 cfg 补 `lnav_turn_shallow_lead_factor=1`）；新增 §8.0ai。2026-12-10 22:1x — 用户「在 PD302 疑似提前切」→ 诊断确认是浅弯 FD 滚入提前量（30° 弯切点 0.7 NM，但 22° 坡需 ~17 s / 1.4 NM；转弯区 2.1 NM 外打开，切点已转 14°），FMS 的 PD302→PD307 序列发生在 0.7 NM 属正常 fly-by。按用户「方案 1」加 `+shallowlead`：`absDelta<=45°` 时把**名义**提前量封顶到计划切线距离（新键 `lnav_turn_shallow_lead_factor=1.0`，0 关闭），反坡/截获延长保留；90° 弯切线长于提前量，完全不受影响。guidance 657→**660**、全量 **909 项 0 失败**、ctest 8/8；回退证明：关 cap → 30° 用例精确 1 失败。已构建 3,658,993 B / sha `8C0C97F6…9C996393`；**X-Plane 运行中未部署**，新增 §8.0ah。2026-12-09 22:0x — 用户「按这个组合开始改」：重放 1.2.82 归档里安全的 LNAV `+arcdone`（弧完成释放；sticky+normal latch，补 NJ105 回归）与 VNAV `+alphaaoa+vsint`，并新增 `+vnavpseudo`（过滤 `(500)` 等伪点的 50000 ft 哨兵）；**不重放** 1.2.82 的 A/B 语义。guidance 637→**657**、全量 **906 项 0 失败**、ctest 8/8；回退证明：alpha 关→4 失败、积分关→3 失败、伪点过滤关→1 失败、arcComplete 守卫关→NJ105 用例 base=90 失败。已构建 3,658,481 B / sha `E68404E4…D2C727`，X-Plane 已退出，已部署（备份 `win.xpl.bak-1.2.79`）；新增 §8.0ag。2026-12-06 11:5x — 重跑 `tools/vnav_vs_sim.py` 复核（四档结论与首轮逐项一致：基线 vs −2500 对 req −3096、`pathErr` 永卡 +894 ft；只加积分约 780 s 归零、积分停在 −1.08° 未顶 2° 限幅；只加迎角约 660 s 归零；A+B 同 A、积分 0），随后把 1.2.81 装上机模：现役 1.2.79 先备份为 `win.xpl.bak-vsfeed`（`BCC09098…`，`cmp` 字节一致），新文件 `7A5F5471…3BB45B` 与 `build/dist` 逐字节相同且替换前已确认未被 X-Plane 映射，砍 PATH **4/4 入口**可加载；实机 cfg 只有 4 个旧键，`vnav_takeover_alpha_ff` 缺省即 1、`ki`/`i_max_deg` 同样走默认，**无需手改**。未飞行。2026-12-06 11:3x — 用户贴 VNAV 状态窗（`reqVS=-2869` / `vs=-2224`）问「REQ VS 怎么算的、机模为什么跟不上」。日志证明机模跟得住：真因是接管律的前馈用**平飞冻结的偏置 3.28°** 当迎角，而下降中实测迎角只有 ~2.2°，1° 的模型误差被只有 P 的环路留下 ~530 fpm 静差；剖面追赶项 643 fpm 与实际缺口 645 fpm 完全对上，`pathErr` 因此卡在 +965 ft 不收敛。改 `+alphaaoa+vsint`（1.2.81）：前馈改 `θ = γ_req + α`（α 读 `sim/flightmodel/position/alpha`，bias 降为兜底），加 VS 误差积分（`ki=4e-5`、限幅 2°、粗差冻结、改平清零），servo 行加 `pitch=/aoa=/g=/i=`。guidance 637→**652**、全量 **901 项 0 失败**、ctest 8/8；新增仿真 `tools/vnav_vs_sim.py`（基线复现实机 −2500 vs −3096 / +894 ft，A 或 B 单独都能收敛到 0）。已构建 3,658,957 B / sha `7A5F5471…3BB45B`（当时 X-Plane 运行中未部署，11:5x 已装）；新增 §8.0ac。2026-12-06 10:2x — 用户实飞 1.2.79 后报「有些许震荡」（切点附近坡度命令掉到 0 → 卸到 3° → 再顶 25°，§8.0ab），随即要求「回退成 1.2.79」。1.2.80 `+arcpathlaw`（k_track 2.5→0.5、切点误差只做阻尼）**未飞即回退**：commit `273beb6` revert 掉 `8f9aa1b`，`git diff 3b88ef1` 为空；工作保留在 tag `archive/arcpathlaw-1.2.80`。重建 3,656,909 B，与机模 1.2.79 只差 6 字节链接器时间戳；637 checks 0 失败、ctest 8/8。机模本来就没换过，实机 cfg 无需改动。新增 §8.0ab。2026-12-06 09:1x — 用户报「发生过早回正（弯还没转完就开始回正了）」。实飞日志（1.2.78，NINAS 159.0→68.7，90.3° 左）证实改出窗按「计划转弯率÷FD slew+5 s 尾」折算，在 arc 62.3/90.3 **还剩 24.8°** 时就亮 `ro=1`，机翼到 arc 83.9 已平（差出航向 9.2°）；真因是 FF757 卸坡只有 1.0–1.2°/s，旧窗口假设与杆同速。改 `+rolloutremain`：改出权重由**剩余转角**驱动（`w=1` 直到出航向进入 `lnav_turn_fd_roll_out_err_deg`=8° 内，再按比例卸），删 tail/margin 两键、servo 加 `rt=`。guidance 634→**637**、全量 **886 项 0 失败**、ctest 8/8；`1.2.79-…+rolloutremain` 已构建（3,656,909 B，sha `BCC09098…F99D79`，14 导入、砍 PATH 3/3），**X-Plane 运行中未部署**；新增 §8.0aa。2026-12-06 08:4x — 用户实飞 1.2.77（`+arcrudder`，cfg arc_k=0.4/arc_max=0.15 生效、assist 符号/限幅核对正确）后仍报「依然飞出去」（NINAS→LASAM 90.3° 左弯 ND 绿弧东偏）。日志 `.workbuddy/log-1206-arcrudder-tuned.log`（1169 行）证实真因在 **lead 窗 intercept 停滞**：lead 开启时 track 179.5 vs 入航向 159（~20° 未收敛）、xtk −0.16，1.2.77 lead 律纯 schedule+hold → bankCmd 随 w 只到 −12，飞机切点后才穿过入航线（切点 xtk +0.09 NM、外漂 ~8°）；弧中 rerr 单调 +0.07→+0.66、bank 整弯钉 −25.7（tangent 参考随自身 radial 外移，track 误差仅 ~4°）。assist 为反应量（0.4·w·rerr，被总限幅 0.25 压到有效 −0.09）非主因、未动。次生 bug：config Save 不写 `rudder_coord_arc_k/arc_max`（Load 有），退出即丢调参。修复 `+leadintercept`：guidance.h 新纯函数 `FdTurnLeadInterceptDeg`（仅同向 err×arcBank>0 加 sign(arcBank)·min(k·|err|,6°)，反号预滚归零防 12-05 卸坡回归）+ `FdTurnLeadBankDeg` 组合（schedule/hold+intercept，±25 钳位）+ `FdTurnInterceptLeadSec`；guidance.cpp leadSec=max(leadSec, min(base+interceptSec, 2×base))（≤24 s，reversal/nearArc 护栏不变）；plugin.cpp lead 分支改调组合函数；config.cpp Save 补两键。RF 分支/`FlybyArcDesiredTrueDeg`/中段律/roll-out 未动。guidance 618→**634**、全量 **883 项 0 失败**（634/48/34/25/27/12/58/45）、ctest **8/8**；临时令 intercept 恒 0 → 精确 5 个新增用例失败 → 恢复 → 0。`1.2.78-…+arcrudder+leadintercept` X-Plane 退出后部署（3,656,909 B，sha `84672255…0365` 双向 MATCH、版本串/14 导入/砍 PATH 3/3），换下的 1.2.77 存 `win.xpl.bak-arcrudder`（`B9EE6DE1…7DC1`）；cfg（备份 `757LVNAVPlus.cfg.bak-leadintercept`）补回 `rudder_coord_arc_k=0.4`/`rudder_coord_arc_max=0.15`（上次退出被 Save bug 丢掉），此后 Save 修复保证不再丢；新增 §8.0z；**未飞行**。2026-12-06 07:4x — 用户定调「NINAS到LASAM 这段弧要跟线的话，只靠滚转不够，得靠方向舵一起辅助（适时调整）」→ `+arcrudder`：复用 ruddercoord 加性 `rudder_trim` 通道叠加贴弧辅助项 `RudderArcAssistTrim`（弧外 rerr>0 舵入弯收紧、弧内舵出弯放宽；随前馈权重 w 淡入淡出=适时；0.05 NM 死区、单独限幅 0.08、共享 slew 0.4/s 与总限幅 0.25；仅合成 flyby 弧，RF 腿不受影响；fight/beta 保护原样、无 override）。新 cfg 键 `rudder_coord_arc_k=0.25`、`rudder_coord_arc_max=0.08`（用户 cfg 未改）。bank 律/RF/lead 时序未动。rudder 33→45、全量 **867 项 0 失败**、ctest 8/8；反号回退精确 5 失败。`1.2.77-…+leadhold+arcrudder` X-Plane 退出后部署（3,656,909 B，sha `B9EE6DE1…7DC1` 双向 MATCH、版本串/14 导入/砍 PATH 3/3）；被换下的 1.2.75 同 sha 覆盖 `bak-rollinlead`；新增 §8.0y；**未飞行**。2026-12-06 03:4x — 用户实飞 1.2.76（`+leadhold`）后报「转的明显不对」（ND 绿色预计弧半径明显偏大、贴不上洋红弧），中断日志分析并指示「回退上一版」：X-Plane 退出后已恢复 `win.xpl.bak-rollinlead`（**1.2.75**，sha `A6A8B848…B993` 一致、版本串/14 项导入/砍 PATH 3/3 全过），换下的 1.2.76 存 `win.xpl.bak-leadhold`（`E6851925…82B4`）。**机模现 = 1.2.75；工作区源码与 build/dist 仍 = 1.2.76**。1.2.76 实飞日志已拷 `.workbuddy/log-1206-leadhold.log`（90,787 B）：首弯 lead 窗 w 斜坡与切点坡度已正常（bankCmd -0.9→-22、切点 bank -20.4→-22），但弧中 bankCmd 被卸（-12.8→+0.3）、rerr 负（弧内）、xtk 增至 -1.7 NM——中段律表现待分析（用户中断，未定论）。2026-12-06 03:1x — 用户实飞 1.2.75（`+rollinlead`）后报「依然飞出去：NINAS到LASAM的这段弧」。日志 `.workbuddy/log-1205-rollinlead-ninas.log` 证实 1.2.75 lead 时序正确（w 切点前到 1），真因是 **bank 命令组装**（plugin.cpp `ComputeBankTarget`）lead 窗与 roll-out 窗的 trackErr 对抗前馈：lead 窗 track 过冲入航向卸坡（NINAS 切点 bankCmd -9.6、bank -9.7，应 -22；L953 首弯切点 -4.5=-22+2.5×7）、track 未到入航向又早钉 -25（L1049-1055，w 仅 0.03-0.37）；roll-out 窗 ~20° 出航向误差钉 ±25（L1201-1278 w 0.99→0.50 期间 bankCmd 恒 -25、bank -19.6→-25 不卸反深；L1485-1560/L1894+ 同型），改平拖到弧结束后、下一弯带 -24.5 残坡进区，级联污染 → 切点坡度不足飞弧外、中段整弯钉 -25（rerr +0.19、xtk -1.1 NM）、预计线 standoff。修复 `+leadhold`：两窗去 trackErr 改纯前馈 schedule——lead 窗 `FdTurnLeadInBankDeg = arcBank×max(w, holdFrac)`（holdFrac=同向 clamp(|bank|/|arcBank|,0,1)，只增不卸）、roll-out `bank = w×arcBank` 随 wOut 淡出；新 `turnLeadIn` 标志；RF 分支/中段律/1.2.75 lead 时序未动。guidance 603→618、全量 **855 项 0 失败**、`ctest` 8/8；临时回退标志精确 3 失败。`1.2.76-…+rollinlead+leadhold` X-Plane 退出后构建部署（3,656,397 B，sha `E6851925…82B4`，机模字节一致、版本串确认、14 项导入、砍 PATH 3/3），换下的 1.2.75 存 `win.xpl.bak-rollinlead`（`A6A8B848…B993`）；cfg 未改；新增 §8.0x；**未飞行**。2026-12-05 22:3x — 用户实飞 1.2.74（`enable_rudder_coord=1`）后报「航迹预计线还是没贴上去」，要求回 bank/几何通道排查。日志 `.workbuddy/757LVNAVPlus-rudder-test.log` 证实 beta≈0（方向舵协调有效、非根因）；真因是滚入提前量 12 s < 22°/1.6°/s=13.75 s，且前馈权重只在 lead 窗末 2 s ramp → 切点机翼 -2.8°、弧外偏把中段 `bankCmd` 整弯钉 -25°、预计线不贴弧。修复 `+rollinlead`：lead 自动扩到 |弧坡度|/有效滚转率+lag（新键 `lnav_turn_fd_roll_in_lag_sec=3.0`）、w 切点前 lag 秒到 1；RF 分支/中段律未动。guidance 594→603、全量 **840 项 0 失败**、`ctest` 8/8；临时回退三处旧律精确 3 失败。`1.2.75-…+ruddercoord+rollinlead` 22:2x 构建、X-Plane 退出后部署（3,656,397 B，sha `A6A8B848…B993`，机模字节一致、版本串确认、14 项导入、砍 PATH 3/3），换下的 1.2.74 存 `win.xpl.bak-ruddercoord`（`65025BC1…DC44`）；cfg 未改（新键首启自动持久化）；新增 §8.0w；**未飞行**。2026-12-05 16:2x — 用户实飞 1.2.71 后报「有轻微过冲」。日志 `.workbuddy/log-1205-synthturn-0900.log`（文件名 0900 系误标，实为 16:21 那班，v1.2.71，1283 行 / 194 servo 帧）证实 **1.2.71 的 synthturn 修复有效**：HC601 左转 89.8°（base 249.2）在 DER24 重投影到 HC601 头上（L717）及 FMS 切腿（L848）后仍保持 `src=ROUTE/SYNTH tb=-22`，正常滚出释放（L920–922）。过冲真因是**重扫删除已过航点导致 LEGS 重编号、保持中的转弯被丢/错锚**：HC307 弯（159.4→68.8，90.6° 左）武装后（L929，arc 40.8/90.6 L969），L970 重扫删 DER24（`wpts 30→29`，`wpt[0]` DER24→HC601），索引整体前移，锁存（按裸索引保存）错锚到出航腿 HC307→HC306，L1036 弯消失（`tb=0/0 tot=0 arc=0 base=68.7 dist=16.0 net=1 track112.2`），从 43° 外满坡度直航截获，track 冲到 65.5（过 68.8 约 3.3°，L1112）；HC306 弯（68.8→118.1，49.3° 右）同样在 L1144 重扫删 HC601（`wpts 29→28`）后丢失（L1207 `base=118.1 track75.7 xtk+1.42 net=1 tb=0/0`），track 到 121.4+（过 118.1 约 3.3°，L1283），伴一次短暂 `NAV UNABLE RNP ANP 2.64`（L1206，L1210 清除）。修复：锁存增存**拐点航点 ident**（`latchedCornerId_`），每帧按 ident 在当前 LEGS 表重解析 `latchedLeg_`/`turnHoldLeg_`，重编号不再错锚；拐点本身离表才丢锁存。RF 分支、synthturn 守卫、短腿守卫均未动。guidance 582→**588**，全量 **792 项 0 失败**、`ctest` 7/7；新增回归用例（删 AAA 使索引前移，断言锁存重解析回同一入航腿；临时禁用重解析精确复现 3 处失败：base 89.999、弧丢失）。`1.2.72-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident` 已构建并于 **16:53 部署**（X-Plane 已退出；3,651,976 B，sha `453C7601…4CA0`，机模字节一致、版本串确认、14 项导入、砍 PATH 仅 System32+XPLM_64.dll 后 3/3 入口可加载），换下的 1.2.71 存 `win.xpl.bak-synthturn`（`4F657724…0B86`）；cfg 无新键；新增 §8.0t；**未飞行**。2026-12-05 08:5x — 用户「继续」：分析 12-04 18:33 实飞日志（v1.2.70，ZSHC RWY24，`.workbuddy/log-1204-shortleg-1833.log`）发现 **DER24 合成伪点重投影把保持中的转弯翻向**：HC601 左转 89.8° 飞到一半，FMS 切腿触发重扫，DER24 从机场漂到飞机后 7.9 NM，`DER24->HC601` 变成 ~19 NM 长腿躲过 1.2.70 的短腿守卫，base 从 249.2 翻成 51.8、held 转弯翻成右转 107.6°，xtk 涨到 +4.96、`NAV UNABLE RNP ANP 2.09`。修复：synthetic 起点与占位伪点同等排除（`legStillAhead` 不锁存漂移线；入航几何即使长腿也用 CDI 航向重建），RF 分支未动。guidance 571→582，全量 **786 项 0 失败**、`ctest` 7/7；X-Plane 已退出，`1.2.71-EXPERIMENT+destakeover+vnavtrack+synthturn` 已部署（`4F657724…`，14 项导入，砍 PATH 3/3 入口），换下的 1.2.70 存 `win.xpl.bak-shortleg`；cfg 无新键；新增 §8.0s；**未飞行**。2026-12-04 18:12 — 用户「读文档并安装 1.2.70」：X-Plane 已退出，`1.2.70-EXPERIMENT+destakeover+vnavtrack+shortleg` 已部署到机模（`67D151E8…`，字节比对一致，14 项导入，砍 PATH 3/3 入口可加载），换下的 1.2.63 存 `win.xpl.bak-1.2.63`；回退链按机模目录现状重建为 1.2.69 / 1.2.68 / 1.2.66；cfg 无新键不用改；回归 **775 项 0 失败**、`ctest` 7/7；**未飞行**。2026-12-03 20:2x — 用户追问「能不再发生吗」。`+seqoutbound` 只是可恢复；真正要堵的是「拐点还在前面却去飞出航向」这一状态本身。已在 ROUTE 分支加**几何守卫**：要飞的腿若其起始点仍在飞机前方（带符号投影 < −0.5 NM）且该弯 > 5°，直接拒绝这条腿、继续飞前一条腿，弯的弧照常按提前量武装；`refusedLeg` 进日志（`ref=`）。它与锁存无关（锁存依赖 `legStillAhead`，正是被重编号搞乱的那个函数），单测就是关掉 `lnav_turn_latch` 跑的：旧代码上 `base` 给出 357.3（出航向）且完全没有弯，新代码给出 282.1 + 75° 弯。测试 **730 项**，新增 §8.0i，部署 `+legstart`。19:5x — 用户指出上一轮「航向卡死」的成因：**提前转向，所以没触发前移**。日志（`.workbuddy/log-1203-seqguard-1952.log`，ZSPD 16R，140 帧）证实：SS303 是 75° 右转（288→357，460 kt，计划半径 7.6 NM，切线点在点前 5.9 NM），但伺服行在飞机还在 288 航向、离点 7 NM 时就变成 `base=3.8`（出航向）、`xtk=+7.28`，直航段律给出 60° 截获、25° 坡度，飞机在点前 7 NM 就右转到 356；7.6 NM 半径的转弯再也回不到线，最终在点东侧 6 NM 平行飞出，三个释放门限（`|cross|<0.5`/`<2`）全部不成立 → 活动点不前进、FMS 页不前进、制导又把飞不了的弯重新武装（`arc` 钉在 75.2/75.2、`dist` 5.4→6.0 增长）。已修并部署 `+seqoutbound`（航迹已转上出航向即视为过点；弧必须离计划圆足够近才启用），测试 **724 项**，新增 §8.0h。19:4x — 用户报「航向卡死」。日志（`.workbuddy/log-1203-destakeover-1930.log`，19:2x 的 `+destakeover+seqescape`）查明：飞机离 PD311 还有 **6.5 NM**、横向偏出 5.4 NM，`CDU stall escape` 就把活动腿 2 跳到 3，制导按 `PD311 -> PD302`（base 258.9）从 6 NM 外给 `corr -40`、25° 坡度，**提前 6 NM 右转 100°**，随后 80 帧 `CDU active sync rejected` 拒绝回 2。修复 `kOverflownCrossNm = 2.0`（两个 overflown 判定都要求横向 < 2 NM），新增 §8.0g，测试 **717 项**；部署 `+seqguard`（19:3x，未飞），上一版存 `win.xpl.bak-seqescape`。13:2x — 按用户要求**仍以 1.2.56 发布**：版本串改为 `1.2.56-EXPERIMENT+fdlead+cdi4+seqfix`，把直航段停车修复并入 1.2.56 条目（不再单列 1.2.57）；`RELEASE_NOTES.md` / `README.md` / `CHANGELOG.md` 同步为**实测 ≤0.03 NM**（原写 0.1 NM、0.05 做不到）、669 项测试；重打 win 包（1,034,956 B，zip sha `88D984BD…ED30`）。13:04 曾装 `1.2.57` 串（`3CC4…`）。之后按「回 0 再快些」把直航段增益 10→20 °/NM、上限 6→8°、门限 0.015→0.008，版本串改 `+cdi4` 重打（`4F0FEA26…`）。13:2x X-Plane 退出后已换装，机模 cfg 的三行也改成 8 / 20 / 0.008（旧 cfg 备份 `757LVNAVPlus.cfg.bak-cdi4`），**未飞行**。12:5x — 定版 **1.2.56**（`+fdlead+cdi2+seqfix`），`RELEASE_NOTES.md` 重写为中英双语 1.2.56 版，README 两半同步（版本行、FD 转弯律、浅弯缩放、换腿保持、22° 计划坡度、3°/s 杆速率、安全限值表、故障排查、658 项测试），`CHANGELOG.md` 置顶 1.2.56 条目并把五轮 dev build 改标 `1.2.56 dev build N`；打包 `757LVNAVPlus-win-1.2.56.zip`（1,033,122 B，zip sha `ADA75A79…447E9`）与源码包，**未上传 GitHub、未部署**（X-Plane 运行中）。12:4x 追加：README 在「使用前必做」、功能概览首条、安全限值表三处（中英各一份）明确 **LNAV 横向精度约 0.1 NM、0.05 NM 做不到**，「限制与免责」重写该条为设计取舍；因 README 随包，两个包已重打（win sha `ADA75A79…447E9`、src sha `5B9ACE38…1887`）。12:4x 清理根目录：删 4 个分支测试包（fdturn3/turnhold 的 win+src）、80 MB 调试符号与旧二进制（`*.pdb`、`plugin.lib`、根 `win.xpl`、`backup-win-4C30.xpl`）、`b757_vnav_descent.py` 与临时 html（该 py 被 git 跟踪，已 `git rm`）；根目录从 97 MB 降到约 15 MB。06:55 — `+turnhold` 实飞（06:2x）暴露新问题：AND 处只有 **3.4°** 的转角，弧坡度仍按计划取满 **22°**，FD 给到 +19°、实际坡度 +15°，航迹从 59.3° 摆到 **66.1°**（超 3.2°），随后只能反向压 −5° 拉回——用户描述为「过 AND 后往反方向转了」。已修并部署 `+bnkscale`（弧坡度按转角缩放，25° 以上才给满坡度，下限 15%），新增 §8.0e；测试 658 项。上一轮 22:10 — `+latchfix` 实飞（21:5x）确认卡死消失，但暴露两个新问题：① FMS 在转弯半径内提前切腿，转弯被拆掉、出弯过冲 1.2°/0.19 NM；② 直航段偏差停在 0.11～0.16 NM 不收（`bankCmd` 归零）。已修 ①：新增**转弯保持**（弧上把角锁存，序列到了也不放，直到机翼对上出站航向 2° 内），部署 `+turnhold`（未飞行），新增 §8.0d；版本 / 二进制 / 测试（649 项）/ 备份 / 哈希表同步。② 仍未改，见 §8.0d 末与 §11。

> 本文件是当前**唯一权威交接文档**。

> **分支 `tolix-turn`（2026-12-02，未合并；第一版 06:2x、第二版 `+fdturn3` 21:2x 已实飞，第三版 `+latchfix` 21:41 部署、21:5x 实飞；第四版 `+turnhold` 22:08 已部署、未飞行）**：按 ToLiss A346 的转弯录像
> （`2026-12-02 05-37-12.mp4`，ZSHC HC604→HC307，75° 左转，GS 265 kt）重做 fly-by 转弯律。
> 默认 `lnav_turn_mode=1`（FD 主导的路径转弯），计划弧坡度 22°、lead factor 1.0、FD slew 3°/s、
> 转弯区在切点前 12 s 打开、FD 杆领先机翼不超过 8°（`+fdturn3`；第一版 3 s / 无限幅实机飞出计划圆外 0.33 NM，
> 原因是 FF757 AP 滚转率 ≈ 0.2°/s 每 1° 杆-坡度差）；`lnav_turn_mode=0` 回到 master 的旧前馈律。ToLiss 实测、设计与仿真
> 结论见 `CHANGELOG.md` 顶部的分支条目。`README.md` / `RELEASE_NOTES.md` **未改**（仍描述 1.2.55 发布版），
> 合并时再同步。
> **实机 cfg（12-02 核对）**：`lnav_turn_fd_roll_in_lead_sec=12` 已写入；`lnav_turn_fd_max_lead_deg` 与
> `lnav_turn_fd_roll_out_tail_sec` 文件里没有，走缺省 8 / 5，正是第二版要的值，**不用改**（下次退出 X-Plane 时
> 插件会补写）。备份：`win.xpl.bak-latchfix` = `+latchfix`（21:5x 实飞），`win.xpl.bak-fdturn3` = `+fdturn3`（21:2x 实飞，由 fdturn3 发布包还原；该 zip 已于 12-03 清理删除），`win.xpl.bak-fdturn2` = 第一版，
> `win.xpl.bak-fdturn` = 1.2.55 发布版二进制。
> `docs/HANDOFF_DEEPSEEK_HARNESS.md` 生成于 2026-11-10，里面的工作区路径
> `E:\FF757 enhance` 已失效、版本停在 1.2.36，仅作历史参考，不要照它操作。

---

## 0. 先看这五条

1. **1.2.55 已打包、尚未上传 GitHub（13:50 重打包）**
   - 新包：`757LVNAVPlus-win-1.2.55.zip`（1,016,458 B，**15 项**，比以往多带一份 `RELEASE_NOTES.md`，zip sha `C7F22731…`）。
   - `RELEASE_NOTES.md` = 1.2.55 发布说明（中英双语，建议 Pre-release）。**用户要求：只讲本版、不提旧版本号、不做新旧对比**；包内那份副本的 Package / zip SHA 两行写成「见 GitHub Release 页」（自引用哈希写不进自己），完整数值只在仓库源文件里。
   - `README.md` 已同步到 1.2.55（横向引导三条、关键默认值、安装目录结构含 `RELEASE_NOTES.md`、`Log.txt` 版本行、安全限值表、故障排查、已知残留）。
   - 上一发布定版：`757LVNAVPlus-win-1.2.54.zip`（旧说明在 `backup-v1.2.54/RELEASE_NOTES.md` 与 git 里）。
   - 包内 `win.xpl` 是 `1.2.55-EXPERIMENT+…+cdi2+seqfix`（11-29 13:0x 已实机一轮），与 `master` 和 `win.xpl.bak-fdturn` 字节一致。**机模里现在跑的不是它**，是分支 `tolix-turn` 的 `…+latchfix+turnhold`（12-02 22:08 部署，未飞行）。
   - `CHANGELOG.md` 顶部是 1.2.55 条目。
2. **当前机模版本 `+latchfix` 未飞行**。11-29 的两轮已验证 `+seqfix`（排序层干净、0 次 `NAV UNABLE RNP`、RF 弧 55 帧正常，§8.0）和 `+cdi2`（直航段收敛成立，§8.0a）。12-02 起的工作转到分支 `tolix-turn` 的 FD 转弯律：第一版 `+fdturn2` 06:2x「杆动了飞机不跟」（杆顶 25°、落弧外 0.33 NM，§8.0b）；第二版 `+fdturn3` 21:2x 弧跟踪好了（`rerr` ≤ 0.21 NM），但过 HC604 后**制导锁死在旧腿、航向冻在 159、到 HC307 不转弯**（§8.0c）；`+latchfix` 修好卡死，21:5x 实飞确认航向正常切到新腿，但**换腿时把还没转完的弯拆掉**（SUPAR→OKTUG，弧 42/58.8 切腿），出弯过冲 1.2°/0.19 NM（§8.0d）；`+turnhold` 22:08 部署、**未飞行**（§11）。
3. **改 cfg 必须在 X-Plane 完全退出之后**。插件的 `SaveConfig()` 会在退出/菜单回调里把内存中的旧配置写回文件，运行时改会被覆盖（1.2.48 已踩过）。
4. **git 状态（12-02 核对）**：已跟踪文件**全部提交**。`master` = `3fa0c54`「Release 1.2.55」（11-29 的 22 个改动都在里面）；当前分支 `tolix-turn` 在其上 2 个提交（`e9365b8` 第一版、`c60b633` 第二版 `+fdturn3`），**未合并**。`backup-v1.2.54/`、`.workbuddy/` 等仍未跟踪；**无 git remote、无 `gh` CLI、无 tag**，GitHub 发布只能手动或用 GitHub Desktop。
5. **最大技术债**：`src/cdu_reader.cpp`（活动航点排序层）**仍不在任何测试目标里**。12:07 把守门纯函数抽到了 `src/sequencing.h` 并加了 `757lvnv_sequencing_tests`（33 项），这是第一层覆盖；类本身（`buildSnapshot` / `finishScan` / `syncActiveFromAirnav`）仍只靠现场日志验证。

---

## 1. 项目概览与关键路径

插件是 FlightFactor 757/767 的外部制导增强层，通过 XPLM 插件 + 公开/已发布 dataref 工作，**不修改机模 SASL 或核心文件**。

| 用途 | 绝对路径 |
| --- | --- |
| 源码工作区 | `E:\757LVNAVPlus-CIFPNav` |
| 源码 / 测试 / 文档 | `src\`、`tests\`、`docs\` |
| 构建目录 / 产物 | `build\`、`build\dist\64\win.xpl` |
| 机模插件目录 | `E:\SteamLibrary\steamapps\common\X-Plane 12\Aircraft\Laminar Research\Boeing757-Full\plugins\757LVNAVPlus\64\` |
| 运行配置 | `E:\SteamLibrary\steamapps\common\X-Plane 12\Output\preferences\757LVNAVPlus.cfg` |
| 插件自身日志 | `E:\SteamLibrary\steamapps\common\X-Plane 12\Output\757LVNAVPlus.log` |
| X-Plane 主日志 | `E:\SteamLibrary\steamapps\common\X-Plane 12\Log.txt` |
| CIFP / 导航数据 | `X-Plane 12\Custom Data\CIFP\`、`Custom Data\earth_fix.dat`、`Custom Data\STSFF\navdata\` |
| 试验前完整备份 | `E:\757LVNAVPlus-CIFPNav\backup-v1.2.54\`（含 `MANIFEST.txt`） |

**使用前必做**：至少一部 CDU 停在 **LEGS** 页（优先右 CDU），否则插件扫不到航路，LNAV 增强不会生效。

---

## 2. 当前状态矩阵

| 对象 | 版本 / 值 | 校验 |
| --- | --- | --- |
| 发布包 | **`757LVNAVPlus-win-1.2.91.zip`**，1,093,960 B，16 项（含 `RELEASE_NOTES.md`） | zip sha `370A6C3D…ED1FB35`；包内 `win.xpl` = `A9BA445F…B816FF`（与 build/dist 一致）；根目录 `757LVNAVPlus/`、`64/win.xpl` 排第一，正斜杠路径；1.2.90 包也仍在根目录 |
| 源码包 | `757LVNAVPlus-src-1.2.91.zip`，513,352 B，**63 项** | sha `B62D39D8…1655697`；含 `src/navdata_cycle.h` 在内的当前源码/测试/文档/工具，根目录 `757LVNAVPlus-src/`；归档内 HANDOFF 为该 zip 生成前的副本 |
| 发布说明 | `RELEASE_NOTES.md`（中英双语 **1.2.79**，只写当前版本；包内副本的 Package/zip SHA 两行为占位） | 见 §12 |
| 源码版本串 | 工作区 / build / 机模：`1.2.91-EXPERIMENT+…+alphafilter+tightleadbank`（12-11 18:1x 构建并部署，§8.0ap，**待实飞**；含 1.2.87–1.2.90）。`1.2.80 +arcpathlaw` 未飞即回退（§8.0ab，tag `archive/arcpathlaw-1.2.80`）；1.2.81/82 归档在 tag `archive/1.2.82-abandoned` | `src/version.h` |
| `build/dist/64/win.xpl` | **`1.2.91-EXPERIMENT+…+alphafilter+tightleadbank`**，3,669,433 B（12-11 18:1x） | sha `A9BA445F…B816FF`；14 项导入（纯 UCRT + XPLM）、4/4 入口。发布包已重打 1.2.91（win sha `370A6C3D…ED1FB35`），包内 win.xpl 与本行一致 |
| 机模 `win.xpl` | **`1.2.91-…+alphafilter+tightleadbank`**（12-11 18:1x 部署，`A9BA445F…B816FF`，与 build/dist 双向 MATCH，**待实飞**）；上一版 1.2.90 备份 `win.xpl.bak-1.2.90`（`692A4100…B03D794CF`，**回退本次用它**），1.2.86 备份 `win.xpl.bak-1.2.86`，1.2.79 回退备份 `win.xpl.bak-1.2.79`。回退链首项 `win.xpl.bak-1.2.79`（`BCC09098…`，1.2.79），其次 `win.xpl.bak-1.2.82`（`1FC23DB4…240FB`）、`win.xpl.bak-starfix`（`7A5F5471…3BB45B`，1.2.81）、`win.xpl.bak-vsfeed`（`BCC09098…`）。其余：`win.xpl.bak-leadintercept`（`84672255…`，1.2.78）、`win.xpl.bak-arcrudder`（`B9EE6DE1…`，1.2.77）、`win.xpl.bak-rollinlead`（`A6A8B848…`，1.2.75）、`win.xpl.bak-leadhold`（`E6851925…`，1.2.76）、`win.xpl.bak-ruddercoord`（`65025BC1…`，1.2.74）、`win.xpl.bak-turnleadbank`（`350E0A97…`，1.2.73）、`win.xpl.bak-turnholdident`（`453C7601…`，1.2.72）、`win.xpl.bak-synthturn`（`4F657724…`，1.2.71）、`win.xpl.bak-shortleg`（`67D151E8…`，1.2.70）、`win.xpl.bak-xnetlatch`（`FC46E21E…`，1.2.69）、`win.xpl.bak-xtknet68`（`57A428DD…`，1.2.68）、`win.xpl.bak-xtknet`（`756D08CC…`，1.2.66）、`win.xpl.bak-1.2.63`（`6538EA10…`） | 路径 `Aircraft/Laminar Research/Boeing757-Full/plugins/757LVNAVPlus/64/` |
| 依赖 | 14 项导入：KERNEL32 + 12×`api-ms-win-crt-*` + `XPLM_64.dll` | 无 `libstdc++`/`libgcc`；4/4 入口（Start/Enable/Disable/Stop）存在 |
| 单元测试 | 分支：`683 / 48 / 37 / 25 / 27 / 12 / 58 / 45` = **935 项，0 失败**，`ctest` **8/8**（12-11 18:1x）；`master`：`367 / … / 33` = 542 | 8 个套件（`757lvnv_tests` 683、`757lvnv_cifp_tests` 37） |

机模目录共 **21 个文件**：当前 `win.xpl`（1.2.91）加 **20 个 `win.xpl.bak-*`**（本次新增 `bak-1.2.90`；12-04 18:02 换整包后旧链已清，见 §9），确认稳定后可清理。

---

## 3. 构建 / 测试 / 打包 / 部署 SOP

### 3.1 构建与回归

```bash
cd "E:/757LVNAVPlus-CIFPNav"
cmake --build build
cd build
for t in 757lvnv_tests 757lvnv_bank_tests 757lvnv_procedure_tests \
         757lvnv_procedure_route_tests 757lvnv_cdu_tests 757lvnv_cifp_tests \
         757lvnv_sequencing_tests; do
  printf "%-32s " "$t"; ./$t.exe 2>&1 | tail -1
done
ctest --output-on-failure
```

预期（`tolix-turn`）：`618 / 48 / 34 / 25 / 27 / 12 / 58 / 45 = 867`，`ctest` 8/8（`master` 为 `367 / … / 33` = 542）。

工具链是 **MinGW g++ (WinLibs UCRT)**。`CMakeLists.txt` 里对 `MINGW` 强制加了
`-static -static-libgcc -static-libstdc++`，这是 1.2.36 修 `Error Code = 1114`（DLL 初始化失败）的关键，**不要删**；MSVC 分支用的是 `CMAKE_MSVC_RUNTIME_LIBRARY`，对 GCC 无效。

### 3.2 打包（发布用）

```bash
cd "E:/757LVNAVPlus-CIFPNav"
rm -rf build/stage
cmake --install build --prefix build/stage
cp docs/CIFP_PROCEDURE_SOURCES.md docs/HANDOFF_DEEPSEEK_HARNESS.md \
   docs/VNAV_CONSTRAINT_FIX_1.2.22.md build/stage/docs/
```

`CMakeLists.txt` 的 install 只带 4 篇 docs，上面 3 篇要手动补（历史包一直如此）。1.2.55 起**还手动补 `cp README.md RELEASE_NOTES.md build/stage/`**（README 的目录结构里列了它）：源 `RELEASE_NOTES.md` 先按最终 zip 改好 Package / zip SHA，再写进 stage；**stage 里那份副本**的这两行换成「见 GitHub Release 页」占位（zip 装不下自己的哈希）。
然后用 Python `zipfile` 把 `build/stage` 全部文件写进 zip，**根目录固定为 `757LVNAVPlus/`**，
`64/win.xpl` 排第一，压缩级别 9。打完务必 `testzip()` 并核对 sha 与 `RELEASE_NOTES.md` 一致。
注意：在 Git Bash 里用 heredoc 写含 `\*\*` 的 Python 正则会被转义弄坏（`\*` 变 `/*`），这类改动用 Edit 工具直接改文件。

### 3.3 部署

1. **先确认 X-Plane 已退出**：`tasklist //FI "IMAGENAME eq X-Plane.exe"`；运行中 `win.xpl` 被占用，换不了。
2. 备份现有机模二进制：`cp win.xpl win.xpl.bak-<标记>`。
3. 复制 `build/dist/64/win.xpl` 过去，`sha256sum` 双向比对。
4. 校验版本串：`strings -n 10 win.xpl | grep -m1 "1\.2\."`。
5. **此时才改 cfg**（见 §0 第 3 条）。
6. 依赖/加载抽查：`objdump -p win.xpl | grep "DLL Name"`；把 `XPLM_64.dll`（在 `X-Plane 12\Resources\plugins\XPLM_64.dll`，**不在 X-Plane 根目录**）和 win.xpl 放到临时目录，把 `PATH` 砍到只剩 `C:\Windows\System32`，用 `ctypes.WinDLL`/`LoadLibraryExW` 验证能加载且 `XPluginStart/Enable/Stop` 3/3 存在。注意砍掉 PATH 后 `python` 也找不到了，要用绝对路径调用（本机 `C:\Users\GongQ\.workbuddy\binaries\python\versions\3.13.12\python`）。

---

## 4. 版本演进（1.2.36 → 1.2.55）

完整逐条记录在 `CHANGELOG.md`（约 25 个条目）。按主线归纳：

| 主线 | 版本 | 内容 |
| --- | --- | --- |
| **加载失败** | 1.2.36 | `Error Code = 1114` 根因是 MinGW 产物动态依赖 `libstdc++-6.dll`/`libgcc_s_seh-1.dll`；改静态链接 + 把全局 `std::ofstream` 改成 `XPluginStart` 内函数静态 |
| **航段排序与 RF 弧** | 1.2.37–1.2.40、1.2.43–1.2.46 | `seqfix` 已飞完的弧不重飞；`legseq` 索引不再被 AirnavDis/LEGS 页互斗；`leadmerge` 合并航路保留 FMS 跑道过渡前段；`rftrack` 不许跳过未飞完的弧；`cornerhold`/`flybyhold`/`synthfix`/`arcfull` 逐层修守门死锁、动态伪点、弧被砍断 |
| **转弯提前量与坡度** | 1.2.41、1.2.42、1.2.47–1.2.53 | `turnlead` 1.4、`bank20`、`arcradial → revertarc → arcfix → gain4`（径向坡度反馈，1.2.49 曾因双重修正过冲被回退）、`leghold` 换段瞬间冻结坡度、`turnhold` FMS 提前排序保护 |
| **文档 / 参数** | 1.2.54 | `lnav_bank_leg_hold_sec` 0.5、补全 README 的 4 个 route dataref、`LVNV_VERSION` 精简（状态窗标题原先 170+ 字符溢出） |
| **试验律（即 1.2.55 试验版，Pre-release）** | 1.2.55-EXPERIMENT | `rfstyle` 把 RF 段闭环切线律移植到普通 fly-by 弧 → `arcguard` 修左弧右猛抽 → `hold0/hold02` → `hold02r` 加 roll-out 钳制修震荡 → `noxtk` 删 xtk 控制链 → `cdi` 用 GPS CDI 补直航段收敛 |
| **1.2.55 定版** | 1.2.55 | `seqfix`（排序守门抽到 `sequencing.h`、ANP 口径、合成入航线）→ `cdi2`（CDI 收敛改成与距离无关的比例律）；已打包 `757LVNAVPlus-win-1.2.55.zip` |
| **FD 转弯分支（未合并）** | `tolix-turn` | `fdturn` 学 ToLiss 的 FD 主导路径转弯（`lnav_turn_mode=1`，22°、lead 1.0）→ `fdturn2` → `fdturn3` 加杆领先限幅 8°、lead 12 s、改出尾 5 s（按 FF757 实测滚转率） |

> 1.2.49 的教训：`guidance.cpp` 本来就用 `radialCorrDeg` 把径向误差加进目标航向，再往坡度里加一次就是**同一误差修两遍**，实机直接过冲。以后动弧上坡度必须先查已有前馈。
> 简化质点仿真区分不出参数优劣（模型缺弧退出交接），别拿它当调参依据，实机日志才是判据。

---

## 5. 当前生效配置（重点键）

完整文件见 `757LVNAVPlus.cfg`；字段说明在 `docs/CONFIG.md`。

| 键 | 当前值 | 作用 / 提示 |
| --- | --- | --- |
| `lnav_flyby_rf_lookahead_nm` | **1** | 试验律回圆修正的前视距离。**设 0 立即回到 1.2.54 的旧 fly-by 律**，不用换二进制 |
| `lnav_xtk_control_enable` | **0** | 关掉 xtk 在控制链的三处作用（拦截角 / L1 / 坡度项）。**设 1 恢复 legacy xtk 行为** |
| `lnav_cdi_converge_enable` | **1** | 直航段用 GPS CDI 温和收敛回航线。**设 0 = 纯航向保持**（横向偏移保持） |
| `lnav_cdi_converge_max_deg` | **6** | 收敛角上限（0–20°） |
| `lnav_cdi_converge_gain_deg_per_nm` | **10**（`+cdi2` 起，cfg 里缺键即默认） | 收敛角 = 增益 × CDI 偏差，与到点距离无关；偏差按 e 折距离 57.3/增益 = 5.7 NM 指数衰减。0.2 NM→2°、≥0.6 NM 顶到 6° 上限。**设 0 回到旧的 `atan2(0.65·cdi/距离)`「对准航点」律**（长航段几乎不收敛，12:4x 实机的问题）。嫌慢调 15–20，嫌摆调 5 |
| `lnav_bank_leg_hold_sec` | **0.2** | 换段 / 前馈掉落时冻结坡度目标的时长（0 关闭） |
| `lnav_bank_post_arc_xtk_suppress_sec` | **0** | 实验性门控，实测无效（命令来自拦截角不是 xtk 项），保留但关闭 |
| `lnav_bank_arc_radial_gain / damp / max_deg` | **4 / 6 / 4** | 弧上径向坡度反馈；`gain=0` 精确回到 1.2.48 行为 |
| `lnav_turn_mode` | **1**（分支 `tolix-turn`） | **1 = FD 主导的路径转弯（学 ToLiss）**：前馈按位置渐入渐出，转弯区在切点前 `lnav_turn_fd_roll_in_lead_sec`=12 s 打开；**0 = 旧前馈律**（17°/20°、lead 1.4 的行为） |
| `lnav_turn_fd_max_lead_deg` | **8**（`+fdturn3`） | FD 杆最多领先机翼 8°。**FF757 AP 的滚转率 ≈ 0.2°/s 每 1° 杆-坡度差**（06:2x 实测拟合），不限幅时杆领先 12–15°、顶在 25°，飞机滚到 25.7° 且落在计划圆外 0.33 NM。8° → 稳定 ~1.6°/s 滚转、杆刚好在前。0 关闭 |
| `lnav_turn_fd_roll_out_tail_sec` | **5** | 前馈在弧结束前 5 s 已归零（坡度滞后杆 ~5 s） |
| `lnav_turn_fd_k_track / _radial_lookahead_nm / _roll_in_sec / _roll_out_margin_deg` | **2.5 / 2.0 / 2.0 / 2.0** | FD 转弯律：切线航迹误差增益 / 径向前视 / 渐入秒数 / 改出余量 |
| `lnav_turn_bank_deg` / `lnav_turn_bank_high_deg` | **22 / 22**（分支；原 17 / 20） | 计划弧坡度 = ToLiss 稳态 22°；**必须低于 25° 限幅**，否则起转滞后拉不回来、飞机落在计划圆外 0.1–0.2 NM |
| `lnav_turn_lead_factor` | **1.0**（分支；原 1.4） | 1.0 = 与两航段相切的弧，即 ND 画的那条线 |
| `lnav_bank_rate_deg_s` | **3**（分支；原 6） | FD 杆 slew 速率，ToLiss 0→22° 约 8 s |
| `lnav_bank_max_deg` | **25** | 坡度硬限 |
| `cifp_procedure_route` | **1** | 启用 CIFP 程序合并 |
| `lnav_force_cdi` / `vnav_path_profile` | 0 / 0 | 关闭 |

> **12-02 核对实机 cfg**：上表「分支」各值已在文件里（`lnav_turn_mode=1`、bank 22/22、rate 3、lead 1.0、`roll_in_lead_sec=12`）；
> `lnav_turn_fd_max_lead_deg`、`lnav_turn_fd_roll_out_tail_sec` **不在文件里**，走缺省 8 / 5，即第二版的值，无需改。
> 换二进制时仍要查这张表：cfg 里的旧键值会覆盖新默认（1.2.55 发布版二进制没有 `lnav_turn_mode`，要完整复现 1.2.55 行为须把 lead / bank / rate 改回 1.4 / 17,20 / 6）。

---

## 6. 架构与关键代码位置

| 模块 | 文件 | 关键函数 / 职责 |
| --- | --- | --- |
| 插件入口 / 状态窗 / 坡度写入 | `src/plugin.cpp` | `XPluginStart/Enable/Stop`、`ComputeBankTarget()`、`BankLegHold` 调用、`WriteBankDirect()`、`ReadCdiInput()`、servo 日志格式（约 2510 行） |
| 导引核心 | `src/guidance.cpp` / `.h` | `computeLnav()`；**转弯锁存** `legStillAhead()`（约 551 行，起始于伪点的腿不锁存）；**RF ARC 分支有 `DO NOT MODIFY WITHOUT USER APPROVAL` 标记，未经用户同意不要动**；fly-by 弧分支、`FlybyArcDesiredTrueDeg()`、`ArcFeedForwardFallbackDeg()`、`ControlXtkNm()`、`GpsCdiConvergeDeg()`、`PostArcXtkSuppress`、`BankLegHold`、`ArcRadialBankCorrectionDeg()` |
| CDU 航路扫描 / **活动点排序** | `src/cdu_reader.cpp` / `.h` | `buildSnapshot()`、`finishScan()`、`syncActiveFromAirnav()`、`updateActiveFromScreen()` — 类本身**零测试覆盖**，风险最高 |
| 排序守门纯函数 | `src/sequencing.h`（12:07 新增，header-only） | `ActiveFixReached()`、`WaypointBehind()`、`ClampAdvancePastRfArcs()`、`RescanKeepIndex()`、`ProjectOnTrack()`；由 `tests/sequencing_tests.cpp` 覆盖（33 项，ZSHC 真实坐标） |
| 合成入航向滤波 | `src/guidance.h` `SyntheticInboundCourse` | 单点腿的入航线来自 FMS CDI 航向；>3° 跳变要持续 2 s 才采纳，进入转弯区后冻结到换段 |
| CIFP / 程序 | `src/cifp_parser.*`、`procedure_parser.*`、`procedure_route.*`、`route_reader.*` | RF 几何解算、`merge()` 保留 lead-in、CIFP 程序合并 |
| 数据结构 | `src/route_model.h` | `RouteWaypoint.synthetic`（动态伪点标记）、`RouteLeg.rfArc` 等 |
| 配置 | `src/config.h` / `.cpp` | 默认值、clamp、parse、`SaveConfig()`（**cfg 覆盖坑的来源**） |
| 坡度控制 | `src/bank_controller.cpp` | `ComputeBankCommandDeg()` |
| 版本 | `src/version.h` | `LVNV_VERSION` 同时用于日志与状态窗标题（保持短） |
| 测试 | `tests/guidance_tests.cpp` 等 7 个 | 纯函数单测；`cdu_reader.cpp` / `plugin.cpp` 的控制器无覆盖 |
| FD 转弯仿真 | `tools/fdturn_sim.py`、`tools/fdturn_sim_ff757.py` | 纯 Python 闭环仿真，后者带 FF757 AP 模型（滚转率 ≈ 0.2°/s 每度杆-坡度差）；只用于比定律，绝对值以实机为准 |

**LNAV / VNAV 范围标注（2026-12-06 起）**：`guidance.cpp/.h`、`plugin.cpp`、`config.h` 四个文件同时装着横向和纵向，各文件顶部都有一张「范围速查」表，函数入口处有 `==== LNAV 区 ====` / `==== VNAV 区 ====` 分界注释，`config.h` 用 `====== LNAV 区 ======` / `====== VNAV 区 ======` 划段。行号是 12-06 的快照（会漂），以符号名为准。

- **LNAV（横向，冻结）**：`computeLnav`（guidance.cpp 主体）、`ComputeBankTarget` / `WriteFdRoll` / `WriteBankDirect` / `WriteRudderCoord`（plugin.cpp）、`LnavResult`、`guidance.h` 上半的 FD 转弯律 inline、`config` 里 `lnav_*` / `rudder_coord*`。
- **VNAV（纵向，可改）**：`computeVnav` 与其 helpers（VnavTarget / SpeedTarget / 垂直剖面）、`ReadFdPitchBaseline` / `WriteFdPitch*`、`VnavResult`、`VnavProfileAngleForGs`、`config` 里 `vnav*`。
- **共享**：`Guidance::reset()`、`FlightLoopCallback` 的主循环骨架、`UpdateStatusFromResults`。改共享区等于两边都动，必须跑全量 `ctest`。
- 改纵向后固定动作：`cmake --build build && ./build/757lvnv_tests.exe`（必须仍 **637 项 0 失败**）+ `ctest` 8/8。横向断言变红就说明越界了。

---

## 7. 试验版 RF-style 律的设计（1.2.55-EXPERIMENT）

**核心公式**（`FlybyArcDesiredTrueDeg`，从 RF ARC 分支借来，RF 段本身一字未动）：

```
desired = radialNow + dir * (90 + clamp(atan2(radialErr, L), ±30°))
```

旧 fly-by 律是 `courseTrue + sign*(arcAngle + 1.5·asin(radialErr/R))`，等价形式但属于"固定时间表"；RF 律用飞机**当前径向**的切线，飞机偏出圆时会自动往圆心转。用户实机确认"转弯效果很好"，因此**保留这条律**，所有问题都在外围修。

外围的四道保护：

1. **Roll-out 钳制**（`hold02r`）：目标航向一旦越过出站航向就钳回 `nextCourseTrue`。修的是"90° 转角指令了 108°、随后满坡度回拉 → S 型震荡、ANP 7.99 NM"。
2. **arcguard**：`flybyArcActive` 只标记试验弧；前馈被方向一致性检查放弃时不落到 xtk 控制律，改用同号保守命令（`ArcFeedForwardFallbackDeg`）。RF ARC 段不受影响。
3. **`noxtk`**：把 xtk 从控制链三处（拦截角 / L1 / 坡度项）移除，因为历次右抽与震荡都源自 25° 固定拦截角与重构几何的 phantom xtk。**xtk 仍保留**用于日志、dataref、RNP/ANP 监控与 GPS CDI 源。
4. **GPS CDI 收敛**（`cdi`）：直航段用 FMS 自己的 CDI 偏差温和回航线，复用 `cdiFallback` 的 `atan2(gain·correction / dist)`，±6° 限幅；只在 `lnavXtkControlEnable=0`、非弧、非转弯区、且 **FMS CDI 航向与本航段差 <10°** 时启用（防换段跳到另一条腿）。

`navTargetMag` 与直坡控制都源自 `g_lnav.desiredCourseMagDeg`，所以改 desired 一次，两条输出一起生效。

---

## 8. 已知问题与风险

### 8.0aa 12-06 09:0x 用户「发生过早回正（弯还没转完就开始回正了）」→ `+rolloutremain`（改出按剩余转角，不按弧位置/时间）

用户实飞 1.2.78（`+leadintercept`）时报「弯还没转完就开始回正」。日志取自正在运行的 `Output/757LVNAVPlus.log`（v1.2.78，165 帧 servo，两处转弯：75.1° 与 90.3°）。

- **证据（NINAS 159.0 → 68.7，90.3° 左）**：`ro=1` 在 **arc 62.3/90.3** 就亮，当时 track 93.5、出航向 68.7 —— **还剩 24.8° 没转**；到 arc 83.9 时 `w=0`、bank −3.4、track 77.9，**差出航向 9.2°**，最后 9° 是直航段律补的。同一班第一个弯（75.1°）在 arc 0.8 处 `bankCmd` 从 −22 掉到 −12.9，也是改出窗过早 + FD lead 限幅所致。
- **根因**：改出窗按「计划转弯率 × 计划坡度 ÷ FD slew 率（3°/s）+ 5 s 尾巴」折算成弧度（本例 ≈19° + 6°），前提是**机翼卸坡和 FD 杆一样快**。FF757 实测卸坡只有 **1.0–1.2°/s**（本例从 arc 62 的 −25.5° 到 arc 84 的 −3.4° 用了约 22 s），于是窗口在还剩 25° 转角时就打开，`w` 一旦归零机翼只能靠直航段律收尾。
- **修复**（RF ARC 分支、`FlybyArcDesiredTrueDeg`、中段 `FdTurnArcBankDeg`、lead 律、rudder assist 均未动）：改出权重改由**剩余转角**驱动 —— `wg = clamp(|normalize180(outbound − track)| / knee, 0, 1)`，`knee = lnav_turn_fd_roll_out_err_deg`（默认 8°，钳到不超过半个弯）；`w = min(wIn, wg)`；`ro` 标志改为 `wg < 1`。落在弧后方的飞机 `wg` 保持 1（继续满坡度追），只有出航向进入 8° 内才按比例卸坡 —— 对任何卸坡速率的 AP 都是同一形状，不再依赖 slew 假设。参考航向仍在该点切到出航向，但跳变只有 knee（≤8°），不再是旧窗口那种 20°+ 的跳。
- **删除的键**：`lnav_turn_fd_roll_out_tail_sec`、`lnav_turn_fd_roll_out_margin_deg`（旧 cfg 里的仍能加载，仅忽略）。**新键** `lnav_turn_fd_roll_out_err_deg=8.0`（clamp [1,30]）。
- **日志**：servo 行新增 `rt=`（剩余转角，度），可直接核对 `w` 是否在 `rt≈8` 才开始掉。
- **回归**：helper 断言改写（knee 8°/半弯钳位、`wg` 比例、NaN 保坡度、权重 min）；`computeLnav` 新增三段：arc 70/90 且还差 30° → `ro=0`、`w=1`（正是这次实飞的失败点）；arc 85 还差 4° → `ro=1`、`w≈0.5`、参考=出航向；arc 89 还差 0.5° → `w<0.1`。guidance 634→**637**，全量 **886 项 0 失败**（637/48/34/25/27/12/58/45），`ctest` **8/8**。
- **构建**：12-06 09:1x `1.2.79-EXPERIMENT+…+leadintercept+rolloutremain`，3,656,909 B，sha `BCC09098…F99D79`，14 项导入、砍 PATH 3/3 入口可加载。**12-06 09:1x 已部署到机模**（X-Plane 已退出）：1.2.78 存 `win.xpl.bak-leadintercept`（`84672255…`），字节比对一致；实机 cfg 已把 `lnav_turn_fd_roll_out_tail_sec` / `_margin_deg` 换成 `lnav_turn_fd_roll_out_err_deg=8`（备份 `757LVNAVPlus.cfg.bak-rolloutremain`），代码里 21 个 `lnav_*` / 8 个 `rudder_coord*` 键与 cfg 完全对齐。
- **待验证（同航段）**：改出窗内 `w` 应保持 1.00 直到 `rt≈8`；弧末 `rt` 应 ≤2–3°（不再 9°）；`bankCmd` 在改出时不再从 −25 一步掉到 −20 又迅速归零；出弯后无反向补正。若仍早收 → `lnav_turn_fd_roll_out_err_deg` 加到 10–12；若过冲出航向 → 降到 6。



### 8.0ac 12-06 11:2x 用户「VS 没法跟上 REQ VS」→ `+alphaaoa+vsint`（1.2.81，11:5x 已部署，未飞行）

用户贴状态窗（`VNAV : PTH ACTIVE src=VNAV TAKEOVER targetAlt=30852 ft / reqVS=-2869 fpm vs=-2224 fpm`）问「reqVS 根据哪个算的、机模为什么跟不上」。日志 `Output/757LVNAVPlus.log`（实飞中，442 条 VNAV 行）给出完整证据链。

- **reqVS 的算法**（`guidance.cpp` 现值 2268–2289）：`reqVS = 剖面斜率 × GS/60 − pathDev/tau`（tau=1.5 min、偏差钳 ±1500 ft），接近速度限制点再乘减速软化、禁止正 VS、钳 ±4000。那一帧剖面 ~290 ft/NM（2.8°）× GS≈520 → ~−2500，`pathErr=+965` → −643，合计 −2869。
- **机模没"跟不上"**：`tgt=-0.68 legacyRead=-0.68`（FD 条就是我们写的），vs 与 tgt 在 96 个下降样本上相关 0.77，说明飞机在跟 FD 走。
- **真因一：前馈的迎角取自"平飞冻结值"**。旧律 `θ = bias + reqVS/(1.767·GS) + fb`，`bias`（≈α）只在 `|vs|<300` 学习，下降一开始就冻住 = **3.28°**（FL350 巡航值）。用 `α = θ − γ` 反解实飞：25,408 ft 处 α≈2.24°、17,875 ft 处 ≈2.38°，**差 ~1.0°**，按 820 fpm/° 就是 ~850 fpm 模型误差。
- **真因二：只有 P，没有积分**。静差 = 模型误差/(1+Kp) ≈ 850/1.6 ≈ **530 fpm**，观测 520–645。最能说明问题的一组数：剖面项 −2226、实际 vs −2224，而追赶项 643、缺的量 645 —— **追赶量被模型误差一分不剩地吃掉**，所以 `pathErr` 卡在 +965 ft（940→980，五分钟缓慢增大），一直平行于剖面飞。
- **修复 A（`+alphaaoa`）**：前馈改为纯运动学 `θ = γ_req + α`，`γ_req = asin(reqVS/60 / (GS·1.68781))`（asin 比 1.767 平直系数高 0.001°，可忽略）；α 读 `sim/flightmodel/position/alpha`（plugin.cpp 新增 ref + 状态，有效性要求 `0.2 < α < 25`、非地面、GS>60）。bias 降级为**兜底**：无 dataref、`vnav_takeover_alpha_ff=0`、或 |α − bias| > 4°（说明数据源坏了）时用回 bias，note 里标 `(bias)`。
- **修复 B（`+vsint`）**：`vnav_takeover_ki = 4e-5`（°俯仰 · fpm⁻¹ · s⁻¹，600 fpm 约 42 s 修 1°）、限幅 `vnav_takeover_i_max_deg = 2.0`；`|vsError| > 1200` 冻结（飞机还没响应），engage / level-off / release 清零。A 准了以后 I 基本不动，它管风、重量、FD 跟随误差这些 α 管不到的部分。
- **闭环仿真**（新增 `tools/vnav_vs_sim.py`，同场景：965 ft 高、α 2.2 vs bias 3.28、2.8–3.0° 剖面）：1.2.79 稳定在 vs −2500 / req −3096、`pathErr` 永久 +894；只加 A 或只加 B 都能把偏差收敛到 0（A 约 600 s、B 约 800 s，无过冲）；A+B 与 A 单独相同、积分稳定在 0 —— 与实机基线数字吻合，说明模型抓住了主要机理。
- **日志**：servo 行加 `pitch=`（真实姿态，此前只能反推）、`aoa=`、`g=`、`i=`；takeover note 加 `g=/a=/i=`。
- **回归**：guidance 637→**652**，全量 **901 项 0 失败**（652/48/34/25/27/12/58/45），ctest 8/8；新增 15 项（α 被采用、γ 形状、`alpha_ff=0` A/B、积分速率与限幅、粗差冻结与改平清零）。
- **构建/部署**：`1.2.81-…+rolloutremain+alphaaoa+vsint`，3,658,957 B，sha `7A5F5471…3BB45B`，14 项导入纯 UCRT、砍 PATH 4/4 入口。**12-06 11:5x 已装上机模**（替换前确认文件未被 X-Plane 映射），现役 1.2.79 备份为 `win.xpl.bak-vsfeed`（`BCC09098…`）。实机 cfg 只有 `kp/kd/bias_tau/max_pitch` 四个旧键，三个新键全部走默认，无需手改。
- **待飞检查点**：servo 行 `aoa=` 应在 1.5–3.5°、`g=` 与 `req` 匹配（`g ≈ req/(GS·101.3)`）；`tgt` 应比旧版低 0.5–1.2°；`i=` 应在 ±0.3° 内小幅漂移而不是顶到 2°；`pathErr` 应从三位数逐步收到 ±100 ft；若出现 `(bias)` 标记说明 α 没读到；若 vs 在 −2900 附近来回摆 >150 fpm，把 `vnav_takeover_kp` 降到 0.45 或 `vnav_takeover_ki` 降到 2e-5。


### 8.0ae 12-06 18:4x 用户「动」+「VNAV也动」→ 修 STAR 盘旋闭环与 A/B 语义反（1.2.82，未部署）

- **LNAV ① 弧完成释放**：`TurnHoldStillNeeded` 新增 `arcComplete` 参数（默认 false 兼容旧测试）；`computeLnav` 在弧末设 `arcCompleteLast_`，下一次 latch 判定用它强制释放旧腿，弧完成后不再被 Yoke 住，`base` 才能跟到新腿。加 1 条回归。
- **LNAV ② 防机头追逐：已按用户要求撤回**。`clampCourseError` 保持原样（仍钳到 `currentTrack ± 60°`）。原候选：stale base 差 >90° 时跳过钳位；另一候选：目标 3°/s slew（破坏 9 条现有用例）。两者均未留在代码里。若此后仍需解 NJ105 盘旋，只剩 ① 弧完成释放可用，需实飞验证。
- **VNAV A/B 语义反转**：`FindVnavTarget` 与剖面 `AltAtOrAbove`/`AltAtOrBelow` 的钳位写反（A 当 ceiling、B 当 floor）。现改为 **A=at-or-above=下限（alt−200）、B=at-or-below=上限（alt+200）**；FMS 显示 `5960A` 时 target ALT 10000 ft 才算满足，旧代码判反。改了 1 个旧测试的语义、新增 2 条 A/B 断言。
- **回归**：guidance 652→**656**，全量 **905 项 0 失败**（656/48/34/25/27/12/58/45），ctest 8/8。`tools/vnav_vs_sim.py` 基线重跑与各分支收敛值不变（A/B 语义在 C++ 侧，仿真器不覆盖）。
- **构建**：`1.2.82-EXPERIMENT+…+vsint+abfloorceil+starhold`，`build/dist/64/win.xpl` 3,658,445 B，sha `1FC23DB4…240FB`。**12-06 19:01 已部署**到机模：现役 1.2.81 备份 `win.xpl.bak-starfix`（`7A5F5471…BB45B`），新 win.xpl 与 build/dist 字节一致。

### 8.0af 12-09 21:3x 用户「回退v1.2.79」→ 整链回退（源码 + 机模）

- **触发**：1.2.82 实飞报「VNAV takeover 未启用」。日志全程只有 `ROUTE HOLD` / `MCP HOLD`，无 `VNAV TKO STBY` / `VNAV TAKEOVER`；最新 guidance `path 39640 ft here (dev -28520 ft)`，机高约 11120 ft。
- **根因**：§8.0ae 把 A 改成下限后，`BuildVnavProfile` 反推时 A 约束只做 `max(线性外推, alt−200)`，不再钉在标注高度；航线里 SNQ `5910A` 后接 `ZSNJ06 9700` 等后段爬升，反推把 ESBAG 处抬到约 42000 ft → `pathDev ≪ −500` → `beforeTod` 闩锁永不解除 → takeover 不进入。用旧语义复算同一航线当前位置 path ≈ 10772 ft、`pathDev ≈ +350`，可正常接管。
- **回退范围**：Git 仓库 HEAD 已 `git reset --hard 0c9b347`，源码/测试/文档全部回到 1.2.79 + 范围标注；`tools/vnav_vs_sim.py` 随 1.2.81/82 一起从仓库移除（开发仿真工具，不参与构建）。1.2.81/82 的旧提交打 tag `archive/1.2.82-abandoned` 保留，不丢历史。HANDOFF 保留全部诊断记录。
- **机模**：X-Plane 未运行；现役 1.2.82 先备份 `win.xpl.bak-1.2.82`（`1FC23DB4…240FB`），再把 `win.xpl.bak-vsfeed`（`BCC09098…`）还原为 `win.xpl`，`cmp` 字节一致，版本串确认 1.2.79。
- **重建/回归**：`build/dist/64/win.xpl` 3,656,909 B，sha `B77D5937…`；全量 **886 项 0 失败**（637/48/34/25/27/12/58/45），ctest 8/8。
- **已知遗留**：1.2.79 的 VNAV 仍有 VS 静差（§8.0ac），LNAV 切点附近「有些许震荡」（§8.0ab），STAR 盘旋诊断见 §8.0ad；这些在 1.2.81/82 中尝试修过，现均随回退撤下。实机 cfg 里 1.2.81/82 新增的 `vnav_takeover_alpha_ff/ki/i_max_deg` 会被 1.2.79 忽略，无需改动。

### 8.0ag 12-09 22:0x 用户「按这个组合开始改」→ `+arcdone+alphaaoa+vsint+vnavpseudo`（1.2.83，已部署待飞）

用户重读文档后指出两件事：① 飞进场（NJ105）绕圈，根因是 `base` 停在旧腿 SNQ→NJ112 的 244、当前腿 NJ112→NJ105 是 334，`corr=desired−base` 虚高到 +111°，`clampCourseError(maxError=60)` 又按当前航迹逐帧重算，目标跟着机头转；② VNAV 跟不住 FMS 剖面。

- **LNAV 根因确认**：`base` 来自 guideLeg 的 `routeCourseMag`（[guidance.cpp L1914]）；FMS 在 NJ112 前 6.31 NM 就想切 NJ105（1.2.82 日志 L2828/L2896），CDU reader 按 fix-ahead 压住，compromise latch 继续飞旧腿（[L758-L790]）—— 这本身是设计。致命的是弧末 `arcAngle >= absDelta` 时 desired 切 `nextCourseTrue`（[L1841-L1856]）叠加出航截获角，再被 `clampCourseError` 按机头 ±60 逐帧钳位（[L54-L60]、[L1904]）：真实目标超过机头 60° 时 bank law 看到恒 +60 → 满坡，飞机转、目标也转，形成一圈一圈的追逐。
- **`+arcdone`（只重放 1.2.82 归档 LNAV 部分，tag `archive/1.2.82-abandoned`）**：`TurnHoldStillNeeded(..., arcComplete)` 在弧到达远端切点后返回 false；弧完成帧清 `turnHoldValid_`；sticky latch 的 `ahead` 分支与**普通 latch** 都在 `arcCompleteLast_` 为真时拒绝再武装旧弯。归档版只守了 sticky latch，本次补上普通 latch。RF 分支、`FlybyArcDesiredTrueDeg`、中段 `FdTurnArcBankDeg`、roll-out 律均未动。
- **`+alphaaoa+vsint`（只重放 1.2.81/82 的 VNAV 安全半边，不带 A/B）**：前馈 `θ = γ_req + α`，`γ_req = asin(reqVS/60/V)`（`VsCommandToGammaDeg`）；α 读 `sim/flightmodel/position/alpha`（0.2–25°、非地面、GS>60），bias 降为兜底并在 note 标 `(bias)`。VS 误差积分 `ki=4e-5`、限幅 `i_max_deg=2`，`|vsError|>1200` 冻结，engage/level-off/release 清零。新 cfg 键 `vnav_takeover_alpha_ff / _ki / _i_max_deg`（Save 已写）。**A/B 语义保持 1.2.79 原样**；1.2.82 的 A/B 是 `path 39640 ft / dev −28520` 的直接原因，不重放。
- **`+vnavpseudo`**：`FindVnavTarget` / `BuildVnavProfile` 跳过 `placeholderIdent()`（`(500)`/`(520)` 等 FF757 伪点）。其 alt=50000 哨兵被当成约束时，反推剖面会读到 50025 ft（1.2.82 日志 L1048），1.2.79 同样存在。
- **回归**：guidance 637→**657**，全量 **906 项 0 失败**（657/48/34/25/27/12/58/45），`ctest` 8/8。新增：alpha 采用/γ 形状/alpha_ff=0 兜底（4）、积分速率/限幅/粗差冻结/改平清零（3）、`(500)` 哨兵（1）、弧完成 helper + NJ105 重投影场景（2）。回退证明：`alphaValid=false` → 精确 4 失败；积分更新关 → 精确 3 失败；伪点过滤删 → 1 失败；arcComplete 三处守卫关 → NJ105 场景 `base=90`（应为 19.1）失败。
- **构建/部署**：`1.2.83-EXPERIMENT+…+rolloutremain+arcdone+alphaaoa+vsint+vnavpseudo`，3,658,481 B，sha `E68404E4…D2C727`；X-Plane 未运行，已部署到机模（双向 sha MATCH、版本串确认、14 项导入纯 UCRT、4/4 入口），换下的 1.2.79 存 `win.xpl.bak-1.2.79`（`BCC09098…`）。实机 cfg 已有 `vnav_takeover_alpha_ff=1 / ki=4e-5 / i_max_deg=2`，无需手改。
- **待飞检查点**：NJ105 进近不应再绕圈，`base` 在弧完成后应跟到新腿（不再长时间 244）；VNAV 下降 `vs` 应逐步贴近 `req`，`pathErr` 从三位数收到 ±100 ft，servo `aoa=` 在 1.5–3.5、`g=` 与 req 匹配、`i=` 在 ±0.3° 内；若 `(bias)` 出现说明 α 没读到。若 VNAV 仍出现 40000 ft 级剖面，检查是否是别的伪点/后段爬升约束，不要重放 A/B。

### 8.0ap 12-11 18:1x 用户「NJ112 小半径九十度弧不圆」→ `+tightleadbank`（1.2.91，已部署待飞）

1.2.90 实飞 NJ112（90.2°、计划半径 1.5 NM、185 kt）日志：
- lead 窗口在进弧前把 track 从 243.9 转到 **267.7**（base 244.0，**提前 23.7°**），bank 19.1、lead bankCmd 22。
- 进弧后 `km=0.50`，bankCmd 22→14.3；`arc=32.3°` 时 `km=1.12`、bankCmd **6.5°**、bank 9.7°；desired 266.6 vs track 280.5（−13.9°），弧被拉平。
- bank 最低 **+6.5°**，没有变负；所以“未到出航向不允许反坡”的守卫不会触发，也修不了。

修复：`FdTurnTightLeadBankDeg`：`turnRadiusNm < 1.8` 且 `turnArcTotalDeg ≥ 75°` 时，lead 窗口的坡度上限为 **12°**（中段仍用完整 22°）；宽/高速弯、浅弯、RF 不变。新键 `lnav_turn_fd_tight_radius_nm=1.8`、`lnav_turn_fd_tight_lead_bank_deg=12`（0 关闭）。

- 回归：guidance 677→**683**，全量 **935 项 0 失败**（683/48/37/25/27/12/58/45），ctest 8/8。新增 6 项：tight 90→12、左转→−12、宽弯/浅弯/关闭/已低于上限→原值；回退证明：禁用 cap → 精确 2 失败。
- 构建：`1.2.91-…+tightleadbank`，3,669,433 B，sha `A9BA445F…B816FF`；X-Plane 退出后已部署（现役 1.2.90 备份 `win.xpl.bak-1.2.90`，`692A4100…B03D794CF`；14 导入、4/4 入口）。
- 发布包：`757LVNAVPlus-win-1.2.91.zip`（1,093,960 B，16 项，zip sha `370A6C3D…ED1FB35`，包内 win.xpl = `A9BA445F…B816FF`）、`757LVNAVPlus-src-1.2.91.zip`（513,352 B，63 项，sha `B62D39D8…1655697`）。
- 待验：NJ112 lead 阶段 bankCmd 上限应约 12°、进弧 track 提前量约 12–13°（原 24°）；中段 bank 应回到 18–22°，不再出现 6.5° 平段。若仍偏外/偏内，调 `lnav_turn_fd_tight_lead_bank_deg`（10–15）或半径阈值；RF 应逐位不变。

### 8.0ao 12-11 15:5x 发布包 1.2.90（win + src）

- `757LVNAVPlus-win-1.2.90.zip`：**1,093,301 B，16 项**，zip sha `91B44995…ADD78DD0`；根目录 `757LVNAVPlus/`，`64/win.xpl` 排第一；包内 `win.xpl` 3,668,921 B、sha `692A4100…B03D794CF`（与 `build/dist` 一致）、版本串 1.2.90；含 README / CHANGELOG / RELEASE_NOTES / LICENSE / NOTICE / THIRD_PARTY / docs/ / licenses/。
- `757LVNAVPlus-src-1.2.90.zip`：**511,667 B，63 项**，zip sha `DEEACFA4…B3F2534`；根目录 `757LVNAVPlus-src/`，含 `src/`、`tests/`、`docs/`、`tools/`、`CMakeLists.txt`、`HANDOFF.md`、`RELEASE_NOTES.md`、`.gitignore`；已核对 `src/navdata_cycle.h`（新增、未提交）在内的文件都在包内。
- 打包方法：`System.IO.Compression.ZipArchive` 逐项写入（正斜杠路径），`64/win.xpl` 显式排第一；已用 ZipFile 解出 `64/win.xpl` 并与 `build/dist` 双向 sha 比对。
- 包内 `RELEASE_NOTES.md` 的 zip SHA 行是“打包后公布”，实际 zip sha 以上面两行为准（避免自引用哈希）。

### 8.0an 12-11 15:4x 用户「VNAV 升降舵上下震荡」→ `+alphafilter`（1.2.90，已部署待飞）

**证据**（1.2.86 日志，172 条 `VNAV servo`）：
- `tgt` 有 10 次 ≥1.5° 的阶跃，其中 6 次是 **3–4.7° 方波**：`5.29→1.53→6.12`、`4.74→1.02→5.42`、`5.92→2.62→7.23`；每次都和 `aoa=6.49↔2.52` 同步。`out` 每步被限到 1–1.4°，但持续跟随方波，表现为升降舵上下震荡。
- 另有一段交权台阶：`VNAV TAKEOVER → ROUTE/MCP（MCP limited）→ VNAV mode not detected`，`tgt 7.23→0`、`out 4.08→−0.31→−2.03`（−4.39°）。**本次按用户「只做这个」未改交权**。
- 结论：主因是实测 α 前馈硬切换（掉点/恢复 4° 级），不是升降舵伺服；交权台阶是次要的、只在低高度出现。

**实现（仅 VNAV）**：
- `computeVnav` 的 α 前馈：一阶低通 τ=1.5 s，再对有效 α 加 **0.5°/s 斜率限幅**；α 低于冻结 bias 时视为掉点，**保持最后有效值并缓慢向 bias 衰减**，不再瞬间把机头拉下；首个有效样本直接初始化（无瞬态）；`releaseVnavTakeover`/`reset` 清滤波状态。
- `VNAV TAKEOVER` 日志的 `a=` 现在是滤波后的有效 α，可直接看斜率；`aoa=`/`bias=` 不变。
- 无新增 cfg 键；LNAV 未动。

**回归/回退**：
- guidance 671→**677**，全量 **929 项 0 失败**（677/48/37/25/27/12/58/45），`ctest` 8/8。
- 新增 6 项：首样本 5.5 初始化；掉到 1.0（低于 bias）后仍 >4.5；每步 ≤0.5°；恢复到 5.5 也是每步 ≤0.5°。
- 回退证明：把 `alphaUsed` 改回生 α → 精确 3 项（hold/两次 slew）失败。

**构建/部署**：
- `1.2.90-EXPERIMENT+…+shorttitle+alphafilter`，3,668,921 B，sha `692A4100…B03D794CF`；X-Plane 退出后已换装（双向 sha MATCH、版本串、14 导入、4/4 入口）。现役 1.2.86 备份 `win.xpl.bak-1.2.86`（`4E81B29D…05769B21`）。本版同时包含 1.2.87 `+navcycle`、1.2.88 `+navpreload`、1.2.89 `+shorttitle`。

**待飞检查**：
- VNAV TAKEOVER 日志 `a=` 每秒变化应 ≤0.5°；`tgt` 不应再出现 3–4° 的单帧阶跃；升降舵不应再随 α 掉点上下摆。
- 若仍有震荡，重点看是否发生在 `TAKEOVER ↔ ROUTE/MCP ↔ not detected` 交权瞬间（本次未改），需要下一版做无扰交权/去抖。
- 启动日志应同时看到 `navdata index preloaded in ... ms` 和短标题 `v1.2.90`。

### 8.0am 12-11 15:2x 用户「把这个标题改简短」→ `+shorttitle`（1.2.89，构建完成未部署）

截图显示状态窗首行把完整 `LVNV_VERSION` 打出来，变成
`757 LNAV/VAV Plus v1.2.86-EXPERIMENT+destakeover+...`，占满整行。

- **实现**：`ShortVersion()` 缓存 `LVNV_VERSION` 第一个 `-` 之前的部分；`DrawStatusWindow` 首行用 `snprintf("%s  v%s", LVNV_NAME, ShortVersion())`，现在只显示 `757 LNAV/VNAV Plus  v1.2.89`。窗口标题 `XPLMSetWindowTitle` 本来就是 `LVNV_NAME`，未改。
- **保留完整串**：启动日志 `starting`、About 日志、插件描述仍用完整 `LVNV_VERSION`，排查时还能看到所有实验标签。
- **回归**：纯 UI 字符串，无行为变化；全量 **923 项 0 失败**、`ctest` 8/8。
- **构建**：`1.2.89-EXPERIMENT+…+navpreload+shorttitle`，3,668,409 B，sha `2DAA3AE9…F5A382B`；**X-Plane 运行中未部署**，1.2.87/1.2.88 也仍待部署，本版一并包含。退出后一次换装，现役 1.2.86 备份 `win.xpl.bak-1.2.86`。
- **待验**：状态窗首行应为 `757 LNAV/VNAV Plus  v1.2.89`；完整实验串只在 `Output/757LVNAVPlus.log` 的 starting 行和 About 日志里。

### 8.0al 12-11 15:2x 用户「扫航点时会有些许卡顿」→ `+navpreload`（1.2.88，构建完成未部署）

**实测根因**（与插件同一份 `nav_database.cpp`、同一组实机文件）：
- 首次航线解析 **793 ms**：`ensureIndex()` 同步读 Waypoints 9.6 MB/311,409 行、Navaids 0.8 MB/12,628、Airports 3.6 MB/55,879，建 ~38 万条索引并排序 ≈406 ms；随后对 FF757 索引找不到的 ident 扫 `earth_fix.dat` 15.4 MB/240,645 行 ≈387 ms。
- 第二次解析 **0.00 ms**；每个新的“两库都没有”的 ident 还会再触发一次 ~387 ms 的 earth_fix 全扫。
- 调用链在主线程：`RouteReader::refresh()` → `rebuild()` → `CduRouteReader/CifpProcedureDatabase` 的 `nav_.resolve()`；CDU 扫完 LEGS 页时正好触发，所以表现为“扫航点时卡一下”。

**修复**：
- `NavDatabase::preload()`：一次读入 Waypoints/Navaids/Airports + `Resources/default data/earth_fix.dat`，合并成一条有序索引；上限 600k→**700k**（~11 MB）。删除 `scanEarthFix()`；`resolve()` 只做二分查找，不再碰文件。
- `CduRouteReader::preloadNavData()`、`CifpProcedureDatabase::preloadNavData()`、`RouteReader::preloadNavData()` 逐层委托；`XPluginStart` 在 `bind()` 后调用，并记录 `navdata index preloaded in %.0f ms`。
- 基准：单个索引 preload **666 ms**，之后首次航线解析 **0.19 ms**，第二次 0.00 ms。注意 CDU 与 CIFP 各有一个 `NavDatabase`，启动时各建一份（~666 ms / ~11 MB），合计约 **1.3 s / 22 MB**，都在插件加载期；飞行循环内无文件 I/O。后续可做共享索引再减半。
- 无新增 cfg 键。

**回归/回退**：
- cifp 34→**37**，全量 **923 项 0 失败**（671/48/37/25/27/12/58/45），`ctest` 8/8。
- 新增测试：临时根目录写 Waypoints/Navaids/Airports/earth_fix 各一行，`preload()` 后解析 earth_fix-only ident（EFIX1）+ 普通航点 + 机场，三者都必须命中。
- 回退证明：注释 `addEarthFixRows()` → 精确 1 项失败。

**构建/部署**：
- `1.2.88-EXPERIMENT+…+navcycle+navpreload`，3,667,557 B，sha `66FA1B37…1DCEF1D93`；**X-Plane 运行中，未部署**。1.2.87 也仍待部署，本版包含 `+navcycle`；退出后一次换装，现役 1.2.86 备份 `win.xpl.bak-1.2.86`。
- 改动前代码已备份：`757LVNAVPlus-src-1.2.87-preindex.zip`（499,580 B，62 项）+ `757LVNAVPlus-uncommitted-1.2.87-preindex.patch`（152,718 B）。

**待验**：
- 启动日志应出现 `navdata index preloaded in ... ms`（预计 600–800 ms）；随后第一次 LEGS 扫描不应再有 ~0.8 s 卡顿，`resolve` 日志级别无新增文件访问。
- 若 `earth_fix.dat` 缺失，索引不含它，行为退回“找不到即忽略”，不会在飞行中补扫（有意）。
- 内存增加约 4–5 MB（earth_fix 条目），总索引约 11 MB。

### 8.0ak 12-11 15:1x 用户「加一个显示当前导航数据周期的功能」→ `+navcycle`（1.2.87，构建完成未部署）

- **数据源**：FF757 路线/高度实际使用的 `Custom Data/STSFF/navdata/cycle_info.txt`；回退 `Custom Data/cycle_info.txt`，再回退 `Resources/default data/cycle_info.txt`。当前实机三处均为 **AIRAC 2612（26/NOV/2026 - 23/DEC/2026）**。
- **解析**：`src/navdata_cycle.h` 纯函数 `ParseNavdataCycleInfo(text)`：从 `AIRAC cycle    : 2612` 取 4 位周期，从 `Valid (from/to): ...` 取有效期并去空白；兼容 CRLF；若第一行缺失，可从 `Valid for AIRAC cycle 2612 ...` 兜底。找不到返回空。
- **显示**：状态窗标题/副标题下新增 `NAVDATA : AIRAC 2612  26/NOV/2026 - 23/DEC/2026  [FF757 STSFF]`；窗口高度 380→400 px，避免新增行压到菜单提示。日志启动时写同样一行；找不到时状态窗显示琥珀色 `NAVDATA : cycle info not found`，日志写 `navdata: cycle info not found (...)`。
- **回归**：guidance 667→**671**，全量 **920 项 0 失败**（671/48/34/25/27/12/58/45），`ctest` 8/8。新增 4 项：CRLF 样例的 cycle/valid、空文本保持空、`Valid for AIRAC cycle` 兜底。回退证明：`ParseNavdataCycleInfo` 强制返回空 → 精确 3 失败。
- **构建**：`1.2.87-EXPERIMENT+…+ktrackseg+navcycle`，3,658,903 B，sha `28ADEB5E…AFF7C42A`。**X-Plane 运行中，未部署**；退出后按 §3.3 换装，现役 1.2.86 备份 `win.xpl.bak-1.2.86`。
- **待验**：插件启动日志应出现 `navdata: AIRAC 2612 (26/NOV/2026 - 23/DEC/2026) [FF757 STSFF]`；状态窗 NAVDATA 行与之一致；换导航数据周期后重启应自动更新，无需改 cfg。

### 8.0aj 12-10 22:3x 用户「按分段方案改 cfg 到1.4 + 替换」→ `+ktrackseg`（1.2.86，已部署待飞）

接 NJ112 90.2° 弯的 S 形（§8.0ah 之前的诊断）：入口 `arc=2°` 时 track 已比切线快 19.4°，坡度 20.4°，FD 8° 限幅下限 12.4°；中段原始目标 `22 + kTrack×(−19.4)`：k=2.5 → −26.5°（左卸到 −2.4°）、k=1.5 → −7.1°（仍低于下限，仍左修）、k≈0.5 → 12.3°（刚好不触发左指令）。所以按用户要求做**分段**：入口低增益、后段回到主增益。

- **实现**：guidance.h 新纯函数 `FdTurnBankKTrackAt(entryK, mainK, arcDeg, totalDeg)`：弧前 22% 用 entry，22%–44% smoothstep 过渡到 main，之后 main；total≤1 或 NaN 时直接用 main。plugin.cpp 中段分支用它算 kTrack 再传给 `FdTurnArcBankDeg`（**本体未动**，符合红线）；lead/roll-out 窗口仍用主增益。servo 行加 `km=`（非中段为 0）。
- **cfg**：新键 `lnav_turn_fd_k_track_entry=0.5`（默认 0.5，0–4）；实机 `lnav_turn_fd_k_track` 由 2.5 改为 **1.4**（用户指定）。两键已写入实机 cfg（X-Plane 已退出）。
- **回归**：guidance 662→**667**，全量 **916 项 0 失败**（667/48/34/25/27/12/58/45），`ctest` 8/8。新增：90° 弧 arc 0/20° 为 0.5、30°≈0.97、40°=1.4、total=0 用主增益。回退证明：`FdTurnBankKTrackAt` 强制返回 main → 3 个入口/过渡检查精确失败。
- **构建/部署**：`1.2.86-EXPERIMENT+…+vnavrwy+ktrackseg`，3,660,066 B，sha `4E81B29D…05769B21`；X-Plane 退出后已换装（现役 1.2.85 备份 `win.xpl.bak-1.2.85`，`15E62E27…68A40B82`；双向 sha MATCH、版本串、14 导入、4/4 入口）。
- **待飞检查点**：NJ112 弯不应再出现“先右、再左卸、再右”的 S；servo `km=` 应在 `arc≈2°` 为 ~0.50，`arc≈30°` 约 0.97，`arc≈40°` 后 1.4；bankCmd 不应在弧前 1/3 变负。若仍有左修，把 `lnav_turn_fd_k_track_entry` 降到 0.3–0.4；若弧跟不住/偏外，把 entry 或主增益加回 1.6–2.0。1.2.85 的 `+shallowlead`/`+vnavrwy` 也随本版生效，PD302 与 VNAV 剖面一并验证。

### 8.0ai 12-10 22:2x 用户「5910FT vs 目标10000FT，应该是跑道开始反推」→ `+vnavrwy`（1.2.85，已部署待飞）

用户选中 §8.0ah 之前关于 `BuildVnavProfile` 的段落，确认「应该是这个问题，应该是跑道开始反推」。ZSNJ 航线在跑道后有复飞段：`FF06 1810 -> ZSNJ06 9700 -> NJ411 3940 -> NJ412 4930 -> NJ116 5910`；旧代码 `cs.back()` 取 NJ116 5910 作终点，反推时 `ZSNJ06 9700` 把整条剖面抬高（FL200 日志 `path 41398 ft`、-340 ft/NM），`beforeTOD` 一直保持，VNAV 不下降；SNQ 的 `5910A` 只是下限，不是目标。

- **修复**：`BuildVnavProfile` 在收集到的前向约束里找**最低已发布高度**（同值取最后一个，即跑道/进近终点），`cs.resize(endPos+1)`，复飞段的高高度约束不再参与反推；没有复飞（最后一个就是最低）时行为不变。飞机后方“已过精确约束”锚点仍保留。
- **未动**：A/B 语义仍是 1.2.79 的 A=ceiling/B=floor；1.2.82 的 A=floor 当时导致 42,000 ft 的真正原因是复飞终点，现在虽已移除，但 A=floor 是否正确要单独对照 FMS 路径再定。
- **回归**：guidance 660→**662**，全量 **911 项 0 失败**（662/48/34/25/27/12/58/45），`ctest` 8/8。新增：ZSNJ 复飞航线（NJ112 前 10 NM、9,000 ft）必须走 FF06 锚定剖面而不是 ROUTE HOLD。回退证明：注释掉 `cs.resize` → 精确 2 失败。
- **构建/部署**：`1.2.85-EXPERIMENT+…+shallowlead+vnavrwy`，3,659,505 B，sha `15E62E27…68A40B82`。X-Plane 退出后已换装：现役 1.2.83 备份 `win.xpl.bak-1.2.83`（`E68404E4…D2C727`），新文件与 `build/dist` 双向 sha MATCH、版本串确认、14 项导入纯 UCRT、4/4 入口；实机 cfg 补 `lnav_turn_shallow_lead_factor=1`。1.2.84 从未单独部署，本版包含 `+shallowlead` 和 `+vnavrwy`。
- **待飞检查点**：FL200/巡航时 `path` 应比 1.2.83 低约 3,800–4,000 ft（ZSNJ 例子），`beforeTOD` 应在正常 TOD 解除并进入 VNAV PATH/TAKEOVER；SNQ 的 5910A 不应把目标压到 5,910（它是下限）。若剖面仍偏高，先看 `path` 终点是不是别的复飞/后段约束；不要直接重放 A=floor。

### 8.0ah 12-10 22:1x 用户「PD302 疑似提前切」→ `+shallowlead`（1.2.84 未单独部署；随 1.2.85 部署）

实飞 1.2.83 日志（`Output/757LVNAVPlus.log`，PD302 段 L603–L712）：PD302 是一个 29.8° 右弯，`tan=0.7 NM`；转弯区在 **2.1 NM** 外就打开（`tz=1`），距点 1.2 NM 时坡度 17.3°，切点 0.7 NM 时 22.2°、track 273（已转 14°）；FMS 在 0.7 NM 时把 PD302 切到 PD307（L660），guidance 的 latch 一直保持 `base=258.9` 到弧完成（L712）才切 288.7——**不是 CDU/制导提前切，提前的是 FD 滚入**。

- **根因**：22° 坡在 1.6°/s 有效滚转率下要 16.75 s（约 1.2–1.4 NM）；30° 弯的切点只有 0.7 NM，所以飞机必须在切点前压坡，滚转过程中机头已经转过去，切点处就内切（rerr 仅 −0.10 NM，但视觉明显）。
- **修复**：`absDelta <= kShallowTurnMaxDeltaDeg`（45°）时，把**名义**提前量封顶到计划切线距离：`capSec = tangent / GS × lnav_turn_shallow_lead_factor`（默认 1.0，0 关闭）；`leadSec`、`leadNm`、`leadDeg`/`rollInDeg` 全部用封顶后的值，权重仍在 zone 边界从 0 起。反坡保持自己的更长提前量；入口截获仍可从封顶基数延长（≤2×），不饿死大偏差进近。90° 弯：切线（250 kt 时约 2.25 NM）> 名义提前量 1.19 NM，`min()` 不生效，**行为完全不变**。
- **回归**：guidance 657→**660**，全量 **909 项 0 失败**（660/48/34/25/27/12/58/45），`ctest` 8/8。新增：30° 弯在 1.8 NM 处，cap 关时 `turnZone=1`、cap 开时 `turnZone=0`；90° 弯同距离仍 `turnZone=1`。回退证明：关 cap → 30° 用例精确 1 失败。
- **构建**：`1.2.84-EXPERIMENT+…+vnavpseudo+shallowlead`，3,658,993 B，sha `8C0C97F6…9C996393`。**未单独部署**：随后并入 1.2.85（§8.0ai）一起换装；实机 cfg 已补 `lnav_turn_shallow_lead_factor=1`。
- **待飞检查点**：PD302 的 `tz` 应从 2.1 NM 收到约 1.5 NM；切点坡度约 16–18°（不再 22°），切点 track 进入转弯约 5–8°（不再 14°）；绿线仍贴洋红，允许浅弯切点附近略偏外。90° 弯的 `tz`、切点坡度、`base` 时序应与 1.2.83 完全相同。若浅弯切点坡度太浅/出弯偏外，把 `lnav_turn_shallow_lead_factor` 加到 1.2–1.5；若仍内切，降到 0.8。

### 8.0ad 12-06 18:1x 用户「飞进场时有问题」→ 诊断：NJ105 前整圈盘旋，未改码

用户贴 ND 截图（TRK 266、NJ105 172°/5.9 NM、VOR L1 115.75/DME 13.5，紫线画圈）。
实机日志 `Output/757LVNAVPlus.log` 1.2.81 段完全对应：飞机在 NJ105 前绕了**一整圈**
（航迹 317→307→316→…→199→183→176→…→195→200→210→226），`bankCmd` 多帧顶 ±24–25°，
`xtk` 卡 +5 NM / −5 NM 不收敛，`corr` 顶 ±30° 限幅，`net=1`（xtk 安全网锁存）。

- **直接触发点**：3262 行 `CDU active from page 1: 1 (NJ112) -> 2 (NJ105)`；3286 行起异常。
  FMS 序列 NJ112→NJ105 与盘旋开始相隔 24 行。
- **指令 99° 跳变**：3164 行 `course` 从 355.2 瞬跳到 256.4，`bankCmd` 从 +6.8 → −25.0。
  这是 fly-by 弧结束后 `desiredTrue` 从弧切线切到 `nextCourseTrue`(≈256) 的瞬间；
  飞机当时在 316°，于是收到 60° 左转的满坡度指令。
- **`base` 死守旧腿**：`base=244` 是上一条腿 SNQ→NJ112 的磁航向（真 237.9°+磁差）；
  当前该飞 NJ112→NJ105（真 328°/磁 334°）。`corr = desired − base` 因此虚高到 +111°，
  而 `clampCourseError(maxError=60)` 又把 desired 钳在 current±60°，形成「目标跟着机头转」的
  追逐闭环——飞机转、desired 跟着转，永远差 60°，于是一直盘旋。
- **序列错位**：3286 行 `active=2 next=3 leg=2` 时 `base` 才更新到 334，但此时飞机已偏
  `xtk=−4.87 NM`、`corr=−74°`、`fmsDot=+7.5`（CDI 满偏），重新进入同一闭环。
  3262 行的序列前，2985/3042 行已有两次 `CDU active sync held (fix ahead)` NJ112 停留。
- **未改码**（本次只诊断）。候选修法：① `TurnHoldStillNeeded` 的 `kTurnHoldMaxRadiusFactor=2.5`
  在进近大转弯（90°、radius≈1.8 NM、maxDist≈4.5 NM）下把 hold 拖到弧结束之后，
  应加「弧已完成（arcAngle≥absDelta）即释放」条件；② 弧结束切 `nextCourseTrue` 时对
  `desired` 做 slew 限幅（如 3°/s），避免 99° 瞬跳；③ `clampCourseError` 在进近段收紧到
  30–40°。需在仿真器复现后再定。
- **与 A/B bug 的区别**：`5910A`/`9700` 那条是 VNAV 剖面语义写反（见上一轮），本次是 LNAV
  序列/弧结束瞬间的航向跳变，两者独立。

### 8.0ab 12-06 10:2x 用户「有些许震荡」→ 试做 `+arcpathlaw`（1.2.80），**未飞即按用户要求回退**

用户实飞 1.2.79 后反馈「有些许震荡」。日志（40.6/49.3/58.8/74.0° 四个弯）显示同一型失败：每个弯先正常压到 ~21°，**到切点附近坡度命令掉到 ~0、机翼卸到 ~3°**，随后命令顶限幅把坡度拉回 25.9°（49° 弯：`bankCmd +22 → +15.5 → +1.1 → +25`，`bank +21.4 → +3.3 → +25.9`）。

- **根因判断**：中段律把「切点误差」和「径向 look-ahead 修正」放在同一个 2.5 °坡度/°误差 的增益上。提前起转本来就会让机头领先切点 4–8°，这个领先被 2.5 倍放大成「少压 10–20° 坡」，配上 FD 杆 8° 限幅、1.2°/s 的卸坡速率 → 路径误差变大 → 律再要满坡 → 极限环。
- **1.2.80 的做法**（commit `8f9aa1b`）：`lnav_turn_fd_k_track` 2.5 → **0.5**（只阻尼航向），路径交给已有的带速率阻尼的径向项（8°/NM、8 阻尼、6 限幅）；`FdTurnArcBankDeg` 拆成「阻尼项 + 径向项」，`LnavResult.turnPathAngleDeg` 暴露 look-ahead 分量避免叠加。仿真器 `tools/fdturn_sim_ff757.py` 跟随；弧坡度 12 → 22° 单调，代价是**弧外偏差 0.11–0.14 NM**（RNP 2 NM 下可接受）。
- **未飞、未部署**：只构建过（`8B290D55…`，3,657,557 B，893 项测试 0 失败）。同航段实飞验证没做，用户即要求「回退成 1.2.79」。
- **回退内容**（commit `273beb6`，revert `8f9aa1b`）：源码/文档/测试全部回到 1.2.79 状态，`git diff 3b88ef1` 为空；重建产物 3,656,909 B，与机模 1.2.79 **只差 6 个字节**（链接器时间戳/构建 ID），代码段一致；14 项导入、637 checks 0 失败、ctest 8/8。1.2.80 的工作留在 tag `archive/arcpathlaw-1.2.80`。
- **要点**：机模一直是 1.2.79，本次没换装；实机 cfg 的 `lnav_turn_fd_k_track=2.5` 正是 1.2.79 的默认，不需要改。若哪天要重试这个方向，`git checkout archive/arcpathlaw-1.2.80 -- src/` 后必须把 cfg 的 k_track 改成 0.5（否则旧值覆盖新默认），并注意弧外偏差。

### 8.0z 12-06 用户实飞 1.2.77 后「依然飞出去」→ `+leadintercept`（lead 窗同向 intercept 收敛 + Save 补 arc 键）
用户实飞 1.2.77（`+arcrudder`，cfg `rudder_coord_arc_k=0.4`/`rudder_coord_arc_max=0.15` 生效，RUDDER 日志 assist 符号/限幅核对正确）后仍报 NINAS→LASAM 90.3° 左弯 ND 绿色预计弧大幅偏东。日志 `.workbuddy/log-1206-arcrudder-tuned.log`（1169 行，v1.2.77）证据链：

- **lead 窗 intercept 停滞**：lead 开启时 track 179.5 vs 入航向 159（~20° 拦截误差未收敛）、xtk −0.16；1.2.77 lead 律为纯 schedule+hold（`FdTurnLeadInBankDeg`），bankCmd 随 w 只到 −12，拦截停滞 → 飞机在切点后才穿过入航线：切点 xtk +0.09 NM、外漂角 ~8°。
- **弧中无法回收**：rerr 单调 +0.07→+0.66 NM、bank 整弯钉 −25.7；中段 tangent 参考随飞机自身 radial 外移，track 误差仅 ~4°，径向环吃不满。
- **assist 非主因**：反应量 0.4·w·rerr，深坡时被总限幅 0.25 压到有效 −0.09（raw −0.16），符号/限幅均正确，未动。
- **次生 bug**：config.cpp Save 不写 `rudder_coord_arc_k/arc_max`（Load 有），每次退出 X-Plane 即丢调参（本次部署前 cfg 已丢，已补回）。

- **修复**（RF ARC 分支、`FlybyArcDesiredTrueDeg`、中段 `FdTurnArcBankDeg`、roll-out 律均未动）：① guidance.h 新纯函数 `FdTurnLeadInterceptDeg(trackErr, arcBank, kTrack, maxExtra)`：仅当 `trackErr×arcBank>0`（误差要求更多转弯坡）返回 `sign(arcBank)·min(kTrack·|err|, maxExtra)`，否则 0；反号（预滚偏差）门控归零 → 不复现 12-05 切点卸载回归。常量 `kFdTurnLeadInterceptMaxDeg=6.0`（lead 限 8° 内加速收敛、防切点过预滚切内侧）。② `FdTurnLeadBankDeg(w, arcBank, roll, trackErr, kTrack, maxBank, maxExtra)` = clamp(schedule/hold + intercept, ±maxBank)。③ `FdTurnInterceptLeadSec(entryErr, sign, omega, cap)`：仅同向返回 min(|err|/omega, cap)。④ guidance.cpp：`leadSec = max(leadSec, min(base + interceptSec, 2×base))`（总上限 24 s，防短腿整腿入 zone；max 而非 += 避免每帧收缩；reversal 延长与 nearArc 护栏不变；leadDeg/rollInDeg 随 leadSec 同步，切点 w=1 与 signedArc=0 边界不变）。⑤ plugin.cpp lead 分支改调 `FdTurnLeadBankDeg`（kTrack=2.5、extra cap 6、bank limit 25），其后既有 `FdTurnLeadLimitDeg` 不变。⑥ config.cpp Save 补 `rudder_coord_arc_k/arc_max` 两行。
- **cfg**：无新键。部署后补回 `rudder_coord_arc_k=0.4`/`rudder_coord_arc_max=0.15`（备份 `757LVNAVPlus.cfg.bak-leadintercept`）；Save 修复后退出不再丢。
- **回归**：guidance +16 项（intercept 符号/cap/门控 5、组合 clamp/反号保持旧律 3、intercept lead 秒 4、cfg arc 键 roundtrip 4）；临时令 `FdTurnLeadInterceptDeg` 恒 0 → 精确 5 个新增用例失败（634 checks, 5 failures）→ 恢复 → 0。guidance 618→**634**，全量 **883 项 0 失败**（634/48/34/25/27/12/58/45），ctest **8/8**。
- **构建/部署**：12-06 08:4x `1.2.78-…+arcrudder+leadintercept`，3,656,909 B，sha `84672255…0365`；X-Plane 退出后换装（双向 MATCH、版本串、14 导入、砍 PATH 3/3）；换下的 1.2.77 存 `win.xpl.bak-arcrudder`（`B9EE6DE1…7DC1`）。**未飞行**。
- **待飞检查点**（同 NINAS 航段）：lead 开启即 bankCmd≈roll−8（不再 −12 停滞）；切点 xtk ±0.03 NM、track−inbound ≤3°；弧中 rerr 峰 <0.15 NM、bank 不整弯钉限；ND 绿弧贴洋红；退出后 cfg arc 键仍在。若切点过预滚切内侧，调小 `kFdTurnLeadInterceptMaxDeg`（6→4）。

### 8.0y 12-06 用户「只靠滚转不够，得靠方向舵一起辅助（适时调整）」→ `+arcrudder`（方向舵贴弧辅助）

1.2.76 实飞「转的明显不对」回退 1.2.75 后，用户定调根因方向：NINAS→LASAM 弧跟线需要方向舵辅助。1.2.76 日志（`.workbuddy/log-1206-leadhold.log`）佐证：lead 窗/切点坡度已修复（切点 bank −20.4→−22），但飞机**切进弧内**（rerr −0.08→−0.17）、弧中 bankCmd 被中段律卸到 −12.8→+0.3、xtk 至 −1.7 NM——滚转通道对位置误差响应不足。

- **修复**：复用 ruddercoord 加性 `rudder_trim` 通道（无 override、不碰 RF/FD/bank/pitch）。新纯函数 `RudderArcAssistTrim(turnBank, radialErr, weight, kArc, maxArc)`（rudder_controller.h）：弧外 rerr>0 → 舵入弯（与转弯同向）收紧；弧内 rerr<0 → 舵出弯放宽；×w 淡入淡出（lead 渐起、roll-out 归零=「适时」）；0.05 NM 死区；±maxArc 限幅。plugin.cpp `WriteRudderCoord` 在 raw 后叠加 assist，共享既有 slew（0.4/s）/总限幅（0.25）；门控 `flybyArcActive && turnBankValid`（仅合成 flyby 弧，RF 腿 flybyArcActive=false 不受影响）；base 恢复/drift/fight/beta 保护原样；2 s 日志行加 `assist/rerr/w`。
- **cfg**：新键 `rudder_coord_arc_k`（默认 0.25 trim/NM，钳位 [0,1]）、`rudder_coord_arc_max`（默认 0.08，钳位 [0,0.5]）；用户 cfg 未改（`enable_rudder_coord=1` 保留）。量级：bank −22 协调项 raw≈−0.13，rerr 0.17 → assist≈−0.043。
- **红线守住**：RF ARC 分支、`FlybyArcDesiredTrueDeg`、中段 bank 律、1.2.75/1.2.76 lead 时序均未动。
- **回归**：rudder 套件 +12 项（符号/死区/w 淡入淡出/限幅/NaN/cfg-off）；临时反号 → 精确 5 个符号用例失败 → 恢复 → 0。rudder 33→**45**，全量 **867 项 0 失败**（618/48/34/25/27/12/58/45），ctest **8/8**。
- **构建/部署**：12-06 07:4x `1.2.77-…+leadhold+arcrudder`，3,656,909 B，sha `B9EE6DE1…7DC1`；X-Plane 退出后换装（双向 MATCH、版本串、14 导入、砍 PATH 3/3）；被换下 1.2.75 同 sha 覆盖 `bak-rollinlead`。**未飞行**。
- **待验证**：同航段弧中 `rerr` 峰 <0.1 NM（不再 −0.17 弧内切）；RUDDER 日志 assist 随 rerr 反号入/出弯、随 w 淡入淡出；xtk 收敛；ND 预计线贴洋红弧；无 beta 发散释放。若辅助太弱/太猛调 `rudder_coord_arc_k`（0.1-0.5）/`rudder_coord_arc_max`。

### 8.0x 12-06 用户「依然飞出去：NINAS到LASAM的这段弧」→ `+leadhold`（lead/roll-out 窗去 trackErr，纯前馈 schedule）

用户实飞 1.2.75（`+rollinlead`，`enable_rudder_coord=1`）后报 NINAS→LASAM 弧仍飞出去（ND 预计线不贴弧）。日志 `.workbuddy/log-1205-rollinlead-ninas.log` 证实 **1.2.75 lead 时序正确**（w 切点前到 1），真因在 **bank 命令组装**（plugin.cpp `ComputeBankTarget`）：lead 窗与 roll-out 窗的 trackErr 对抗曲率前馈。

- **证据链**：① lead 窗（reference=入航向，`FdTurnArcBankDeg` k=2.5）：track 未到入航向 → 同向早钉 -25（L1049-1055，w 仅 0.03-0.37）；track 过冲入航向 → 反号卸坡（L953 首弯切点 bankCmd -4.5=-22+2.5×7、bank -6.4；L1067-1073 NINAS 切点 -9.6→-4.9、bank -9.7，应 -22）。② roll-out 窗（reference=出航向，k=lnavBankKTrack=1.4）：滚出必然尚未到出航向（~20° 误差）钉 ±25（L1201-1278：w 0.99→0.50 期间 bankCmd 恒 -25、bank -19.6→-25 不卸反深；L1485-1560 右弯 +25、L1894+ 第三弯同型）；改平拖到弧结束后，下一弯带 -24.5 残坡进区（L1049），级联污染。③ 后果：切点坡度不足 → 飞弧外 → 中段径向环整弯钉 -25（L1082+，rerr +0.09→0.19、xtk→-1.1 NM）→ 预计线 standoff。
- **修复**（RF ARC 分支、`FlybyArcDesiredTrueDeg`、中段 bank 律、1.2.75 lead 时序均未动）：① guidance.h 新纯函数 `FdTurnLeadInBankDeg(w, arcBank, roll) = arcBank×max(w, holdFrac)`，holdFrac=同向 clamp(|roll|/|arcBank|,0,1) 否则 0——lead 窗只增不卸；反号/改平走纯 schedule（1.2.73 反坡度 lead 扩展仍叠加）。② `LnavOutput.turnLeadIn` 标志（computeLnav `signedArc<=0` 分支置位）。③ plugin.cpp：roll-out `bank = w×arcBank` 纯 schedule（随 wOut 淡出到 0）；lead 用新函数；中段 `FdTurnArcBankDeg` 原样。FD lead 限幅、roll-out track-rate 阻尼、末端 clamp 保留。
- **cfg**：无新键、未改（`enable_rudder_coord=1` 保留）。
- **回归**：lead 律 8 项 + roll-out kTrack=0 语义 2 项 + turnLeadIn 探针 5 项；临时回退标志置位 → 精确 3 个新增 lead 探针失败 → 恢复 → 0。guidance 603→**618**，全量 **855 项 0 失败**（618/48/34/25/27/12/58/33），`ctest` **8/8**。
- **构建/部署**：12-06 03:1x 构建 `1.2.76-…+rollinlead+leadhold`，3,656,397 B，sha `E6851925…82B4`。**X-Plane 已退出后换装**（机模字节一致 MATCH、版本串确认、14 项导入、砍 PATH 仅 System32+XPLM_64.dll 后 ctypes LOAD OK 3/3）；换下的 1.2.75 存 `win.xpl.bak-rollinlead`（`A6A8B848…B993`）。cfg 未改。**未飞行**。
- **待验证**：同航段（NINAS 90.3° 左弯等，GS≈400-570）：切点 `bank≈±22`（不再 -6/-10）；lead 窗 `bankCmd` 不早钉 ±25、不过冲卸坡；roll-out `bankCmd` 随 w 淡出（前半段不再钉 ±25）、弧结束机翼接近改平；下一弯进区接近水平；中段 `rerr` 峰 <0.1 NM、不整弯钉限；ND 预计线贴洋红弧。读 `Output/757LVNAVPlus.log`（先拷 .workbuddy/）核对。

### 8.0w 12-05 用户「航迹预计线还是没贴上去」→ `+rollinlead`（滚入提前量覆盖 FD lead 限滚转率，w 切点前到 1）

用户实飞 1.2.74（`enable_rudder_coord=1`，`.workbuddy/757LVNAVPlus-rudder-test.log`）证明 beta≈0、方向舵协调非根因；按用户要求回 bank/几何通道排查。

- **证据链**（L597-682，HC601 左转 89.8°、tb=-22）：切点（`arc=1.0`）机翼 `bank=-2.8°`，计划 -22° 到 `arc=21.7°`（转弯 1/4）才建立；随后 `rerr` 漂 +0.23 NM，中段律 `bank = w×(-22) + 2.5×trackErr` 把 `bankCmd` 整弯钉 -25°（lnavBankMaxDeg）；实际弧率始终 ≠ 计划弧率 → ND 预计线不贴洋红弧；改平 `xtk=-2.57` 过冲。
- **根因**（两处叠加）：① 基础滚入 lead 12 s < 22°/1.6°/s = 13.75 s（FD lead 限 8° × AP 增益 0.2 = 1.6°/s 持续滚转率）；1.2.73 的反坡度扩展只救反向进区，同向/改平进区仍不足。② 前馈权重 `wIn` 只在 lead 窗末 `rollInDeg = omega×lnavTurnFdRollInSec(2 s)≈3.3°` 内 ramp，lead 窗大部分时间 w≈0 → FD bar 被压小 → 机翼切点几乎改平。
- **修复**（RF ARC 分支、`FlybyArcDesiredTrueDeg`、中段 bank 律均未动）：① `guidance.h` 新纯函数 `FdTurnRollInLeadSec(base, arcBank, rollRate, lag) = max(base, |arcBank|/max(rate,0.5)+lag)`，`computeLnav` 对**所有**进区方式生效（保留 1.2.73 反坡度 max() 叠加），leadNm/zone 随动；② `leadDeg = FdTurnRollInLeadDeg(omega, leadSec)`（否则切点 w=12/13.75=0.873≠1）；③ `rollInDeg = FdTurnRollInDeg(omega, max(cfg 2 s, leadSec-lag), absDelta)` → w 切点前 lag 秒到 1、末 lag 秒 bar 保持全弧坡度，机翼切点≈22°。数学核对：bar ramps 22°/13.75 s = 1.6°/s = 有效滚转率，8° lead 裕度不绑定。
- **cfg 新键**：`lnav_turn_fd_roll_in_lag_sec=3.0`（AP 滞后裕量秒，clamp [0,10]）。cfg 未改，首启自动持久化。
- **回归**：helper 3 项；GS400 探测点 1.5→2.2 NM（新 leadNm 1.96）；新增 1.5 NM `turnZone==1`、`w∈(0.5,0.9)`（实算 0.688）、desired=入航向、`turnArcDeg==0`；GS573 改平进区 2.2 NM zone==1（新 leadNm 2.67、旧 2.01→0）；临时回退三处旧律 → 精确 3 个新增用例失败 → 恢复 → 0。guidance 594→**603**，全量 **840 项 0 失败**（603/48/34/25/27/12/58/33），`ctest` **8/8**。
- **构建/部署**：12-05 22:2x 构建 `1.2.75-…+ruddercoord+rollinlead`，3,656,397 B，sha `A6A8B848…B993`。**X-Plane 已退出后换装**（机模字节一致 MATCH、版本串确认、14 项导入、砍 PATH 仅 System32+XPLM_64.dll 后 ctypes LOAD OK 3/3）；换下的 1.2.74 存 `win.xpl.bak-ruddercoord`（`65025BC1…DC44`）。cfg 未改。**未飞行**。
- **待验证**：同航段（HC601 ~90° 左弯 / NINAS 右弯，GS≈400-570）：切点 `bank≈±22`（不再 -2.8）、弧中 `bankCmd` 不再整弯钉 ±25、`rerr` 峰 <0.1 NM、改平 `xtk` 收敛、ND 预计线贴洋红弧。读 `Output/757LVNAVPlus.log`（先拷 .workbuddy/）核对。

### 8.0v 12-05 用户「能加入对垂尾的控制吗？」→ `+ruddercoord`（协调转弯：方向舵配平偏置把侧滑 beta→~0，预计线贴弧）

用户问能否控制垂尾，经澄清目的=协调转弯（LNAV 转弯按坡度/侧滑配方向舵消除侧滑，让 ND 航迹预计线贴洋红弧）。经 AskUserQuestion 选定通道=**方向舵配平偏置 `rudder_trim`**（加性、无 override 标志）。**默认关；12-05 用户置 `enable_rudder_coord=1` 实飞一轮：beta≈0 成立，但预计线仍不贴弧（真因见 §8.0w）**。

- **通道红线**：现有 VNAV pitch 守卫把 `override_artstab!=0 || servos_on==0` 判为「FF757 收回俯仰权」并释放插件俯仰，故方向舵**绝不能走 artstab/joystick override**（会误触发守卫或接管滚转/俯仰输入层）。`rudder_trim` 是纯偏置层：偏航阻尼器(artstab)与 AP 滚转/俯仰(servos)不受影响，也不触发 pitch 守卫。不碰 SASL/RF/FD/坡度。
- **协调律**（`src/rudder_controller.h`，header-only 纯函数）：`raw = kBank*bank + kBeta*beta + kRoll*rollRate`（右坡度/右滑 beta>0/右滚转率→右舵）；死区 |bank|<1° 且 |beta|<0.5°→0；限幅 ±`rudder_coord_max`；速率 ±`rudder_coord_slew_per_s`*dt；rollRate=EMA(d bank/dt, τ0.15)。`AircraftState.betaDeg` 新增（plugin.cpp 从 `sim/flightmodel/position/beta` 填）。
- **加性 pass-through**：每帧读 trim，减上帧我方贡献恢复 base（漂移>0.5 即释放），写 base+out；释放写回 base。读回校验：模型争夺（偏差>0.05 连续 5 帧）即释放；beta>8° 持续 2s 发散即释放。守卫：enabled && enableRudderCoord && apEngaged && g_lnav.active && !onGround && rudderTrimWritable。`ClearRudderOverride()` 镜像到所有现有 pitch/roll/nav 释放点（paused/disabled/异常/Reset/Stop/Disable/unload/ToggleEnabled/ToggleLnav/ReloadConfig）。
- **cfg 新键（默认关）**：`enable_rudder_coord=0`、`rudder_coord_max=0.25`、`rudder_coord_slew_per_s=0.4`、`rudder_coord_k_bank=0.006`、`rudder_coord_k_beta=0.03`、`rudder_coord_k_roll=0.012`（trim 假定 ratio[-1,1]；启动探针打印原生 type/value，若为度经 cfg 换算）。发布只读 `757lvnv/rudder_coord_ratio`；协调期间每 ~2s 一行 `RUDDER coord:` 日志；启动一次性只读探针 beta/rudder_trim/override_joystick/artstab_heading_ratio/yoke_heading_ratio。
- **测试**：新增第 8 套件 `757lvnv_rudder`（33 项：符号/死区/限幅/slew/滚转率 EMA/加性 base 恢复）。全量 **831 项 0 失败**（594/48/34/25/27/12/58/33），`ctest` **8/8**。开关关=零 trim 写入，行为同 1.2.73。
- **构建/部署**：12-05 构建 `1.2.74-…+turnleadbank+ruddercoord`，3,655,885 B，sha `65025BC1…DC44`。**X-Plane 已退出后换装**（机模字节一致 MATCH、版本串确认、14 项导入、砍 PATH 仅 System32+XPLM_64.dll 后 ctypes LOAD OK 3/3）；换下的 1.2.73 存 `win.xpl.bak-turnleadbank`（`350E0A97…57DA`）。cfg 未改（新键默认关，下次启动自动持久化）。**未飞行**。
- **待验证**：飞一个 LNAV 转弯，看 `RUDDER coord:` 行 beta 是否趋 ~0、ND 预计线是否贴弧、AP 滚转/俯仰是否照常跟 FD、有无 fight/div/drift 释放。若配平权限不足（beta 收不到 ~0）→ 后续升级 joystick 通道（另行批准，需探针确认不干扰 AP）。**12-05 21:5x 已实飞**：beta≈0、无 fight/div/drift 释放，协调通道本身成立；预计线不贴弧另有根因（§8.0w）。

### 8.0u 12-05 17:0x 实飞（v1.2.72，ZSHC 东行 GS573）→ `+turnleadbank`（反向坡度进转弯区，提前量不够→弧外偏、预计线不收敛）

用户「明显转弯角度不够时，飞机依然会有向外走的趋势」「就像这样子，航迹预计线过不来」+ ND 截图（绿色航迹预计线停在洋红转弯弧外）。日志 `.workbuddy/log-1205-turnwide-1700.log`（v1.2.72）。

- **现象定位**：外偏发生在 **NINAS 74° 右弯**（L1803–1955，`base=22.5 tot=74.0 tan=8.9`，GS573→规划半径≈11.8 NM），不是日志尾部的 LASAN——LASAN→BOLEX 同纬度共线、`tot=0` 属正常。NINAS 弯进区时（L1806）机翼 **bank=-15°（左）** 而弯需要 +22°；FD lead 限 8° 只维持 ~1.6°/s 滚转，反转 ~37° 需 ~23 s ≫ 12 s 基础提前量。飞机过切点时还在滚转→漂到规划圆外 0.84 NM（`rerr` +0.16→+0.84），径向环把 `bankCmd` 顶死 25° 整弯收不回来；改平后带着 0.8 NM 外偏进直航安全网（L2006 `net=1 course=141.5`），track 冲到 108°（过出航 96.6 约 12°）再回截——预计线始终在弧外。
- **根因**：`computeLnav` 的转弯区提前量 `leadNm = gs × lnavTurnFdRollInLeadSec(12 s)` 假设机翼进区时接近改平；**反向坡度进区**（残留截获/瞬态指令）没有把「反转所需时间」算进去。
- **修复**（RF 分支与弧切线律未动）：① `AircraftState.bankDeg` 新增实际滚转角（plugin.cpp 从 `roll_AHARS_deg_pilot` 填，缺省 0）；② `computeLnav` 仅当 `sign * state.bankDeg < 0`（反向）时把 lead 扩到 `max(基础, (规划弧坡度 + |当前坡度|) / 有效滚转率)`，同向/改平进区保持 12 s 不变。
- **回归用例**：`tests/guidance_tests.cpp` 新增 opposite-bank 块（GS573、切点前 3 NM）：改平/同向坡度 `turnZone=0`（基础提前量不变），反向 +24°（左弯）`turnZone=1` 且弧接管坡度、参考仍入航、`turnArcDeg=0`。临时禁用扩展（`< -1e9`）→ 精确 2 failures（区不开、弧不接管）；恢复 → 0。
- **测试**：guidance 588→**594**，全量 **798 项 0 失败**（594/48/34/25/27/12/58），`ctest` 7/7。
- **构建/部署**：12-05 17:3x 构建 `1.2.73-…+turnholdident+turnleadbank`，3,651,976 B，sha `350E0A97…57DA`。**17:4x X-Plane 已退出后换装**（机模字节一致、版本串确认、14 项导入、砍 PATH 仅 System32+XPLM_64.dll 后 3/3 入口可加载）；换下的 1.2.72 存 `win.xpl.bak-turnholdident`（`453C7601…4CA0`）。cfg 无新键，未改动。**未飞行**。
- **待验证**：同一条东行航路（NINAS 74° 右弯，GS≈573）：进区前若机翼反向，`tz=1` 应比 1.2.72 提前出现（`rem` 更大处），切点处 bank 已≈+22，`rerr` 峰值应 ≪0.84 NM、`bankCmd` 不再整弯顶死 25，改平后 `net` 不启用、track 不过出航向，ND 预计线收敛到洋红弧。

### 8.0t 12-05 16:2x 实飞（v1.2.71，ZSHC RWY24）→ `+turnholdident`（重扫删点重编号把保持中的转弯丢/错锚）

用户实飞 1.2.71 后报「有轻微过冲」。日志 `.workbuddy/log-1205-synthturn-0900.log`（文件名 0900 系误标，实为 16:21 那班，v1.2.71，1283 行 / 194 servo 帧；分析前已从 `Output/757LVNAVPlus.log` 拷贝）。

- **synthturn 已验证有效**：HC601 左转 89.8°（base 249.2）在 DER24 重投影到 HC601 头上（L717 `wpt[0]=DER24 lat30.141703≈HC601`）及 FMS 切腿（L848）后仍保持 `src=ROUTE/SYNTH tb=-22`，正常滚出释放（L920–922）。释放后 track 短暂 dips 到 154.6（L925，出航向 159.4 过去 4.8°）、xtk 峰 +0.25——直航段收敛律的正常小幅过冲，非本问题。
- **根因（过冲真因）**：转弯锁存 `latchedLeg_`/`turnHoldLeg_` 按**裸腿索引**保存。FF757 每次重扫删除已过航点时会把 LEGS 表整体重编号，索引前移，锁存遂错锚到**出航腿**，`legStillAhead` 在出航腿上读「在前方」，弯被交给直航段律从满坡度截获 → 过冲。
  - **HC307**（159.4→68.8，90.6° 左）：L929 武装 `tot=90.6`，L969 `arc=40.8/90.6 track119.9 dist1.5`。L970 重扫 **`wpts 30→29`，`wpt[0]` DER24→HC601（DER24 被删）**，索引前移。L1036 弯消失（`tb=0/0 tot=0 arc=0 w=0 base=68.7 dist=16.0 net=1 track112.2`）——错锚到出航腿 HC307→HC306，从 43° 外满坡度直航截获，track 冲到 65.5（L1112，过 68.8 约 3.3°），xtk 峰 +0.18。
  - **HC306**（68.8→118.1，49.3° 右）：L1129 武装 `tot=49.3`，L1141 `arc=0.0`（未开始扫）。L1144 重扫 **`wpts 29→28`，`wpt[0]` HC601→HC307（HC601 被删）**。L1206 **`NAV UNABLE RNP ANP 2.64`**（L1210 清除），L1207 `base=118.1 track75.7 xtk+1.42 net=1 tb=0/0`——弯丢失，满坡度右截获，track 到 121.4+（L1283，过 118.1 约 3.3°）。
- **修复**（RF 分支、synthturn 守卫、短腿守卫均未动）：锁存增存拐点航点 **ident**（`latchedCornerId_` = 被锁存入航腿的终点 fix id，guidance.h）。`computeLnav` 每帧在 sticky latch 之前按该 ident 遍历当前 LEGS 表重解析 `latchedLeg_`（hold 武装时同步 `turnHoldLeg_`），重编号后仍锚同一物理弯；拐点本身离表（解析不到）才丢锁存。两处武装点（normal latch L747 区、hold 武装 L1805 区）捕获 ident，`reset()` 清空。
- **回归用例**：`tests/guidance_tests.cpp` 新增 renumbering 块——AAA→BBB→CCC→DDD，CCC 处 000→090 右转，FMS 已切到 DDD，飞机在入航 BBB→CCC 上距 CCC 3 NM（弧内）；先断言锁存入航腿（`activeLeg==1 base≈000 tb>0`），再删 AAA 使索引整体前移（BBB→CCC 变 leg0、CCC→DDD 变 leg1、activeLeg=1），断言锁存重解析回同一入航腿（`activeLeg==0 base≈000 tb>0`）。临时禁用重解析（`if(false&&…)`）→ 精确 3 failures（`base 89.999`、弧丢失），即实飞过冲；恢复 → 0。
- **测试**：guidance 582→**588**，全量 **792 项 0 失败**（588/48/34/25/27/12/58），`ctest` 7/7。
- **构建/部署**：12-05 16:2x 构建 `1.2.72-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident`，3,651,976 B，sha `453C7601…4CA0`。**16:53 X-Plane 已退出后换装**（机模字节一致、版本串确认、14 项导入、砍 PATH 仅 System32+XPLM_64.dll 后 3/3 入口可加载）；换下的 1.2.71 存 `win.xpl.bak-synthturn`（`4F657724…0B86`）。cfg 无新键，未改动。**未飞行**。
- **待验证**：同一条 ZSHC RWY24 离场，HC307/HC306 弯中重扫删点（日志 `wpts` 计数下降、`wpt[0]` ident 前移）后，`base` 应保持入航向、`tot/arc/tb` 不丢，弯飞到改平释放，track 不再过出航向 3.3°、不再伴 `NAV UNABLE RNP`。

### 8.0s 12-04 18:3x 实飞（v1.2.70，ZSHC RWY24）→ `+synthturn`（重投影的 DER 伪点把保持中的转弯翻向）

用户「读交接文档并改进插件」。日志 `.workbuddy/log-1204-shortleg-1833.log`（12-04 18:33 那班，v1.2.70）：HC601 的 89.8° 左转本来飞得好好的（L411–419：`src=ROUTE/SYNTH base=249.2 tot=89.8 tb=1/-22.0`，arc 61.9→70.1，ro=1），FMS 在弯中切到 HC307（L420）触发重扫，**DER24 被重投影**，转弯当场翻向。

- **根因**：DER24 不在 navdata 里，`cdu_reader` 在跑道头合成它，并在每次重扫时按 CDU 剩余距离重投影（`synthetic=true`）。它在机场时（L214：30.238218, 120.408303）`DER24->HC601` 只有 0.03 NM，1.2.70 的 `kMinLegNm` 守卫走合成入航（CDI 航向 249.2），正确。切腿后重扫先把它挪到 HC601 头上（L291），再挪到飞机后 7.9 NM（L454：30.050237, 120.082634）——这条腿变成 ~19 NM，**长到躲过短腿守卫**，但方位是漂移线的 51.8°，不是 FMS 航向。guidance 的入航几何与 `legStillAhead` 只排除带括号的占位伪点（`placeholderIdent`），不认 `synthetic`：于是 `src=ROUTE`（不再 /SYNTH）、base=51.8、held 的 89.8° 左转翻成 **107.6° 右转**（L488：`tb=1/22.0 ff=0 rerr=+0.78`，机翼还在 −26° 左），锁存继续按漂移线「在前方」保持已飞完的 HC601 弯。飞机右滚去追翻向的弯：xtk +2.21→**+4.96 NM**（L522：`ovr=1 fmsDot=+6.55`），最终 `NAV UNABLE RNP: ANP 2.09`（L627）。
- **修复**（两处，RF 分支未动）：synthetic 起点与占位伪点同等排除——① `legStillAhead`（guidance.cpp L633）对 `start->synthetic` 直接返回 false，漂移线不许锁存；② 入航几何条件（L1147–1149）加 `!start->synthetic`，长腿也用 CDI 航向重建直线，不再信漂移端点。1.2.70 的短腿守卫保留不动。
- **回归用例**：`tests/guidance_tests.cpp` 新增 DER24 synthturn 块（11 项 CHECK，4 阶段：A 入航 8 NM、B 切点冻结、C sequence+重投影后保持冻结左转、D 改平后释放）。用例内覆盖 `lnavTurnMode=1`、bank 22/22、leadFactor 1.0、latch true（全局 cfg 是 legacy，不覆盖会因 turnRadiusNm 不置位提前释放）。临时回退两处修复 → 该用例 6 failures；恢复 → 0。
- **测试**：guidance 571→**582**，全量 **786 项 0 失败**（582/48/34/25/27/12/58），`ctest` 7/7。
- **构建/部署**：12-05 08:52 `1.2.71-EXPERIMENT+destakeover+vnavtrack+synthturn`，3,649,865 B，sha `4F657724…0B86`。08:5x X-Plane 已退出后换装（机模字节一致，14 项导入，砍 PATH 3/3 入口可加载）；换下的 1.2.70 存 `win.xpl.bak-shortleg`（`67D151E8…C6978`）。cfg 无新键，未改动。
- **待验证**：同一条 ZSHC RWY24 离场，HC601 弯中 FMS 切腿 + DER24 重投影后，`base` 应保持 249.2（`src=ROUTE/SYNTH`）、转弯保持左转 89.8° 直到改平，不应出现 tb 翻向、xtk 数 NM、`NAV UNABLE RNP`。<!-- 12-05 16:2x 实飞已验证有效（§8.0t）：HC601 保持左转正常滚出释放；该班过冲真因是重扫重编号丢弯，另见 +turnholdident -->

### 8.0r 12-04 18:0x「出了大问题」→ `+shortleg`（0.03 NM 的 SID 航段决定了航向）

用户附面板截图（v1.2.69，1500 ft，171 kt，HDG 182 / TRK 246，CDI dot −0.11，`HC601 2.1`）：`src=ROUTE base=173.6 course=203.6 xtk=-12.42 dist=12.8 corr=+30.00 bankCmd=-7.2`，`ANP=24.50 RNP=2.0 NAV UNABLE RNP`。**机模目录在 18:02 被换成 1.2.63 整包（README/CHANGELOG 都是 12-03 21:35，所有 `win.xpl.bak-*` 已不在）**，新日志首行 `v1.2.63`。

- **根因**：`DER24 -> HC601` 只有 **0.03 NM**（SID 第一个 fix 在跑道头）。航段方位由这两个点算，结果是噪声：读到 173.6°，而到该 fix 的 CDI 航向是 249°。横距是对这条 0.03 NM「箭头」延长线算的，飞机明明在 249 上，却得到 **12.4 NM**。1.2.63 里横距不进控制链，所以只表现为 ANP 14.6/24.5 与 RNP 警告；1.2.68 的安全网把它变成控制输入，于是 1500 ft 上压 25° 坡度往离场反方向转——这就是「大问题」。
- **复现**：`tools/repro_1800.cpp` 从日志里的 `wpt[]/leg[]/active` 重建航路快照，用日志给的相对位置跑真 `Guidance`，得到 base 167.5 / xtk −12.6，与实机一致。
- **修复**：`kMinLegNm = 0.5`——短于 0.5 NM 的航段视为「没有起点 fix」，走已有的合成入航分支（用 CDI 航向在终点 fix 上重建直线）。正常航段不受影响。测试里把阈值改回 0 会得到 base 167.5、xtk 12.4、net=1、30° 拦截，四条断言全挂，说明用例能抓住旧行为。
- **测试**：`guidance` 567→571，全量 **775 项 0 失败**（571/48/34/25/27/12/58），`ctest` 7/7。
- **构建/部署**：18:04 `1.2.70-EXPERIMENT+destakeover+vnavtrack+shortleg`，3,649,865 B，sha `67D151E8…C6978`。18:12 X-Plane 退出后已换装（机模 `win.xpl` 字节一致，14 项导入，砍 PATH 后 3/3 入口可加载）；换下来的 1.2.63 存 `win.xpl.bak-1.2.63`。回归 775 项 0 失败、`ctest` 7/7。cfg 无新键，未改动。
- **回退链已重建**（机模目录 18:02 被换成 1.2.63 整包，旧链失效）：`bak-xnetlatch` = 1.2.69（`FC46E21E…`）、`bak-xtknet68` = 1.2.68（`57A428DD…`）、`bak-xtknet` = 1.2.66（`756D08CC…`）、`bak-1.2.63` = 换下来的整包版（`6538EA10…`）。1.2.67 不在链上（编好未部署）。
- **待验证**：同一条 ZSHC SUPA8D 离场，1500 ft 不应再出现 `base` 与 CDI 航向差 75°、`xtk` 十几 NM、ANP 24.5；短于 0.5 NM 的首段按 CDI 航向重建。<!-- 18:12 部署后未飞 -->

### 8.0q 12-04 17:5x「先跑一次模拟」→ `+xnetlatch`（安全网改成锁存，且不进转弯）

用户要求先用仿真确认「偏差超过 1 NM 时 bankCmd 是不是 25°」，不直接飞。新建 `tools/xtk_net_sim.cpp`：直接链接 `Guidance`/`ComputeBankCommandDeg`/`ControlXtkNm` 与**机模真 cfg**（`Config::load`），飞机模型用实测的 FF757 响应（杆 3°/s、机翼每 1° 杆差 0.2°/s），CDI 输入 dot=0（复现 17:4x 的「CDI 说自己在线路上」）。

- **答案：是**。3.5 NM 偏差第一帧 `bankCmd` 就到 **−25.0°**，无需等待。
- **但 1.2.68 的写法有硬伤**：释放门槛就是接入门槛（1.0 NM）。仿真时间线：0–73 s 满坡度收敛，73 s 时 `|xtk|` 掉到 1.0 以下 → 期望航向从 78.3 跳回 90.0 → `bankCmd` 从 +5.0 跳到 **+25.0**（反向满坡度）；35 s 后再次反向（−24.6）；最终停在 0.9 NM 而不是收敛。1.2 NM 的用例只能给 14°，0.8 NM 完全不动（正确）。
- **修复**：`kXtkNetEngageNm=1.0` 进入、`kXtkNetReleaseNm=0.10` 释放（`UpdateXtkNet(held, xtk)`），`ControlXtkNm(xtk, enabled, safetyNetHeld)` 三参，`LnavResult::xtkSafetyNetActive` 让 guidance 的 `legIntercept` 与 plugin 的坡度项读**同一个锁存**（差一帧释放就会重现那个台阶）。
- **转弯期间必须松**：转弯时相对被离开航段的横距本来就是增长的。用 `lastTurnActive_`（上一帧的 `turnBankValid||flybyArcActive`，20 Hz 差一帧可接受）门控；并在 `desiredTrue -= interceptDeg` 之前，若 `turnBankValid||flybyArcActive` 且 `xtk_control<=0` 则把 `interceptDeg=0`——否则安全网会把 RF/转弯切线最多转 30°，这是不能碰的。
- **仿真结果（修复后）**：3.5 NM → 首帧 −25°，无反向，收敛到转弯区时 0.33 NM；2.0 NM 长直航段 → 峰值 21°，0 次反向，收到 0.17 NM；1.2 NM → 14°；0.8 NM → 0°。
- **测试**：`guidance` 561→567（`ControlXtkNm` 新签名 4 条 + `UpdateXtkNet` 滞回 6 条），`bank` 12 条不变但 3.5 NM 现在断言**恰好 −25.0°**；全量 **771 项 0 失败**（567/48/34/25/27/12/58），`ctest` 7/7。
- **部署**：17:5x `1.2.69-EXPERIMENT+destakeover+vnavtrack+xnetlatch`，3,648,841 B，sha `FC46E21E…6E17F9`。回退链：`win.xpl.bak-xnetlatch68`（`57A428DD…614D174`，1.2.68）→ `win.xpl.bak-xtknet`（`756D08CC…25A8D1`，1.2.66；1.2.67 编好未部署，不在链上）。cfg 无新键，未改动（`lnav_xtk_control_enable=0`、弧径向 8/8/6 沿用）。

### 8.0p 12-04 17:4x「普通 LNAV 也出问题了」→ `+xtknet`

日志（1.2.66，末端航路重载到 ZSPD 出发的 30 点航路）：末段 `src=ROUTE` 连续 17 帧
`xtk=+3.52…+3.75`、`corr=+0.00`、`bankCmd=0.0`、`bank=+0.5` —— 飞机机翼水平、平行于自己的航段飞向航点，`fmsDot` 从 −0.04 一路跑到 −2.14（越界）。

- **根因**：`lnav_xtk_control_enable=0`（默认，也是本机 cfg）下横向偏差**不进控制链**，直航段唯一的横向参考是 FMS CDI 收敛角。航路重载/排序差一拍时 CDI 指在另一条腿上，`corr` 就是 0；`BankDeadbandApplies` 又因 `|xtkForBank| = 0 < 死区` 把坡度清 0。于是 3.5 NM 偏差无人管。
- **修复**：`ControlXtkNm(xtk, enabled, safetyNetNm = 1.0)` —— 开关关着时，偏差超过 1 NM 仍然进入控制链（`legIntercept` 转目标航向，`ComputeBankCommandDeg` 给坡度，3.5 NM 时直接 25° 满坡度拦截）。1 NM ≈ 正常直航段误差的 20 倍，噪声与 CDI 偏置照旧不进环。
- **测试**：bank 8→12（0.53 NM 不进、2.40 NM 进、3.5 NM 指令 >15° 坡度），guidance 561 不变，全量 **765 项 0 失败**（561/48/34/25/27/12/58），`ctest` 7/7；三条旧断言按新契约改写（xtk 关闭时 6 NM 偏差现在会转目标航向）。
- **部署**：17:5x，`1.2.68-EXPERIMENT+destakeover+vnavtrack+xtknet`，3,648,841 B，sha `57A428DD…8614D174`；回退 `win.xpl.bak-xtknet`（`756D08CC…25A8D1`，1.2.66）。1.2.67 编好但用户一直在飞，未单独部署，已并入本版。

### 8.0o 12-04 17:0x「跟不准啊」→ `+rftrack`（RF 弧没有滚出超前；前馈整段被丢）

日志 `X-Plane 12/Output/757LVNAVPlus.log`（1.2.66，239 帧 RF ARC，DEP28L：130° / 95.7° / 18.4° 三个弧挤在 6 NM 内）。平均 |xtk| 0.2 NM，最大 0.78。

- **缺陷 1（滚出）**：#178 `arc=125.7/130.1` 时 `bankCmd=25.0`、`bank=27.7` —— 直到最后 4° 还在满坡度。杆按 3°/s 收 27° 要 15 s，235 kt 下就是 25° 弧长；结果飞机冲出出航向 18°（track 峰值 126 vs 出航向 108.3），紧接着的 18.4° 反向弧一进去就偏 0.5 NM，涨到 0.78（#200–#203）。
- **缺陷 2（前馈被丢）**：#222–#247 整段 `ff=0`。前馈方向检查比的是**转过之后的期望航向**；在圆内侧时该航向本来就朝转弯反方向偏（径向修正），于是被判成"坡度方向错"，落到 ±4° 的兜底律，`bankCmd` 只有 5.9°（标称 9.7°），0.3 NM 的偏置再也收不回来。
- **修复**：
  1. RF 分支按滚转率算滚出超前：`rolloutLead = min(omega × reqBank / rollRate, 0.45 × total)`，窗口内 `turnBankDeg` 线性卸载到 0；若下一条腿仍是同向 RF 弧则不卸载（连续多段弧不能在中间松杆）。
  2. `LnavResult` 新增 `arcTangentMagDeg/arcTangentValid`（当前径向的切线，不随径向误差转动）；坡度律的方向检查在 RF 段改读它，真正的方向错误（IDBON）仍会被抓到；RF 兜底律的裁剪由 ±4° 改为 ±10°。
- **测试**：`guidance` 553→561（切线不随径向误差变而目标航向会变；弧末 1.9° 的坡度 < 中段一半；RF 兜底可裁 10°），全量 **761 项 0 失败**（561/48/34/25/27/8/58），`ctest` 7/7。
- **部署**：17:2x 构建 `1.2.67-EXPERIMENT+destakeover+vnavtrack+rftrack`，3,648,841 B，sha `252271FE…236FB`；**用户仍在飞（PID 70436），未部署**。

### 8.0n 12-04 06:4x「增益问题；回得太慢了」→ `+rfgain`

日志 `X-Plane 12/Output/757LVNAVPlus.log`（**1.2.65**，260 帧 `src=RF ARC`）。`+rfradial` 生效了：`rerr` 不再恒 0，实测 ±0.03…±0.52 NM；但用户嫌回中慢。

- **现场**：#200–#224 共 24 s，`xtk` −0.52 → −0.31 NM，`bankCmd` 只 9.0–10.4°。算下来 0.5 NM 误差只换来约 2° 附加坡度（gain 4、max 4），横向收敛是「二次积分」——0.5 NM 要 30 s 量级。
- **两处限幅**：
  1. `ComputeBankTarget` 的交截修正 `0.3 × bankKTrack × trackErr` 被夹在 ±4°。fly-by 弯上前馈主导、只需微调，±4 合理；RF 弧上目标航向已被 `atan2(radialErr, 1 NM)` 转过最多 30°，这一项就是主捕获驱动，±4 把它饿死了。
  2. `lnav_bank_arc_radial_*` 的 4/6/4 太小（0.5 NM → 2°）。
- **修复**：RF 段交截夹到 **±10°**（`kRfCaptureTrimMaxDeg`，按 `source=="RF ARC"` 判定，fly-by 仍 ±4）；默认增益改 **8/8/6**（gain/damp/max）。fg 里显式旧值 4/6/4 会盖掉默认，**必须改 cfg**。
- **仿真**：`tools/rf_radial_sim.py`（含 3°/s 滚转率与 FF757 0.2°/s 每度杆差）：0.9 NM 外偏、R14.1/350 kt 从 56 s 降到 **41 s**；0.5 NM 内偏、R6.0/300 kt 从 33 s 降到 **27 s**；无超调。剩下的下限是 25° 坡度限幅与滚转率，不再是增益。
- **测试**：`guidance` 550→553（断言默认 gain≥8、max≥6；0.5 NM 至少 3.5° 坡度修正），全量 **753 项 0 失败**（553/48/34/25/27/8/58），`ctest` 7/7。
- **部署**：06:5x 构建，06:5x 装进机模（等 X-Plane 退出后）`1.2.66-EXPERIMENT+destakeover+vnavtrack+rfgain`，3,646,793 B，sha `756D08CC…25A8D1`；回退 `win.xpl.bak-rfgain`（`D2C5F64A…AB079B`，1.2.65）。cfg 三键同步改为 `gain=8 / damp=8 / max_deg=6`（备份 `757LVNAVPlus.cfg.bak-rfgain`），否则显式旧值 4/6/4 会盖掉新默认。

### 8.0m 12-03 22:0x「RF 偏了好多」→ `+rfradial`（RF 弧的径向误差没进坡度律）

日志 `X-Plane 12/Output/757LVNAVPlus.log`（1.2.64，`EO28R 28R` 22 fixes、16 RF，353 帧 `src=RF ARC`）。用户附 ND 截图：飞机在洋红色弧内侧，`TRK 355`、`LS819 030.5 / 4.3 NM`。

- **现场**：末段快照 `leg[3] LS614->LS819 R14.10 turn=+1 sweep=24.4`，`active=3 next=4 leg=3`，即正在飞这条 24.4° 的右弧。伺服行 353 帧全部是 `arc=0.0 tot=0.0 rem=0.0 rerr=+0.00`；`tb=1/7.1` 恰是 R14.1 在 350 kt 需要的坡度，`bankCmd=11.2 ≈ 7.1 + 4.0`。
- **根因**：RF 分支只写了 `out.turnBankDeg/turnBankValid`，没写 `out.turnRadialErrNm`（fly-by 分支在 1539/1576 才写）。于是 `ArcRadialBankCorrectionDeg` 在 RF 弧上永远拿到 0.00 NM 误差，坡度律只剩「标称半径坡度 + 有界航迹修正」。这一幕是从一条 90° 左弧（`leg[2] LS610->LS614 R6.0 turn=-1 sweep=90.3`）滚出后直接进右弧，滚转反向期间飞机飘到圆外 0.89 NM；`xtk` 从 −0.56 长到 −0.89，而坡度指令一直停在 11°，从不加陡追回。
- **修复**：RF 分支补 `turnRadialErrNm = radialErr`（+ = 圆外，与 fly-by 同一约定）、`turnArcDeg = rfProgressDeg_`、`turnArcTotalDeg = total`、`turnRemainNm = routeDist`（沿弧距离）、`turnRadiusNm`。这样 4°/NM、限 ±4°、带速率阻尼的径向闭环在 RF 弧上也能工作，日志里 `rerr/arc/tot` 同时变成可读量。
- **测试**：`guidance` 544→550（圆外 0.5 NM → `turnRadialErrNm≈+0.50` 且坡度修正 < −1°；圆内 0.5 NM → −0.50 且修正 > +1°；另断言 `turnArcTotalDeg≈72.13` 与扫掠角落在 0..总角内），全量 **750 项 0 失败**（550/48/34/25/27/8/58），`ctest` 7/7。
- **部署**：22:0x，`1.2.65-EXPERIMENT+destakeover+vnavtrack+rfradial`，3,647,305 B，sha `D2C5F64A…AB079B`；回退 `win.xpl.bak-rfarc`（`E99390E1…D963C`，1.2.64）。

### 8.0l 12-03 21:4x「飞 RF 弧时航向卡死」→ `+rfarc`

日志 `X-Plane 12/Output/757LVNAVPlus.log`（1.2.63，CIFP `DEP28L DUM27`，8/8 fixes、2 RF；`src=RF ARC` 147 帧）。用户报「飞 RF 弧时航向卡死」。

- **现场**：L339–L348 共 10 帧（约 10 s）`track` 停在 **17.3–17.7°**，`bank` 从 +7.6 掉到 −1.7 再回 +8.4；`leg=1`、`base=338.1` 不变、`course` 12.3→26.9 缓慢增长、`xtk` 只有 −0.01…−0.03（**飞机在弧上**）。
- **跳变点**：L342→L343 一帧内 `ff=0→1`、`bankCmd=-4.2→+21.2`（27° 阶跃），而 `fd`（实际杆）只有 −1.8，之后按 `lnav_bank_rate_deg_s=3` 每帧 3° 往上爬。杆爬 8 秒、飞机坡度才从 −1.7 到 +16，这 10 秒航迹几乎不动——就是用户看到的卡死。
- **根因**：`ComputeBankTarget` 的前馈方向检查是 `|target − track| > 2°` 且反号就丢掉前馈。RF 弧上飞机本来就在切线两侧 1–3° 跟踪，门槛每几帧穿越一次：`ff=0` 时落到直航段 `ComputeBankCommandDeg`（看到「track 超前」就反打 −4°），`ff=1` 时回到弧律（`turnBank + corr + corrRadial` ≈ +21°）。**两条律差 26°**，来回切换。
- **修复**：
  1. 门槛加滞回：`g_bankFeedForwardUsed` 为真时 2° 关，为假时 0.5° 才关（即航迹追平才恢复）。
  2. 前馈被关时，**任何计划弧（含 RF）**改走 `ArcFeedForwardFallbackDeg`（保持 `turnBank` + 有界航迹修正），不再落到直航段律。fly-by 弧仍受 `lnav_flyby_rf_lookahead_nm` 实验开关约束，RF 无条件。
- **测试**：`guidance` 543→544（新增「右弧超前 3° 仍保持右坡度 19.55°」），全量 **744 项 0 失败**、`ctest` 7/7。
- **部署**：21:5x，`1.2.64-EXPERIMENT+destakeover+vnavtrack+rfarc`，sha `E99390E1…D963C`；回退 `win.xpl.bak-vnavtrack63`（`6538EA10…08E73`，1.2.63）。

### 8.0k 12-03 21:0x「VNAV 还是没调好」「跟不紧 req VS」→ `+vnavtrack`（before-TOD 抖振 + bias 自激 + MCP 掉帧 + 坡度随 GS）

日志 `X-Plane 12/Output/757LVNAVPlus.log`（`1.2.60-EXPERIMENT+destakeover+earlyturn`，93 条 `VNAV servo`，5 s 一条，ZSPD 起飞后下降段）。

- **症状**：稳态段（#11–#51）`req=-1685` 而 `vs=-1650…-1660`，恒差 30–40 fpm；更明显的是每 10–15 s 掉一次坑（#64 `vs=-835`、#72 -803、#78 -767、#87 -743、#92 -591，而 `req` 一直在 -910…-940），同时 `out` 跳到 4.69/5.05/5.34/4.78/10.04，而 `tgt` 只有 2.2–2.4。每次掉坑都对应一行 `VNAV pitch priority released`。
- **根因 1（抖振）**：`guidance.cpp` 的 before-TOD 判据是 `pathDev < -50.0`（`pathDev = alt - pathAlt`，负 = 飞机低于剖面）。下降中的正常跟踪误差就在 ±50 ft，日志里 `ROUTE HOLD ... before TOD: path 9669 ft here (dev -50 ft, -215 ft/NM)` 反复出现（1543/1562/1577/1598/1612 行，dev 恰好 -50）。一次穿越 → `passThrough=1` + 释放 pitch → FF757 平飞 2 s → `vs` 掉 300 fpm → TAKEOVER 再抢回。这就是「跟不紧」的毛刺。
- **根因 2（慢自激）**：bias 估计器 `alphaMeas = pitch - vs/(1.767*gs)` 只用了 `|vsAccel|<150` 作 `steady` 判据，而这个条件在稳定下降中同样成立。下降中 `alphaMeas` 不是 α，而是 (α + `kVsPerDegPerKt` 的模型误差)，且与指令构成正反馈：bias↑ → `tgt`↑ → `θ`↑ → `alphaMeas`↑。日志里 bias 在 200 s 内从 4.89 单调爬到 5.40（+0.51° ≈ 250 fpm 的下降率），随后又回落——这就是残余 30–40 fpm 差值的来源。
- **根因 3（剖面跳变 6572 ft）**：`targetAlt=20004 reqVs=0`（钳在 MCP 20000）的下一帧变成 `target=13430 dev=+6572`，此后 `pathErr` 用 200 s 从 6572 收敛到 0。原因是 MCP 钳位的 `selectedAlt` 直接取 `state.selectedAltFt`，而 FF757 重扫航线时会有一帧发布 0：`selectedAlt > 1000` 不成立 → 整条钳位失效 → 剖面掉到下一个约束（ESBAG 13430）。takeover 趁这一帧启动并锁存，之后一直用满 VS 追。修法：缓存最后一个有效 MCP 高度跨过重扫帧；同时把 `state.altFt > selectedAlt` 放宽到 `-150 ft`（平飞本来就在 MCP 上下漂几英尺）。
- **修复**：
  1. before-TOD 改滞回：`pathDev < -500` 进入、`> -200` 退出（`vnavBeforeTodHeld_`）。巡航时剖面外推在飞机上方几千英尺（日志 -12298 ft），仍能可靠进入；下降中 -50 ft 的正常误差不再触发。
  2. bias 只在平飞（`|vs| < 300`）更新；首次估计仍允许在下降中做，保证空中接管能拿到可用 bias。
  3. MCP 钳位用最后一个有效高度（`vnavLastSelectedAltFt_`），并加 150 ft 容差。
  4. 剖面坡度不再固定 3.0°：`VnavProfileAngleForGs(gs, base)` = base + (gs-300)×0.004，clamp 2.8–3.2；`computeVnav` 里低通后再建剖面（0.1° 在 60 NM 上就是 630 ft，不能一帧跳过去）。低通时间常数先取 45 s，减速时跟不上（飞机已经按旧坡度飞了两海里），21:28 改为 **15 s**。400 kt → 3.2°，280 kt → 2.92°。这是没有性能模型时最接近 FMS idle path 的做法。
- **测试**：`guidance` 533→541（新增「低于剖面 150 ft 不得判 before TOD」「MCP 掉 0 一帧不得移动剖面」「坡度 2.8–3.2 随 GS」），全量 **741 项 0 失败**（541/48/34/25/27/8/58）、`ctest` 7/7。原 bias 自适应用例改为平飞采样（该估计器本来就只该在平飞工作）。
- **未做（下一版候选）**：前馈斜率 `kVsPerDegPerKt` 约乐观 6%，纯 P（Kp=0.6）压不住，稳态仍会有 40–60 fpm 差；要彻底贴住 reqVS 需要加带 anti-windup 的慢积分（限幅 ±0.6°）。
- **默认值（21:3x 用户要求）**：`vnavDesTakeover` 由 false 改为 **true**（1.2.63 起），否则新装用户走 legacy、本版 VNAV 修复全部不生效。`vnavPathProfile` 仍为 0，由 takeover 强制走连续剖面。测试 `Config cfg` 处显式关掉 takeover 以保留 legacy 用例，另加两条断言发布默认值（543 项）。
- **部署**：21:2x 首装 `1.2.61`（45 s）；21:28 改为 `1.2.62`（τ=15 s）；21:3x `1.2.63`（takeover 默认开，sha `6538EA10…8E73`）。回退：`bak-vnavtrack62`（`BA7F0914…ECA9`，1.2.62）、`bak-vnavtrack`（1.2.61）、`bak-earlyturn`（1.2.60）。

### 8.0j 12-03 20:3x 用户问「是不是这个原因」→ 确认 + `+earlyturn`（提前转的解锁门槛从 −1 NM 放到 −4 NM）

日志 `X-Plane 12/Output/757LVNAVPlus.log`（`1.2.57-EXPERIMENT+destakeover+seqguard`，ZSPD 16R，19:33–19:52，140 帧 servo），正是 §8.0h 那次视频 `2026-12-03 19-51-53.mp4`。

- **确认**：用户的判断（提前转 → 前移没触发 → 卡死）完全正确，日志逐行对得上。L575 还在 `track=355.3 xtk=+5.34 corr=-8.00 turn=0` 正常收敛；L577 一帧之内变成 `base=288.6 course=3.8 xtk=+5.34 arc=70.2 turn=1 active=1 next=2`，即索引没动、制导把 SS303 的弯重新武装；`arc` 一路涨到 75.2 并钉死到 `flight loop disabled`（L583→末行，`xtk` 5.34→5.94、`dist` 5.4→6.0）。
- **直接证据**：`CDU active sync held (fix ahead): 2 (SS303) stays, anchor wanted 3 (SS304) airnavDist=10.46` —— FMS 自己已前移到 SS304，是插件的 `ActiveFixReached` 把它按住的；整段日志 **0 条 `CDU stall escape`**。
- **截图那三张的关系（容易搞混）**：`StallEscapeTarget`（+destakeover，图1/图3）治的是「airnav 和 CDU 页都停在已飞过的 fix」（SS304 那次），它入口就是 `WaypointBehind && ActiveFixReached`——**同一个门**，所以对「提前转、fix 在正横 6 NM」同样出不来。真正针对这次的是图2 的 `TurnedOntoOutbound`（+seqoutbound）。
- **余量太薄（本次要修的点）**：`TurnedOntoOutbound` 里 `out.along < -1.0` 就拒绝。按 L584 `dist=6.0 / xtk=5.94` 反算，那次沿航迹分量约 **−0.85 NM**，是擦着门槛内侧过的；再早转 0.2 NM 就照样卡死。
- **加固**：`sequencing.h` 加 `kTurnedFromInboundDeg=25`、`kTurnedOutboundAheadNm=4.0`。`TurnedOntoOutbound` 先算飞机偏离**入航**航向的角度（`leg->firstWpt → cur`，单点腿退回 `inboundCourseValid`）：≥25° 时把 along 门槛放宽到 −4 NM，否则仍守 −1.0。理由：75° 弯转过去后机翼离入航 60–70°，浅弯（≤10°）和小侧风修正伪造不出 25°，所以放宽只作用于「真转弯提前完成」，不会切掉浅弯。
- **测试**：`sequencing` 55→58。原「2 NM 前不算」的用例期望改为**释放**（那正是提前转），新增「4.5 NM 前仍不放」和「浅弯 3 NM 前、机翼已对出航 → 不释放（差 10°<25°）」、以及「浅弯在点上 → 释放」。全量 **733 项 0 失败**（533/48/34/25/27/8/58）、`ctest` 7/7。
- **边界**：入航航向读不到（`from` 无效且 `inboundCourseValid=false`）时仍走 −1.0 保守门槛；「谁把索引挪了」依旧未证实（§8.0h）。
- **部署**：20:33，`1.2.60-EXPERIMENT+destakeover+earlyturn`，3,647,568 B，sha `85F7DCE8…66F0`；回退 `win.xpl.bak-legstart`（`BB60C68D…951D`，含 `+legstart`）。

### 8.0i 12-03 20:2x「能不再发生吗」→ `+legstart`（几何守卫：起点还在前面就不许飞这条腿）

§8.0h 的修复只保证「可恢复」。要让它不再发生，得堵住那个状态本身：**拐点还在飞机前方，制导却在飞出航向**。

- 关键矛盾：同一批帧里，CDU 读取器明确记着 `CDU active from page 1 held (fix ahead)`（即它**没有**前进），但制导的 `base` 已经是 3.8（出航向）。说明制导飞的腿来自索引，而 FF757 的 LEGS 列表会随点被删而重编号；**到底谁动的索引仍未证实**，但可以证明：下游没有任何一处检查过「这条腿的起点是否已经在机尾」——而几何是不会被重编号改掉的。
- 守卫（`guidance.cpp`，ROUTE 分支、选完 `guideLeg` 之后）：把飞机带符号投影到要飞的那条腿上（起点指向飞机的方位 − 腿方位，取 `cos`×距离）。投影 < −0.5 NM（起点还在前方）**且** 这个弯 > 5° → 拒绝这条腿，退回前一条腿，`guideNext` 一起回退；弯的弧随后按正常的 12 s 提前量武装。
- 与锁存的区别：锁存要调 `legStillAhead()`，而重编号恰好能把这个函数的判断弄反（`placeholderIdent`、`posValid`、`firstWpt==lastWpt` 都返回 false）。守卫只看几何，**单测里就是把 `lnav_turn_latch` 关掉跑的**。
- 可观测：`LnavResult::refusedLeg / refusedStartNm`，伺服行末尾 `ref=`（`leg=` 旁边）。出现 `ref=2 leg=1` 就是「索引想飞 2，守卫拦下、继续飞 1」。
- 测试：`guidance_tests` 527→533（SS303 真实几何，飞机在点前 5 NM、索引已到 SS303→SS304、锁存关闭）：旧代码 4 条失败（`base` 357.3、无弯），新代码 `base` 282.1、`tot` 75°、`ref=2`、`refd` 5.0。全量 **730 项 0 失败**、`ctest` 7/7。
- **边界（写在 CHANGELOG 里）**：如果航线本身读错（ident 匹配错、direct-to、伪点坐标被重投影到机尾之后），守卫检查的几何也是错的，帮不上——那些情况仍走 `+seqoutbound` 的恢复路径（回到线上而不是钉死）。
- 部署 20:2x，`win.xpl.bak-seqoutbound` = 上一版（`289471F4…`）。

### 8.0h 12-03 19:5x 提前转向 → 前移不触发 → 死循环（用户：「我知道是为什么了，提前转向，导致没触发前移」）→ `+seqoutbound`

日志 `.workbuddy/log-1203-seqguard-1952.log`（`+seqguard`，ZSPD 16R，140 帧，19:33–19:52），视频 `Videos/2026-12-03 19-51-53.mp4`（旁证 ND：航迹 346～350、SS304 在机头左前、航向线明显偏在实航线以东）。

- **几何**：SS303（31.070278/121.125832）→ SS304 是 75° 右转（288.6M → 3.8M）。460 kt、22° 计划坡度 → R 7.6 NM、切线点在点前 5.9 NM。
- **提前转向**（伺服行）：飞机仍在 288 航向、离 SS303 约 7 NM 时，`base` 已变成 **3.8**（出航向）、`xtk=+7.28`、`corr=-15.35`（被限幅到 −8）、`bankCmd=+25`；FD 把飞机从 288 拉到 356，转完时机头已在点前 7 NM 的平行线上。7.6 NM 半径的转弯从那一刻起就回不了线。
- **前移没触发**（用户结论，数据吻合）：滚出后飞机在出航线以东 **约 6 NM** 平行飞。`ActiveFixReached` 三个门限——入航向 overflown（`|cross|<2`）、出航向滚出（`|cross|<0.5`）、硬逃逸（`|cross|<2`）——**全部要求飞机回到线上**，所以一个都不成立；`CDU active from page 1 held (fix ahead)` 一直保持 SS303，FMS 页也不前进。
- **死循环**：`CDU active sync` 在 5 NM 外把活动点回退到 SS303（`back=1, passed=0`，因为 `WaypointBehind` 的出航向投影仍为负），制导随即把 **已经飞不了的弯重新武装**：`arc` 钉在 75.2/75.2、`rem=0.4`、`turn=1`、`dist` 5.4→6.0 NM 持续增长、`bankCmd +10.8`，直到日志结束（`flight loop disabled`）。用户看到的「卡死」就是这一段。
- **修复 1（前移）**：`TurnedOntoOutbound()`（`sequencing.h`）——机翼进入出航向 ±15° **且** 该点已到/过正横（`out.along > -1 NM`）、距离 < 20 NM，即视为弯已飞完。航迹对齐与转弯半径无关，正好补上三个横向门限表达不了的情形；对正常 fly-by 弧不会提前释放（弧上飞机要到最后才同时满足两半）。`ActiveFixReached()` 增加 `trackTrueDeg` 参数，页轮询、AirnavDis 锚、重扫重映射三处都传真实航迹。
- **修复 2（不再武装飞不了的弯）**：弧启用要求 `nearArc`——`|radialErr| ≤ max(2 NM, 0.35R)`。「点在机尾」单独一条不够：它把 5 NM 外的弯重新武装并把 `turnProgress` 钉在 1.0。离圆远时改走直航段截获（那条律能真把飞机拉回线）。
- **诊断**：伺服行末尾加 `leg=`（guide 腿号），下次出现 `base` 与 `active` 不一致时一眼看出是锁存还是读错。**仍未证实**是谁把那 8 NM 外的一腿挪了：`base` 在飞机还在入航向时就变成出航向，日志里没有任何一条说谁动的索引——这次修的是「可恢复」，不是「不再发生」。
- **测试**：`sequencing` 48→55（ZSPD 真实几何：7.2 NM 正横 + 航迹 356 → 释放；航迹 300 / 未到正横 / 偏 40° → 不释放），全量 **724 项 0 失败**、`ctest` 7/7；新用例在修前代码上 2 条失败。
- **部署**：19:5x，`win.xpl.bak-seqguard` = 上一版（`5F3A4ABD…`）。

### 8.0g 12-03 19:2x「航向卡死」→ `+seqguard`（逃逸把 6.5 NM 外的点当成已过）

日志 `.workbuddy/log-1203-destakeover-1930.log`（`+destakeover+seqescape`，18 帧 servo，ZSPD 16R，SASANB）。

- **现象**：过 `(500)` 后，`CDU stall escape: 2 (PD311) -> 3 (PD302), fix behind airnavDist=6.53` 立即触发；下一帧 `base=258.9 course=218.9 xtk=+6.01 corr=-40.09 bankCmd=+24.9`，飞机从航迹 159 右转 100°；随后 80 条 `CDU active sync rejected: 3 (PD302) -> 2 (PD311)`，FMS 想回 PD311 但被拒。
- **几何**：airnav 明明报「距 PD311 6.53 NM、方位 146.6」（PD311 在正前方偏左 12°），但相对 `(500)->PD311` 入航线横向偏出 **5.4 NM**。`ActiveFixReached()` 的 overflown 判据只有 `d > 1.5 && along > 1.0` → along **+3.5** 成立；出航线的 hard escape `d > 6 && out.along > 1` 也成立（out.along +1.8）。两处都缺横向门限。
- **修复**：`sequencing.h` 新增 `kOverflownCrossNm = 2.0`，两处判定加 `|cross| < 2 NM`。真正过点（沿出航线 9 NM、cross 0，即 SS304 那类）仍然逃逸；fly-by 弧中段（横向 1–3 NM）不会被误放行。
- **测试**：新增 ZSPD 几何用例（6.5 NM / 5.4 NM abeam → `ActiveFixReached` false、`StallEscapeTarget` 不前进；9 NM 出航线上 → 仍前进），在旧代码上 2 条失败；`sequencing` 33→48 项，全量 **717 项 0 失败**、`ctest` 7/7。
- **同版本还带着** 树上原有的 `destakeover`（VNAV DES 全权接管，默认关，`vnav_des_takeover=0`）与 `seqescape` 本体。
- **部署**：19:3x，`win.xpl.bak-seqescape` 是出问题的那版；`bak-cdi4` 已从 1.2.56 包内还原成 `4F0FEA26…`。⚠️ 备份名先 `ls`（本轮又踩了一次：`bak-cdi4` 已存在）。

### 8.0f 12-03 直航段 0.1–0.2 NM 停车（用户：「长期偏离 0.1 NM 有解决方案吗（不用 XTK）」）→ `+cdi3` / `+cdi4`

不是增益不够，是三个结构件把 0.05 NM 变成了停车线：

- `GpsCdiConvergeDeg()` 里 `\|cdi\| <= 0.05` 直接返回 0 —— 偏差一到 0.05 NM，收敛项**关掉**，只剩纯航向保持；
- `plugin.cpp` 死区 `trackErr < 0.5° ⇒ bank = 0`：xtk 关闭时 `xtkForBank` 恒 0，等价于「航迹离目标 0.5° 内就摆平」，把 0.1 NM 的 1° 偏置吃掉；
- 12-03 两班日志统计：直航段真实 `\|xtk\| > 0.05` 的帧里 **40%** 的 FMS `cdi` 读数 < 0.03（个别帧 0.000 而 xtk 0.13），门限提前触发。

修复（都在 ROUTE 直航段，RF 与转弯分支未动）：

- 门限做成 `lnav_cdi_converge_min_nm`，默认 **0.015 NM**（0..0.2）；0.05 NM 处仍保留 0.15° 偏置。
- 新增纯函数 `BankDeadbandApplies(trackErr, convergeBias, deadband)`（`guidance.h`）：有 ≥0.2° 收敛偏置时**不套死区**，只有「无偏置且航迹差小」才摆平；参数化 `kBankDeadbandBiasDeg = 0.2`。
- 增益/上限**未改**（10 °/NM、6°），FMS `cdi` 刻度未改。CDI 静默的腿仍可能守住偏移 —— 那需要换偏差源（把自算 xtk 喂进同一条收敛律，非 xtk 直控），待用户点头。

测试：`494 / 8 / 25 / 27 / 48 / 34 / 33` = **669 项 0 失败**，`ctest` 7/7；新增 11 条（门限、死区旁路、端到端偏置）。实飞结果为直航段稳态 **≤0.03 NM**（用户实测）；13:04 装了 `1.2.57` 串，13:2x 按 1.2.56 重打，待 X-Plane 退出后替换版本串。

### 8.0e 12-03 `+turnhold` 实飞（06:2x，AND，用户：「过 AND 后往反方向转了」）→ `+bnkscale`

日志：`.workbuddy/log-1203-turnhold-0644.log`（1449 行，224 帧 servo）。

- **好消息**：`+turnhold` 生效——过 OKTUG、过 AND 时 `base` 都保持在旧腿直到机翼对上新航向，换腿不再把弯拆掉。
- **现象**：AND 是个只有 **3.4°** 的转角（OKTUG→AND 59.6°M，AND→GOVNI 62.9°M）。进弧后 `tot=3.4`，但 FD 在 8 帧内从 0 爬到 **+19°**（`w` 0.28→1.00），实际坡度 **+15.3°**，航迹 59.3 → 61.3 → 64.4 → **66.1**（超出目标 3.2°、摆动 6.8°），随后只能压到 **−5.3°** 反向拉回 63.0。用户看到的「往反方向转」就是这段右摆—左回。
- **根因**：`arcBankDeg` 只由「计划半径 + 地速」算（460 kt / 22° → R 7.6 NM），**与转角大小无关**。3.4° 的弧只有 0.45 NM / 3.5 s，而 12 s 的转弯区提前量（2.8 NM）是这条弧长度的 6 倍，于是 FD 提前把满坡度打出去，飞机用 22° 坡度转了 6.8° 才等到淡出。计划半径按坡度上限取，这是 FMC 的做法；问题在我们把「计划坡度」直接当作「指令坡度」。
- **修复 `+bnkscale`**：`FdTurnArcBankScale(absDelta)`（`guidance.h`）= `clamp(Δ/25°, 0.15, 1.0)`，乘在弧坡度上。25° 以上满坡度（58.8°/75° 等已验证的大弯**完全不变**），3.4° 只给 15% ≈ 3.3°，12.5° 给一半。下限 15% 防止近直线腿完全不给坡度。
- **测试**：`guidance_tests.cpp` 加 9 条（纯函数 5 条 + 3.4° 角的 `turnBankDeg≈3.3`、`desiredCourse` 不跳 4 条）：在修前代码上 3 条失败，修后 **658 项 0 失败**、`ctest` 7/7。
- **未动**：`leadDeg = omega × 12 s` 的提前量本身也没按转角封顶（大弯用得上、小弯现在靠坡度缩放兜住）。若以后还有 8～15° 中等弯摆头，再考虑把提前量封到 `absDelta` 以内。

### 8.0d 12-02 `+latchfix` 实飞（21:5x，ZSHC，用户：「提前减少滚转角了（导致过冲）」「偏航过大，应在 0.05 NM 以内」）→ `+turnhold`

- **卡死已修**：过 HC604 后航向正常切到新腿，全程无 `NAV UNABLE RNP`。
- **新现象 1（已修）**：SUPAR → OKTUG（58.8° 左转，TAS 420 / GS 479，半径 1.7 NM）。弧飞到 42°/58.8° 时 FMS 切腿（`CDU active from page 1: 1 (SUPAR) -> 2 (OKTUG)`），`turnFeedForwardWeight` 0.82 → 0，`src` 回到 `ROUTE`，坡度指令 25° → 13.6°。**该指令按剩余航迹差 10.7° × k_track 1.27 给出，只会渐近到 0，不会像弧的淡出那样在出站航向上摆平**，于是航迹 70.3 → 61.8 → 58.4，越过航线 1.2°、峰值横向 0.19 NM，再被拉回。用户看到的「提前减滚转」就是这一帧的阶跃。
- **根因**：`legStillAhead()` 在沿航迹越过角点（fly-by 切点之前 17° 处）即返回 false，锁存释放，转弯几何被拆。FMS 的切腿点落在**弧上**，这是常态，不是异常。
- **修复 `+turnhold`**：弧在飞时把该腿锁存（`latchedLeg_ = guideLeg`，因为 FMS 可能在角点还没锁存时就已切腿）；`legStillAhead()` 转 false 后不立即释放，改用 `TurnHoldStillNeeded()`（纯函数，`guidance.h`）：保持到机翼对出站航向 **2° 以内**（或已越过），距离保护取 `max(3 NM, 2.5×转弯半径)`（400 kt / 22° 的圆直径已 5.8 NM，固定 3 NM 会把保持提前截断）；弧转完照常释放，直线段仍走原直航段律。**RF ARC 分支未动**。
- **测试**：`guidance_tests.cpp` 加一块（60° 角、400 kt、切腿在弧 40° 处）：修前 5 条失败，修后 **649 项 0 失败**、`ctest` 7/7。
- **新现象 2（未修）**：直航段横向偏差停在 **0.11～0.16 NM** 不收（GOVNI 段，`xtk` 0.15 → 0.11 飞了 5.2 NM）。`bankCmd` 最后归零：`lnav_xtk_control_enable=0`，偏差只靠 CDI 收敛律（`lnav_cdi_converge_gain_deg_per_nm=10`，时间常数 5.7 NM）给一个 0.78° 的航向偏置；航迹贴上修正航向后坡度指令就没了，收拢速度 ~0.06 NM/min。另外 FMS 的 `cdi` 只报 0.08 NM，比自算 `xtk` 小一半，闭环压着偏小的那个量走。要满足 0.05 NM，需把增益提到 20～25°/NM（或打开 xtk 直控），或由 §8.0d 的转弯修复把进入直航段的偏差本身压到 0.05 以内。**尚未改动，等实机确认转弯后再定。**

### 8.0c 12-02 `+fdturn3` 首飞（21:2x，ZSHC SUPA8D，用户：「航向卡死」）→ `+latchfix`

快照：`.workbuddy/log-1202-fdturn3-2129.log`（548 行，141 帧 servo，全部 `ROUTE/SYNTH`）。

- **现象**：HC604 的 75° 左转弯飞完了（`course` 229 → 出站 159 钳住，`arc` 75.1/75.1）。排序层随后把活动点切到 HC307（445 行 `CDU active from page 1: 1 (HC604) -> 2 (HC307)`，`route:` 段 `active=2 activeId=HC307`），**但之后 25 s 每一帧 servo 仍是 `active=1 next=2 base=234.1 course=159.0 tz=1`**：制导留在 HC604 那条腿上，航向冻在 159，到 HC307（要左转 90°）也不转。截图即此：HC307 上空、TRK 159。
- **根因**：转弯中进行了一次 `CDU scan done`（387 行），动态伪点 `(500)` 被重投影到 **HC604 之后 17 NM**（290 行时在 30.21N 120.39E，479 行变成 29.90N 119.96E）。于是 `leg[1]` = `(500) → HC604` 方向反了（053° 真），飞机在这条腿上的投影永远「没到终点」；排序层切到 HC307 时，`computeLnav()` 的转弯锁存 `legStillAhead(1)` 判定「这个弯还在前面」→ 锁住，永不释放。
- **修复 `+latchfix`**：① `legStillAhead()` 对**起始于伪点的腿直接返回 false**（ROUTE 分支本来就把这种腿当单点腿、用 CDI 合成入航线，锁存现在用同一条规则）；② 顺手：合成入航线腿上的 CDI 横向偏移**只在 CDI 航向与本腿合成航向相差 ≤10° 时借用**——FMS 在转弯起始点切段后 CDI 偏差指的是下一段，实机读成 −2.15 NM，380 行一秒后就是 381 行的 `NAV UNABLE RNP: ANP 3.24` 误报。两处都在 ROUTE 分支，**RF ARC 分支未动**。
- **测试**：`guidance_tests.cpp` 加两块（用日志里的真实坐标和 −2.15）：未修代码 3 条失败，修复后 631 项 0 失败。
- **同一次转弯对 FD 转弯律的观察（未改，给调参用）**：
  - 路径跟踪好：`rerr` 全程 **+0.12～+0.21 NM**（第一版 +0.33），改出后回中正常。
  - **杆和坡度从弧 15° 到 57° 一直顶在 −25 / −26°**。不是滚转跟不上（`fd` 与 `bank` 只差 0～1°，限幅器在起作用），而是指令饱和：截图 TAS 287 < GS 298、风 276°/28，转弯前半段逆风分量约 18 kt，真空速大于地速；计划半径按**地速**算，实际要压住这个圆需要超过 26°。无风或顺风段应不会这样。
  - 切点处（`arc=0`）坡度只有 ~4–5°，不是仿真预期的 12°：转弯区打开后预滚到一个 −12° 的小峰（2.2 NM 处），随后在切点前回落到 −1.7°。
  - 另：`NAV UNABLE RNP 2.21`（335 行）是真偏离——FMS 切到实际航段航向 234 之前飞机在飞 249。

### 8.0b 12-02 第一版 FD 转弯实飞（06:2x，`…+fdturn2+cdi2+seqfix`，ZSHC）

- 用户反馈：**「FD 出现指示时，滚转没同步」**。日志（HC306→HC606 转弯）：`bankCmd` 5 s 内到 +25（限幅），`bank` 5/10/15 s 为 +4.7/+18.7/+25.7，`rerr` 最大 +0.33 NM。
- 根因：**FF757 AP 滚转率 ≈ 0.2°/s 每 1° 杆-坡度差**（上限 ~3°/s，延迟 ~1.5 s）。ToLiss 杆领先 5–7° 就能 3°/s，FF757 要 12–15° 的差。第一版按快 AP 设的 3 s lead 不成立，切点处坡度只有 ~1°，弧因此飞宽。
- 修复 = 第二版 `+fdturn3`（06:43 部署，**未飞行**）：`lnav_turn_fd_max_lead_deg=8`、lead 12 s、`lnav_turn_fd_roll_out_tail_sec=5`、FD 重新接管时从当前坡度起步；servo 日志加 `fd=`、转弯中每秒一行。仿真 `tools/fdturn_sim_ff757.py`：圆外 ≤0.03 NM、杆领先 ≤7°、过冲 ≤1°。代价：滚入 14 s（ToLiss 8 s），转弯在 ND 弧前约 1 NM 开始。
- **原日志已丢失**：21:20 X-Plane 重启时 `757LVNAVPlus.log` 被重写（每次启动重写）。以后飞完要看日志，先拷贝一份再重启。结论全文在 `CHANGELOG.md` 顶部「second build」条目。
- 同班另一问题（**未改**）：HC604 处路由重编号（伪点 `(500)` 在 rescan 时消失）让新航段提前成为活动航段，飞机提前 5 NM 以 25° 坡度转弯并触发 `NAV UNABLE RNP`，锁存没兜住。属 §8.0a 残留 B。

### 8.0a 上一版实机（2026-11-29 13:0x，`…+cdi2+seqfix`，X-Plane 仍在运行时取样，345 帧 servo）

- **直航段收敛成立**：`corr/cdi` 中位比 10.00；出弯后 CDI 0.67 → 0 约 10 帧，`bankCmd` ≤ 1.5°，无摆动、无过零（第二次收敛未过零；起飞切入那次过零一次，量级在噪声内）。**#「偏航无法修正」可关闭。**
- fly-by 弧 78 帧，`|rerr|` 最大 0.93 NM，`bankCmd` −22…+20，0 帧顶 25°；`bankCmd` 大翻转（|Δ|>10 且反号）3 次，都是转弯起始或下一条所述的重编号，无换段抽动。RF ARC 0 帧（这条航线没有 RF 段）。
- **残留 A：2 次短促 `NAV UNABLE`（各 3–4 帧清除）**。① 起飞后 FMS 第 1 页把活动点 HC604→HC307 提前推进（距 HC604 6.0 NM，`tan` 4.4），飞机当时航迹 222 / 新航段 159，偏 3 个点，ANP 2.90 —— 真偏离，非误报；② NINAS→LASAN 74° fly-by（`tan` 12.7）出弯切下一段时相对新航段 `xtk` +1.65，ANP 2.61。两者都在 RNP 2.0 的边缘，**未改**。
- **残留 B：1 次重编号转向反转（日志 1663–1717 行）**。`CDU active from page 1 clamped/held: 0 (ELAGO)…` 后索引 0→1（ELAGO→NINAS），`base` 62.3→22.5，飞机原在左转（bank −15.8，`arc` 23.1）随即改右转（bankCmd +20.3，实坡 +16.8），历时约 5–7 s。与 #2（中途起始 / 合成入航线）同族，**未定位**。
- 本轮已写进 `RELEASE_NOTES.md`「实机结果 / 已知问题」。

### 8.0 上一轮实机（2026-11-29 12:4x，`…+cdi+seqfix`）与 `+cdi2` 修复

样本：`Output/757LVNAVPlus.log`（12:55 快照 2063 行，X-Plane 仍在运行、日志继续增长）、servo 401 帧（`src`：ROUTE 319 / RF ARC **55** / ROUTE/SYNTH 10 / GPS CDI 17）。

**`+seqfix` 的验证结果（都通过）**

| 项 | 11:40 那轮（`…+cdi`） | 本轮（`+seqfix`） |
| --- | --- | --- |
| `NAV UNABLE RNP` | 3 次 | **0 次** |
| `CDU active sync held (fix ahead)` | 184 行 | **13 行**（每对一行，去重生效） |
| `scan done` 把 `active` 拨回已飞过的点 | 1 次 | **0 次**（`activeId` 单向推进 DM435→UGOVA→DUMIX→LUPMI→ELNUN→GOMON→IBVUL） |
| `src=ROUTE/SYNTH` | 20 次 | 10 次，都在起始段，未卡住 |
| RF 弧 | 0（盲区） | **55 帧 `RF ARC`**，`corr` 随弧推进连续涨到 125° 后正常换段，无反号 |

**唯一问题：直航段横向偏移不收敛**（用户：「飞直线时，偏航无法修正」）

- 证据：56 NM 的 LUPMI→ELNUN 段，FMS CDI `fmsDot=+0.21→+0.16`（≈0.17–0.21 NM）持续 40 NM，`corr` 恒 **+0.11°**；前一段 0.2 NM 在 16 NM 处只有 +0.44°、到 4 NM 才涨到 +1.9°，`xtk` 全程 −0.30～−0.34 不动。
- 根因：收敛律 `atan2(0.65·cdi / 到点距离)` 是「对准航点」——修正角 = 把飞机在**航点处**带回航线所需的角度，长航段大半程只有零点几度，飞机全程平行偏着飞。不是控制器卡死：`bankCmd` 跟踪 `course` 正常，只是 `course` 几乎等于 `base`。
- 修复（`+cdi2`，仅 `GpsCdiConvergeDeg` 一处 + 一个 cfg 键）：`corr = clamp(gain × cdi, ±max)`，**与距离无关**。偏差按固定 e 折距离 57.3/gain = 5.7 NM 衰减（0.3 NM → 0.03 NM 约 13 NM / 2 分钟 @450 kt）；比例律作用在**地面航迹**上，不会过零到另一侧，稳侧风也不留静差。来源（GPS CDI、`cdiSign_` 标定）、0.05 NM 死区、10° 航向差保护、「仅直航段」门控全部未动。
- 可调：`lnav_cdi_converge_gain_deg_per_nm`（10，0..40；**0 = 旧律**）、`lnav_cdi_converge_max_deg`（6）。servo 日志新增 `cdi=`（收敛用的 CDI 偏差，NM）。
- 待实机：直航段 `fmsDot`/`cdi` 应单调衰减到 ≈0（10 NM 内从 0.2 NM 降到 0.03 NM 量级）、`corr` ≈ 10×`cdi`、换段后不应出现坡度抽动或左右摆（若摆，增益降到 5；若抽，`lnav_cdi_converge_enable=0`）。

### 8.1 上一轮实机日志实证（2026-11-29 11:40，`…+noxtk+cdi` 版）

样本：`Output/757LVNAVPlus.log`，首行版本 `1.2.55-EXPERIMENT+rfstyle+arcguard+noxtk+cdi`。
分析期间日志**仍在实时增长**（933 → 1263 行），servo 快照 97 行；以下结论只对这一轮负责。

**已改善（对照前几轮）**

- 大幅坡度反号 **0 次**（旧版 2–3 次），右猛抽 / S 型震荡消失；
- roll-out 钳制生效：`course` 被钳在出站 68.7、`corr` 恒 −90.25，不再 over-turn；
- 直航段 CDI 收敛有效：`xtk −0.19 → −0.10`、`course 123.7 → 118.7`；
- `Error Code=0`，加载正常。

**仍存在的不足**（按优先级，均附日志证据）

| # | 级别 | 问题 | 证据 |
| --- | --- | --- | --- |
| 1 | **高** | 排序层互斗、重扫把索引归零 | `held (fix ahead)` **184 次**（109 次 `HC307→HC306`、73 次 `HC306→HC606`）；`CDU scan done` 4 次把 `active` 重置 0/1；`route:` 的 `active` 在 0↔1↔2 反复（206/294/362/428/627/722/867 行）；`CDU advance` 0 次。守门只能一直拦，靠页面轮询单向推进 |
| 2 | **高** | 重扫后落到 `leg=0` 单点腿 → 合成直飞 | `LNAV authority: source=ROUTE/SYNTH … leg=0 xtk=-2.12`（360 行）、204 行；`src=ROUTE/SYNTH` 20 次。null 腿（`firstWpt==lastWpt`）下转弯预判不成立 |
| 3 | **中高** | **ANP/RNP 转弯区误报**（监控口径缺陷，不是飞偏） | 3 次 `NAV UNABLE RNP: 2.94 / 2.08 / 2.10 nm`，直航段回落 1.56/1.26/0.81。`guidance.cpp:1101` 的 ROUTE 分支把 `abs(xtk)`（相对**入站直线段**）喂给 `updateRnp()`，RF 分支（826 行）却用 `abs(radialErr)`。90° 弧、R≈4.46 NM 时转 60° 偏离入站延长线约 2.8 NM 是**正常几何**：597/608/619 行 `xtk −2.07→−2.42→−2.80` 而 `course` 恒 68.7、飞机在正常转弯。代码注释也写明 ANP(trk) 是航迹保持误差，但告警没排除 `turnZone`/`flybyArcActive` |
| 4 | 中 | 弧段 / 转弯区没有横向回中 | `noxtk` 后 CDI 收敛只在直航段（`!flybyArcActive && turnProgress<=0`）；上面三行里 xtk 单调外扩却无任何回中动作，`course` 被钳住不动。若要修，该用 `radialErr`（相对计划圆）而不是 `xtk` |
| 5 | 中 | GPS CDI 源接管时的满坡度瞬态 | `src=GPS CDI` 20 次；191 行 `ovr=1`、`base 248.9→234.0`、`xtk −0.00→+0.97`，`bankCmd` 从 0 直接跳 **−25.0**（5 行内衰减到 0），触发点紧邻 192 行 `CDU scan begin`；179 行还有 `wpt=- leg=-1` 的空航路点状态 |
| 6 | 低 | 前馈 / 航段交接仍频繁 | `ff` 切换 6 次、`active` 变化 4 次、`base` 变化 4 次；`bankCmd` 范围 −25.0~+19.7、标准差 11.7。未造成反号但瞬态仍多 |
| 7 | 低 | 日志可读性 | 184 次重复 `held` 无去重（此前只给页面轮询加过去重，airnav 锚点侧没有），约占全文 15% |

**处理状态（2026-11-29 12:12，`…+cdi+seqfix`；12:4x 实机已验证通过，见 §8.0）**

> **RF 影响核实（12:16，用户决定：保持现状、先不改，等 ZULS 实飞验证）**
> - `guidance.cpp` 本轮 10 处编辑全在 ROUTE 分支（920–1427 行）；RF ARC 分支（`rfEngaged` / `rfNow` / 827 行的 `updateRnp(|radialErr|)`）零改动。
> - `WaypointBehind`、`ClampAdvancePastRfArcs` 原样搬到 `sequencing.h`（`ValidLatLon` → `SequencingPositionValid`，同一判断）。
> - **唯一的 RF 行为变化**：`ActiveFixReached` 对**单点 RF 腿**（扫描开始时活动腿正好是 RF 弧，`from == cur`，ZULS 起飞后才接管 / 重扫时会碰到）不再无条件放行，改为按 LEGS 行航向走弦投影守门（过入航垂线 1 NM+ / 出站回中 / 硬兜底）。弧可能被多守到接近出弧，极端时晚 1–2 NM 才切腿。**无单测覆盖。**
> - 若 ZULS 实飞出问题，最小修法：在 `sequencing.h` `ActiveFixReached` 的 `from == cur` 分支前加 `if (from == cur && isRf) return true;`（恢复 11-28 飞过 ZULS 那版的放行条件，#2 的 HC604 不是 RF 腿、不受影响）。
> - 12:4x 实机（§8.0）RF 弧 55 帧正常，但那次不是「扫描起始活动腿为 RF」的情形，单点 RF 腿**仍未实测**（§11 第 3 条）。

| # | 状态 | 改了什么 |
| --- | --- | --- |
| 3 | **已修（待实机）** | `guidance.cpp` ROUTE 分支的 `updateRnp()` 挪到转弯预判之后：弧上喂 `abs(radialErr)`（与 RF 分支同口径），弧完成后喂出站段 xtk，其余喂 `abs(xtk)`。单测：计划弧上 ANP < 0.6、无告警；偏离计划圆 1.5 NM 仍告警（对照组） |
| 1 | **已修一半** | `finishScan()` 改用 `RescanKeepIndex()`：page-1 索引只能把 `active` 往前推、不能往回拨。**纠正一个误读**：`route:` 里 2→1、2→1 那几次是重扫后航路重编号（页首掉一行，`activeId` 一直是同一个点），真正的回拨只有第 359 行 `scan done active=0`（page-1 索引在多秒扫描期间过期）。`held` 本身是守门在正确工作，不是互斗 |
| 2 | **已修（待实机）** | 两处：① `RouteLeg::inboundCourseTrueDeg`（LEGS 行印的航向）让 `ActiveFixReached()` 对首个**真实**航点也用合成入航线守门（动态伪点仍无条件放行）；② `SyntheticInboundCourse`：FMS 在转弯起始点把 CDI 航向 234→153 跳变时，合成入航线不再跟着转（这正是 ANP 2.94 与 `bankCmd −25` 的来源）。代价：跑道起飞的航路，首段单点腿会守到过闸门 ~1.5 NM（和其他航段同一放行条件） |
| 7 | **已修** | airnav 侧 `held` 按（当前点， 目标点）去重，每对只记一次 |
| 4 | **未改，加了观测量** | servo 日志新增 `rerr=`（相对计划圆的径向误差，+ = 圆外）。日志里的 `xtk` 是相对入站延长线的，弧上单调变大是几何不是偏差；下次飞行看 `rerr` 再决定要不要动回中 |
| 5 | **未改** | GPS CDI 接管瞬态（191 行）发生在起飞初期、航路尚未扫到的阶段，是 CDI 航向 249→234 跳变下纯比例控制的响应；暂不动 |
| 6 | **间接** | 多数 `active` 变化来自 #1/#2，修后应减少；待实机确认 |

另外顺手修了 `CIFP procedure: SUPA8D ,` 的空过渡名瑕疵（无过渡名时不再打印空格逗号）。

**验证盲区（不是 bug，必须知道）**：`CIFP procedure: SUPA8D , 4/4 fixes, 0 RF` 与
`CIFP RF legs: none in merged route`（202–203 行）—— 本轮 **0 条真实 RF 弧**，
`rftrack`、`arcguard` 与 RF 段制导律**完全没有被验证**；上述结论只适用于普通 fly-by
转角与直航段。程序名输出成 `SUPA8D ,`（过渡名为空时多了空格/逗号）是小的日志瑕疵，不影响几何。

**建议处理顺序**：① 修 #3（ANP 口径：转弯区改用 `radialErr` 或抑制告警，改动最小、立刻消掉
3 次误报）；② 修 #1/#2（给 airnav `held` 加去重、防止 scan 后 `active=0` 落到 `leg=0`，
这是所有瞬态的共同上游）；③ 用带 RF 弧的程序（ZULS `DEP28L/28R`）再飞一次补验证盲区。

### 8.2 结构性风险（长期）

1. **索引重扫**：`CDU scan done` 的回拨已在 `+seqfix` 里堵住（`RescanKeepIndex`，只进不退），但类本身仍无测试；11-29 12:4x 实机已验证（§8.0：`scan done` 0 次回拨，`activeId` 单向推进）。11:40 这轮真正的回拨只有 1 次（§8.1 #1），其余是重编号。注意重编号本身仍会换活动航段：伪点在 rescan 时消失导致的提前转弯是另一条未修的路径（§8.0a 残留 B、§8.0b）。
2. **`cdu_reader.cpp` 类本身仍零测试覆盖**：守门纯函数已抽到 `sequencing.h` 并有 33 项单测；下一步给 `finishScan` 的重编号逻辑和 `buildSnapshot` 补不依赖 XPLM 的纯函数测试。
3. **CDI 也会跳变**：换段时 FMS CDI 会切到新航段，直航段收敛已用 10° 航向差保护；单点腿的合成入航线现在由 `SyntheticInboundCourse` 承接跳变（2 s 持续才采纳、转弯区冻结）。11:40 的 `src=GPS CDI` 20 次、`bankCmd 0 → −25.0` 满坡度瞬态仍在（§8.1 #5，未改）；若要关闭收敛，`lnav_cdi_converge_enable=0`。
4. **`noxtk` 的代价**：CDI 收敛在 11:40 实机日志里**已验证有效**（直航段 `xtk −0.19 → −0.10`），但弧段 / 转弯区仍无回中（§8.1 #4），因为收敛被刻意限制在直航段。
5. **cfg 覆盖坑**：`SaveConfig()` 在退出时写回内存值（见 §0 第 3 条）。
6. **备份堆积**：机模目录 28 个 `.bak-*` + `win.xpl.old`（12-02）；根目录只剩 3 个 zip（1.2.54 / 1.2.55 / 1.2.56，分支测试包 12-03 已清理；`*.zip` 被 `.gitignore` 忽略，**删了 git 恢复不了**）。
7. **发布链路缺失**：无 remote、无 `gh`、无 tag；已跟踪文件已全部提交（12-02），分支 `tolix-turn` 未合并。`RELEASE_NOTES.md` 讲的是 1.2.55 发布版（`+cdi2+seqfix`），工作区版本串是 `+fdturn3`，**合并前别拿分支二进制配这份说明发布**。
8. **`docs/HANDOFF_DEEPSEEK_HARNESS.md` 过时**，路径 `E:\FF757 enhance` 已不存在。

---

## 9. 回退路径（三层，从快到全）

### A. 只改 cfg，不换二进制（最快）

| 目标 | 改法 |
| --- | --- |
| 关掉 RF 试验律，回 1.2.54 旧 fly-by 律 | `lnav_flyby_rf_lookahead_nm=0` |
| 恢复 legacy xtk 捕获 | `lnav_xtk_control_enable=1` |
| 关掉 CDI 收敛（纯航向保持） | `lnav_cdi_converge_enable=0` |
| CDI 收敛回到旧的「对准航点」律 | `lnav_cdi_converge_gain_deg_per_nm=0`（需 `+cdi2` 二进制） |
| 关掉弧上径向坡度反馈 | `lnav_bank_arc_radial_gain=0` |
| 关掉换段冻结 | `lnav_bank_leg_hold_sec=0` |

> 改完必须重启 X-Plane（cfg 只在启动时读一次），且要在进程退出后改。

### B. 换二进制（`win.xpl.bak-*`，每个备份 = 部署前的那一版）

| 备份 | 对应版本 |
| --- | --- |
| `win.xpl.bak-arcrudder`（12-06 08:4x 备份） | `1.2.77-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead+leadhold+arcrudder`（07:4x 部署、实飞「依然飞出去」，sha `B9EE6DE1…7DC1`）——**回退本次 `+leadintercept` 用它**（会复现 lead 窗 intercept 停滞、切点外漂 8°、弧中 rerr +0.66，§8.0z；注意该版 Save 丢 arc 键，回退后 cfg 调参退出即丢） |
| `win.xpl.bak-leadhold`（12-06 03:4x 备份） | `1.2.76-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead+leadhold`（12-06 03:1x 部署、03:3x 实飞「转的明显不对」后回退，sha `E6851925…82B4`）——重新部署 `+leadhold` 用它（会复现弧中卸坡/弧内切、ND 预计弧偏大，§8.0x/1g） |
| `win.xpl.bak-rollinlead`（12-06 03:1x 备份、07:4x 同 sha 再备份） | `1.2.75-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead`（12-05 22:3x 部署、深夜实飞 NINAS 仍飞出去；03:4x 曾回退恢复为机模；sha `A6A8B848…B993`）——回退 `+arcrudder`/`+leadhold` 用它（会复现 lead 窗卸坡/roll-out 钉限、预计线不贴弧，§8.0x） |
| `win.xpl.bak-ruddercoord`（12-05 22:3x 备份） | `1.2.74-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord`（12-05 21:5x 实飞 rudder 测试，sha `65025BC1…DC44`）——**回退 `+rollinlead` 用它**（会复现切点机翼近改平、预计线不贴弧，§8.0w） |
| `win.xpl.bak-turnleadbank`（12-05 备份） | `1.2.73-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank`（17:4x 部署、未飞，sha `350E0A97…57DA`）——**回退 `+ruddercoord` 用它**（方向舵协调默认关，回退即去掉 ruddercoord 模块） |
| `win.xpl.bak-turnholdident`（12-05 17:4x 备份） | `1.2.72-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident`（16:53 部署、17:0x 实飞，sha `453C7601…4CA0`）——**回退 `+turnleadbank` 用它**（会复现反向坡度进区弧外偏、预计线不收敛，§8.0u） |
| `win.xpl.bak-synthturn`（12-05 16:53 备份） | `1.2.71-EXPERIMENT+destakeover+vnavtrack+synthturn`（08:5x 部署、16:2x 实飞，sha `4F657724…0B86`）——**回退 `+turnholdident` 用它**（会复现重扫重编号丢弯过冲，§8.0t） |
| `win.xpl.bak-shortleg`（12-05 08:5x 备份） | `1.2.70-EXPERIMENT+destakeover+vnavtrack+shortleg`（12-04 18:12 部署、18:33 实飞，sha `67D151E8…C6978`）——**回退 `+synthturn` 用它**（会复现 DER24 重投影翻向，§8.0s） |
| `win.xpl.bak-cdi4`（12-03 19:3x 从 1.2.56 包内还原） | `1.2.56-EXPERIMENT+fdlead+cdi4+seqfix`（13:2x 部署、未飞；直航段 20 °/NM / 8° / 0.008）——回退「收敛调快」用它 |
| `win.xpl.bak-seqoutbound`（12-03 20:2x 备份） | `1.2.58-…+seqoutbound`（19:5x 部署、未飞；**回退本次守卫用它**，sha `289471F4…`） |
| `win.xpl.bak-seqguard`（12-03 19:5x 备份） | `1.2.57-…+destakeover+seqguard`（19:2x 飞过的那版；**回退本次修复用它**，sha `5F3A4ABD…`） |
| `win.xpl.bak-seqescape`（12-03 19:3x 备份） | `1.2.57-…+destakeover+seqescape`（19:2x 飞过、跳出 §8.0g 的那版，sha `20A6925B…`）——复现「提前 6 NM 转 100°」用它 |
| `win.xpl.bak-cdi3`（12-03 13:2x 备份） | `1.2.57-…+cdi3`（13:04 部署、未飞；收敛增益仍是 10 °/NM）——回退「慢一点收」用它 |
| `win.xpl.bak-bnkscale`（12-03 13:04 备份） | `…+turnhold+bnkscale`（06:52 构建、06:5x 部署、实飞四轮，sha `3D7EF122…`）——**回退到 0.1 NM 停车那版就用它** |
| `win.xpl.bak-turnhold-1203`（12-03 06:5x 备份） | `…+turnhold`（22:08 部署、06:2x 实飞的那版，sha `788E97DC…`）——**回退 `+bnkscale` 就用它**（AND 处 3.4° 小弯会再摆 6.8°） |
| `win.xpl.bak-latchfix`（12-02 21:42 备份） | `…+latchfix`（21:41 部署、21:5x 实飞的那版，sha `962B9BB3…`）——**回退 `+turnhold` 就用它**（会复现「转弯被换腿提前拆掉」的过冲，§8.0d） |
| `win.xpl.bak-fdturn3`（12-02 22:09 由 fdturn3 包还原；**该 zip 12-03 已删**，只剩这份 .bak） | `…+fdturn3+cdi2+seqfix`（06:43 构建、21:2x 实飞，sha `3577BB0C…`）——回退 `+latchfix` 用它（会复现 HC604 后的航向卡死） |
| `win.xpl.bak-fdturn2`（12-02 06:43） | 分支第一版 `…+fdturn2+cdi2+seqfix`（06:18 构建、06:2x 实飞的那版，sha `CCC72790…`）——**回退 `+fdturn3` 就用它** |
| `win.xpl.bak-fdturn`（12-02 06:1x） | 1.2.55 发布版二进制 `…+noxtk+cdi2+seqfix`（= 包内 `win.xpl`，sha `A74E1125…`）——**回到 1.2.55 发布版就用它**；cfg 须把 lead / bank / rate 改回 1.4 / 17,20 / 6（该版没有 `lnav_turn_mode`） |
| `win.xpl.bak-cdi2`（11-29 12:51） | `…+cdi+seqfix`（12:12 部署、12:4x 实机的那版，sha `D3CCD786…`）——**回退 `+cdi2` 就用它** |
| `win.xpl.bak-seqfix`（12:12 已创建） | `…+noxtk+cdi`（11:28 部署、11:40 实机的那版，sha `C9D60C66…`） |
| `win.xpl.bak-cdiconv` | `…+noxtk`（本次部署前） |
| `win.xpl.bak-noxtk` | `…+hold02r`（roll-out 钳制版） |
| `win.xpl.bak-rollcap` | `…+hold02` |
| `win.xpl.bak-hold02` | `…+hold0` |
| `win.xpl.bak-hold0` | `1.2.55-EXPERIMENT+arcguard`（09:55 那版，hold=0.5） |
| `win.xpl.bak-arcguard` | `1.2.55-EXPERIMENT+rfstyle`（用户最初说"效果好"的版本） |
| `win.xpl.bak-rfstyle` | `1.2.53+…+turnhold`（试验开始前机模里的最后一版） |
| `win.xpl.bak-1113` / `1236` / `leadmerge` / `legseq` / `rftrack` / `turnhold` / `cornerhold` / `flybyhold` / `synthfix` / `arcfull` / `bank20` / `arcradial` / `arcfix` / `gain4` / `leghold` / `rfdiag` | 依次对应 1.2.36 → 1.2.52 各版 |

不确定某个备份是哪版时，直接读二进制里的版本串：

```bash
strings -n 10 "路径/win.xpl.bak-XXX" | grep -m1 "1\.2\."
```

复制回机模前先确认 X-Plane 已退出，并同步把 cfg 调回该版本对应的值。

### C. 完整回到试验前（1.2.54 定版）

`backup-v1.2.54/` 含 `MANIFEST.txt`（逐文件哈希）、`src/`、`tests/`、文档、`build__dist__64__win.xpl`（1.2.54）、`757LVNAVPlus-win-1.2.54.zip`、`deployed-win.xpl`（当时的 1.2.53）、`757LVNAVPlus.cfg`。按 MANIFEST 还原即可。

---

## 10. 日志判读速查

主日志：`Output/757LVNAVPlus.log`（每次启动重写）。servo 行字段：

| 字段 | 含义 |
| --- | --- |
| `src` | `ROUTE` / `ROUTE/SYNTH` / `RF ARC` / `GPS CDI` |
| `track` / `bank` | 实际磁航迹 / 实际坡度 |
| `base` / `course` | 当前航段基准航向 / 目标航向（磁） |
| `corr` | `course - base` |
| `xtk` / `dist` | 交叉航迹（NM）/ 到航段终点距离 |
| `bankCmd` / `tb` | 坡度指令 / `turnBankValid` 与计划前馈坡度 |
| `ff` / `tz` | 是否使用坡度前馈 / 是否在转弯区 |
| `rem` / `tan` / `arc` | 剩余距离 / 起转切线距 / 已转角度 |
| `rerr` | 相对**计划圆**的径向误差（NM，+ = 圆外）；`+seqfix` 起才有，弧上为真值，非弧段为 0 |
| `fd` | 实际写出的 FD 杆位（经领先限幅与 slew）；`+fdturn3` 起才有。转弯中 servo 每秒一行（其余 5 s 一行） |
| `w` / `tot` / `ro` | FD 转弯律（`lnav_turn_mode=1`）：前馈权重（切点前渐入 0→1、末段渐出）/ 转弯角 / 改出窗口 |
| `cdi` | 直航段收敛实际使用的 CDI 偏差（NM，+ = 需右转）；`+cdi2` 起才有，未收敛时 0 |
| `active` / `next` | 活动点索引 / 下一腿 |
| `ovr` | `lnavOverride` |

**正常判据**

- `ff=1` 时 `bankCmd` 与 `tb` 同号；弧度 `arc` 单调增到总转角后换段；
- `corr` 不应超过总转角（左转 90° 时约 −90）；`course` 不低于/高于出站航向；
- 换段时 `bankCmd` 不变号、`bank` 不越过 0 变正；
- `ANP` 不飙升（曾出现 `NAV UNABLE RNP: ANP 7.99 nm exceeds RNP 2.00 nm`）；**弧上 `xtk` 单调变大是几何**（相对入站延长线），看 `rerr` 才知道是否真的偏出计划圆。

**异常信号**

- `+25.0` / `-25.0` 突然反号 → 前馈放弃或换段瞬态；
- `CDU active sync held (fix ahead)` 成片刷屏 → 排序层互斗（`+seqfix` 起每对只记一次，若仍成片说明是不同的点对在反复切换）；
- `CDU scan done … active=1` 反复出现 → 先看 `route:` 段的 `activeId=`，**同一个点就是重编号（正常）**，变了才是回拨；
- `src=ROUTE/SYNTH` 长期不变 → 停在单点腿或动态伪点上；
- **servo 行的 `active=` 不跟着 `route:` 段的 `activeId` 走**、`course` 钉在出站航向、`tz=1` 过点后不归零 → 转弯锁存咬住了反向腿（§8.0c）；看 `route:` 段 `wpt[0]` 的伪点坐标是否跑到了下一个航点之后；
- `fd` 与 `bank` 长期差 10° 以上、或 `fd` 顶在 ±25 → 杆领先限幅没生效（第一版 `+fdturn2` 的症状；查 `lnav_turn_fd_max_lead_deg` 是否为 0）；
- 弧上 `rerr` 超过 ±0.1 NM → 起转太晚或坡度不够（看 `w` 的渐入时机、`lnav_turn_fd_roll_in_lead_sec`）。

常用检索：

```bash
L="E:/SteamLibrary/steamapps/common/X-Plane 12/Output/757LVNAVPlus.log"
grep "LNAV servo" "$L" | tail -30
grep -nE "CDU active|CDU scan|CDU advance|^route:|activeId=|CIFP procedure" "$L" | tail -40
grep -c "held (fix ahead)" "$L"
```

---

## 11. 待验证与下一步建议

1. **`+turnhold` 首飞验证**：22:08 已部署（上一版 `+latchfix` 在 `win.xpl.bak-latchfix`，`+fdturn3` 在 `win.xpl.bak-fdturn3`），cfg 无新键、无需改。`+latchfix` 那班已确认：卡死消失、航向正常切腿、无 `NAV UNABLE RNP`；新问题是换腿把没转完的弯拆掉（§8.0d）。实机要看的点：
   - **换腿时刻**：CDU 切到下一腿之后 servo 行的 `base` 应**保持旧腿航向**（日志里 `note` 带 `(leg latch)`），`w` 继续按原计划淡出、`arc` 继续增长到 `tot`，**不要在弧 42/58.8 处一跳把 `bankCmd` 从 25 砍到 13.6**；
   - 出弯：航迹应停在出站航向上，跨航线过冲从 1.2° 降到 ~0.2° 以内，峰值 `xtk` 从 0.19 NM 降到 0.05 NM 以内；
   - 释放：机翼对上出站航向 2° 内才交给直航段律（此时 `base` 才变成新腿航向）；
   - 反向检查：**转弯不能再出现卡死**（`active=` 要跟着 `activeId` 走），弧转完后 `turnProgress` 到 1；
   - 下面是 FD 转弯律原有的看点：
   - `fd` 始终领先 `bank` 不超过 ~8°，稳态滚转约 1.6°/s，`fd` 不再顶 ±25；
   - 进转弯区 `w` 从 0 平滑升到 1，`bankCmd` 不再一帧跳到满坡度；
   - 弧上 `rerr` 在 ±0.05 NM 内，改出过冲小；
   - 已知（`+fdturn3` 实飞）：逆风分量大时杆/坡度会顶在 25° 限幅（计划半径按地速算），这是指令饱和不是失步；切点处坡度只有 4–5°。
   - 调参：嫌转得早 `lnav_turn_fd_roll_in_lead_sec` 12→2 或 0；落弧外升到 4 或提高 `lnav_bank_rate_deg_s`；改出过冲加 `lnav_turn_fd_roll_out_margin_deg`；想转快 `lnav_turn_fd_max_lead_deg=10`。
   - （11-29 的 `+seqfix`、`+cdi2` 已分别在 12:4x、13:0x 验证通过，见 §8.0 / §8.0a。）
1b. **直航段收敛速度（`+cdi4`，待飞，§8.0f）**：门限 0.008 NM + 死区旁路 + 增益 20 °/NM / 上限 8°（e 折 2.9 NM）。首飞后看状态窗 `xtk` 回落速度（0.15→0.03 约 1.6τ ≈ 4.5 NM / 35 s @450 kt，旧增益是 9 NM）、`bankCmd` 是否有小幅摆；若摆，把 `lnav_cdi_converge_gain_deg_per_nm` 退回 15；若仍慢且日志里 `cdi` 常为 0，说明卡在 CDI 静默（40% 帧），下一步是把自算偏差喂进同一条收敛律（非 xtk 直控），需用户确认。

1c. **`+seqguard` 首飞验证（§8.0g）**：过 `(500)` 后、离 PD311 还有 6 NM 时**不应**出现 `CDU stall escape`，`base` 应保持 147°/22° 一线直到真正过点；若又跳出，查日志里 `airnavDist` 与 `ActiveFixReached` 的投影，别只放宽 `kOverflownCrossNm`（那会回到这次的老路）。

1d. **`+synthturn` 首飞验证（§8.0s）——已于 12-05 16:2x 实飞确认有效**：HC601 弯中 FMS 切腿 + DER24 重投影后 `base` 保持 249.2、`src=ROUTE/SYNTH`、`tot=89.8 tb=1/-22.0` 直到改平释放，未再翻向（§8.0t）。该班「轻微过冲」另有真因（重扫重编号丢弯），见 1e。

1e. **`+turnholdident` 首飞验证（§8.0t，16:53 已部署，待首飞）**：同一条 ZSHC RWY24 离场，HC307/HC306 弯中重扫删点（日志 `wpts` 计数下降、`wpt[0]` ident 前移）后看 servo 行：`base` 应保持入航向、`tot/arc/tb` 不丢，弯飞到改平释放；track 不再过出航向约 3.3°、不再伴短暂 `NAV UNABLE RNP`。若仍丢弯，查 `latchedCornerId_` 是否在两处武装点都捕获、重解析是否被 RF/禁用分支提前清掉。

1f. **`+rollinlead` 首飞验证（§8.0w）——已于 12-05 深夜实飞：lead 时序有效（w 切点前到 1），但 NINAS 弧仍飞出去**：真因是 bank 命令组装 lead/roll-out 窗 trackErr 对抗前馈（切点 bank -9.7、roll-out 钉 -25），见 §8.0x，已由 `+leadhold` 修复。

1g. **`+leadhold` 首飞验证（§8.0x）——12-06 03:3x 实飞「转的明显不对」，03:4x 用户指示回退 1.2.75**：日志 `.workbuddy/log-1206-leadhold.log` 显示 lead 窗/切点坡度已修复（切点 bank -20.4→-22），但弧中 bankCmd 被卸（-12.8→+0.3）、rerr 负（弧内）、xtk 至 -1.7 NM，ND 预计弧偏大。用户定调需方向舵辅助 → §8.0y `+arcrudder`（1.2.77）接续修复。

1h. **`+arcrudder` 首飞验证（§8.0y，12-06 07:4x 已部署，待首飞）**：同航段 NINAS 90.3° 左弯等：弧中 `rerr` 峰 <0.1 NM（不再弧内切 −0.17）；RUDDER 日志 `assist` 随 rerr 反号入/出弯、随 `w` 淡入淡出（lead 渐起、roll-out 归零）；`xtk` 收敛；ND 预计线贴洋红弧；无 beta 发散/fight 释放。读 `Output/757LVNAVPlus.log`（先拷 .workbuddy/）核对。辅助太弱/太猛调 `rudder_coord_arc_k`（0.1-0.5）/`rudder_coord_arc_max`（cfg 仅 X-Plane 退出后改）。
    - **12-06 08:xx 首飞日志核对（`.workbuddy/log-1206-arcrudder.log`）**：assist 随 rerr 反号 27/27 正确（含过零翻转 L767→L789、L1607→L1690）、死区/w 淡入淡出/0.08 限幅全正确；但 NINAS 段 rerr 仍涨至 +0.80 NM、assist 钉 0.08 → 权限不足。**调参已于 12-06 上午 X-Plane 退出后写入并回读校验：`rudder_coord_arc_k=0.4`、`rudder_coord_arc_max=0.15`**（cfg：`X-Plane 12/Output/preferences/757LVNAVPlus.cfg`，现无 arc 键走默认；X-Plane 运行中禁改）。注意总限幅 `rudder_coord_max=0.25` 未动：深坡度时协调 raw≈−0.16，assist 仍会被总限幅压缩，若仍不足下一步提总限幅。L1102-1114 beta −7°/rollRate −169°/s 段用户确认未动杆、疑摇杆轴飘（外部扰动），插件保护未释放。

1i. **`+rolloutremain` 首飞验证（§8.0aa，1.2.79 已于 12-06 09:1x 部署、10:2x 实飞）**：实飞结论——改出时机本身没再被抱怨，但 40.6/49.3/58.8/74.0° 四个弯都在切点附近出现「坡度掉到 0 → 3° → 顶 25°」的震荡（§8.0ab）。1.2.80 的拆分方案未飞即回退，仍是待解问题：下一步可考虑在切点附近对切点误差项加死区/限幅，或让前馈权重在切点后继续压着径向项绝对值，而不是再动 k_track 整体增益。**同航段仍要核对**：改出窗内 `w` 应保持 **1.00** 直到 servo 行 `rt≈8`（旧版在 arc 62/90、`rt`=24.8 时就掉到 0.98）；弧末 `rt` 应 ≤2–3°（旧版 9.2°）；出弯后无反向补正、无 `net=1`。仍偏早 → `lnav_turn_fd_roll_out_err_deg` 加 10–12；过冲出航向 → 降到 6。旧 cfg 里的 `lnav_turn_fd_roll_out_tail_sec` / `_margin_deg` 已在 12-06 09:1x 的 cfg 更新中移除。

1j. **`+alphaaoa+vsint` 首飞验证（§8.0ac，1.2.81 已于 12-06 11:5x 部署，未飞行）**：同航段（VNAV PTH 下降，reqVS −2800…−3100）看五件事：
    - servo 行 `aoa=` 应在 **1.5–3.5°**（不是 0、不是 3.28 的硬值），`g=` 与 `req` 匹配：`g ≈ req/(GS×101.3)`；
    - `tgt` 应比 1.2.79 低 **0.5–1.2°**（1.2.79 那班 `tgt` 常年 −0.6，实际需要 −1.4）；
    - `vs` 应真正追上 `req`（1.2.79 差值恒定 520–645 fpm），`i=` 在 ±0.3° 内小幅漂移、**不应顶到 ±2.0**；
    - `pathErr` 应从三位数在三到五分钟内收到 **±100 ft**（1.2.79 卡在 +965 不收敛，五分钟缓慢变大）；
    - 若 servo 行 note 出现 **`(bias)`**，说明 α 没读到（dataref 缺失/被门控），此时行为等同 1.2.79，需要查 `sim/flightmodel/position/alpha`。
    调参：`tgt` 抖/`vs` 在 target 附近来回 >150 fpm → `vnav_takeover_kp` 0.6→0.45，或 `vnav_takeover_ki` 4e-5→2e-5；收敛太慢 → `ki` 提到 6e-5；积分顶限幅说明还在追大偏差（正常，等它收）。A/B 对照：cfg 加 `vnav_takeover_alpha_ff=0` 即回到 1.2.79 的偏置律，不需要换二进制。

2. 若出现新的抽动：先分清是转弯还是直航段。转弯像第一版（杆顶限幅、飞机不跟）→ `lnav_turn_mode=0` 回旧前馈律（不换二进制；再把 lead / bank / rate 改回 1.4 / 17,20 / 6 才是完整 1.2.55 行为）；直航段左右摆 → `lnav_cdi_converge_enable=0`。换二进制的回退见 §9B，改 cfg 都要在 X-Plane 退出后做。
3. **RF 还差一个情形没实测**：11-29 12:4x 那轮 RF 弧 55 帧正常（§8.0），`rftrack` / `arcguard` 已过实机；但 §8.1 里「扫描开始时活动腿正好是 RF 弧」的单点 RF 腿（放行条件变了，用户决定先不改）仍没飞过——ZULS `DEP28L/28R` 起飞后再让插件接管一次即可补上。
4. **继续补 `cdu_reader.cpp` 的测试**：`sequencing.h` 已覆盖守门纯函数（33 项），下一步把 `finishScan` 的重编号/保留逻辑和 `buildSnapshot` 的几何合成抽成纯函数再测，这是当前最高价值的工程债。
5. 实机定版后再做发布收尾：确定一个版本号 → 同步 `src/version.h`、`CHANGELOG.md`、`RELEASE_NOTES.md`、`docs/CONFIG.md` → 重新打包 → 核对两个 sha → 清理机模 `.bak`。
6. GitHub 发布：需先提供仓库 URL 配 remote；无 `gh` CLI，push/上传需凭据或 GitHub Desktop。模板：
   ```bash
   gh release create vX.Y.Z 757LVNAVPlus-win-X.Y.Z.zip \
     --title "757 LNAV/VNAV Plus X.Y.Z" --notes-file RELEASE_NOTES.md
   ```
7. 提交前注意：`*.zip`、`win.xpl`、`backup-*.xpl`、`*.pdb` 均被 `.gitignore` 忽略。
8. **`tolix-turn` 实机通过后合并**：同步 `README.md` / `RELEASE_NOTES.md` / `docs/CONFIG.md`（前两者仍描述 1.2.55 发布版）→ 定版本号 → 合并到 `master` → 重新打包。合并前机模跑的分支二进制不要配 1.2.55 的说明发布。
9. **看日志前先拷贝**：`757LVNAVPlus.log` 每次 X-Plane 启动都重写（06:2x 那班已丢）。飞完在退出或重启前先 `cp` 一份。

---

## 12. 关键文件与校验值

| 文件 | 大小 | SHA-256 |
| --- | --- | --- |
| `build/dist/64/win.xpl` = 机模 `win.xpl`（`1.2.72-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident`，12-05 16:2x 构建、16:53 部署、**未飞行**） | 3,651,976 B | `453C76013C57EC74ED8B2D1A25E622BDFF30EA22A0193EBB453FD501160D4CA0` |
| `win.xpl.bak-synthturn`（`1.2.71-…+synthturn`，08:5x 部署、16:2x 实飞，16:53 备份） | 3,649,865 B | `4F6577242B19DCAAFB701EBA63AC5166DDB984DA972B39A6CF149448AE6D0B86` |
| `win.xpl.bak-shortleg`（`1.2.70-…+shortleg`，12-04 18:12 部署、18:33 实飞） | 3,649,865 B | `67D151E8088F9933195D82141D8CB5FE36DEDE999099D442598A7841AC9C6978` |
| `win.xpl.bak-seqoutbound`（`1.2.58-…+seqoutbound`，19:5x 部署、未飞） | 3,643,792 B | `289471F45C42A1968EC403D699F29C3C6DD67DE2FA05DE4B07C4C7A150F6A547` |
| `win.xpl.bak-seqguard`（`1.2.57-…+seqguard`，19:2x 飞过） | 3,642,166 B | `5F3A4ABD9A949A9C3045DD0CA6DFDD1754A875A7BCF6B6719457FACE6C347459` |
| `win.xpl.bak-cdi4`（`1.2.56-EXPERIMENT+fdlead+cdi4+seqfix`，13:2x 部署、未飞） | 3,633,874 B | `4F0FEA26540044C163327AE24DDE711F1C5C5604E5AE25D080349444D19763E0` |
| `win.xpl.bak-seqescape`（`1.2.57-…+destakeover+seqescape`，19:2x 飞过） | 3,641,654 B | `20A6925BD17A3A2498BE3A3BEBA4A4B1ABE7190A121ED29B71DCC9DF35E57521` |
| `757LVNAVPlus-win-1.2.79.zip`（12-06 10:3x 打包，16 项，根目录 `757LVNAVPlus/`，`64/win.xpl` 排第一，含 README / CHANGELOG / RELEASE_NOTES；包内 `RELEASE_NOTES.md` 的 Package 与 zip SHA 两行为占位） | 1,075,603 B | `A6E059EA1AC18B80A4A3B47D8C4C68DA7F653AC53DB58CAA9220783E68BE6CD1` |
| `757LVNAVPlus-src-1.2.79.zip`（12-06 10:4x，62 项 = `git ls-files`，含更新后的 RELEASE_NOTES） | 472,824 B | `F6A0A2AE2DC3053B385B460ED3106093FFA7636C1B631A44AF3A4AEFD3A08900` |
| `757LVNAVPlus-win-1.2.56.zip`（12-03 13:2x 重打，15 项，根目录 `757LVNAVPlus/`，`64/win.xpl` 排第一，含 README / CHANGELOG / RELEASE_NOTES；包内 `RELEASE_NOTES.md` 的 Package 与 zip SHA 两行为占位） | 1,034,956 B | `88D984BDBC9F9BCA544FCACB514CCCAADA663A00F6DF4EB4BE8ED96495D2ED30` |
| `win.xpl.bak-cdi3`（`1.2.57-…+cdi3`，13:04 部署、未飞；增益 10 °/NM） | 3,633,874 B | `3CC4BD5DABF2BAA8972E435957BDE25220267631B95D43FCBF3C7989784857CD` |
| `win.xpl.bak-bnkscale`（`+…+turnhold+bnkscale`，06:52 构建、06:5x 部署、实飞四轮） | 3,633,362 B | `3D7EF122E04455650E19DE4D1F0238CEC5C7F49D10114A6B8EDB2EF25D9AB76C` |
| `win.xpl.bak-turnhold-1203`（`+…+turnhold`，22:08 构建、06:2x 实飞） | 3,632,850 B | `788E97DCCBFFE71A6507A1274343602F7B3EC820559A642B49F633EFD5355F7C` |
| `win.xpl.bak-latchfix`（`+fdturn3+cdi2+seqfix+latchfix`，21:40 构建、21:5x 实飞） | 3,623,105 B | `962B9BB30078CB555CA71245E47E9334B05BD43FFC8381706C900F4C575027EF` |
| `win.xpl.bak-fdturn3`（`+fdturn3+cdi2+seqfix`，06:43 构建、21:2x 实飞） | 3,623,105 B | `3577BB0C4BDD98484109496D85CE689097B15E084BB6AEF8C2981F5320FE93B9` |
| `win.xpl.bak-fdturn2`（分支第一版，06:2x 实飞） | 3,621,569 B | `CCC72790D512726269039DB0AED688024D8790FD6953B5A7B67D5CB3511F6ABB` |
| `win.xpl.bak-fdturn`（1.2.55 发布版二进制 = 包内 `win.xpl`，11-29 13:0x 实飞） | 3,617,665 B | `A74E112536B8DD78D5F19D87590975661D0F988C0D52A0450A01868AF321A4D4` |
| `757LVNAVPlus-win-1.2.55.zip`（13:50 打包，15 项，根目录 `757LVNAVPlus/`，`64/win.xpl` 排第一，内含 win.xpl = build/dist；含 README 与 RELEASE_NOTES，后者头部的包大小/zip sha 为占位） | 1,016,458 B | `C7F2273111658EBD91202E878B0622B08FF9C7AC1A0F13296AA66D47AFBBB3DB` |
| `win.xpl.bak-cdi2`（`+cdi+seqfix`，12:12 部署、12:4x 实机） | 3,617,153 B | `D3CCD7865687DF0161C3C3FFD09A84C83A64DF3336E8D88350E58E53C39BF549` |
| `win.xpl.bak-seqfix`（`…+noxtk+cdi`，11:40 实机的那版） | 3,607,515 B | `C9D60C662C6291BC52ABF6DAF1C88B990FBFFE8F5EC9690EE474ED0B6011C6F6` |
| `757LVNAVPlus-win-1.2.54.zip` | 992,826 B | `71BAA19E864AFE291AC6081DC19E6348E08709A5A04685D9E387363D73F903B7` |
| 定版包内 `win.xpl` | — | `1145A55251164A3B909F295CA03F46F090C6109370012C5136EFC2424AD55C61` |
| `RELEASE_NOTES.md` | 12,782 B | `C490ACB87A57A26F4D3D7586FC861D35FE620AA9CA8AEC0F61D3128633D07E9E` |

配套文档：`README.md`（中英双语，已同步到 1.2.79 的转弯律与键名）、`CHANGELOG.md`（全版本）、`docs/CONFIG.md`（配置全表）、`docs/DATAREFS.md`、`docs/USAGE.md`、`RELEASE_NOTES.md`（1.2.79 发布说明正文）。
