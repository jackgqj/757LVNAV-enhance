# FF757 RF review — 2026-12-22

Evidence used for the `1.2.93` RF changes (`HANDOFF.md` §8.0as).

- `rffix_flight_757LVNAVPlus.log` — snapshot of the FF757 1.2.92 `+rffix`
  flight log (`Output/757LVNAVPlus.log`, 2026-12-17 21:12, 402,836 bytes).
  614 `src=RF ARC` servo frames in 20 blocks; 7 `src=ROUTE rfx=1` exit-bridge
  frames.  Before the last R12/75° arc, `active=2 next=3` shows 28 ordinary
  fly-by frames (`tz=1 tot=37.7`, line 2179–2267) — the exit-chord half-angle.
  Line 2268 captures `rerr=-0.44`, track 91.2 vs tangent ~69.5°.  Lines
  2417/2426 show the unbounded inside gain reversing bank (−9.0 → −13.6°;
  the next frames reach lower); the final arc contains 38/107 frames with
  `bankCmd` opposite the planned turn.
- `rf_control_sim.py` — host comparison model used to choose the FF757
  adaptation.  It is **not** a flight-qualification model.  It compares the
  unbounded LR330 port with bounded variants using polar kinematics and the
  FF757 FD slew (3°/s), slow roll response (0.2°/s per degree of bar gap, 3°/s
  cap) and 1 s delay.  The final law is `law_rf757_candidate()` and mirrors
  `src/rf_bank.h` / `tests/rf_bank_tests.cpp`.

Run: `python rf_control_sim.py` from this directory.

Result summary (right R12, 230 kt, 75° normal tangent entry; final radial error
and maximum bank against the turn):

- final `1.2.93` law: final |rerr| < 0.001 NM, peak 0.008 NM, no reverse bank;
- logged inside-error frame (`rerr=-0.13`, target 111.9, track 127.4, nominal
  8.4°): old LR port −13.6°; adapted law −2.6°;
- boundary-case angle offset +45° (stress): unbounded LR port uses the full
  −25° reverse; adapted law stays within 8° and still converges in the host
  model.

The full set of C++ assertions is in `tests/rf_entry_test.cpp` and
`tests/rf_bank_tests.cpp`; all 1006 checks (10 suites) pass.
