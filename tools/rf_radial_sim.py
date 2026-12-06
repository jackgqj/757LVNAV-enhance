"""RF arc capture: how fast does the radial loop pull the aircraft back?

Reproduces the plugin's bank law for an RF leg and sweeps the radial gain /
clamp so the recovery time can be read off instead of guessed.

Law (see ComputeBankTarget in src/plugin.cpp, useFeedForward branch):
    rot        = clamp(atan2(radialErr, 1 nm), +/-30)     # course intercept
    desired    = tangent(current radial) + turn_dir * rot
    corr       = clamp(0.3 * bankKTrack * trackErr, +/-trimMax)
    corrRadial = ArcRadialBankCorrectionDeg(radialErr, rate, turnBank,
                                            gain, damp, maxDeg)
    bankCmd    = turnBank + corr + corrRadial              (clamped to bankMax)
    dbank/dt   = clamp(0.2 * (bankCmd - bank), -3, +3)    # FF757 roll response

Coordinates are compass (x east, y north, angles clockwise from north).
Run: python tools/rf_radial_sim.py
"""
import math

G = 9.80665
NM = 1852.0
KTS = 0.514444


def norm180(a):
    return (a + 180.0) % 360.0 - 180.0


def arc_radial_corr(err, rate, turn_bank, gain, damp, max_deg):
    if gain <= 0.0 or max_deg <= 0.0 or abs(err) <= 0.1:
        return 0.0
    raw = gain * err + damp * rate
    capped = max(-max_deg, min(max_deg, raw))
    limit = max(0.0, abs(turn_bank) - 0.5)
    sign = 1.0 if turn_bank >= 0.0 else -1.0
    return sign * max(-limit, min(limit, capped))


def run(radius_nm, gs_kt, err0_nm, turn_dir=1, sweep_deg=24.4, *,
        gain=4.0, damp=6.0, max_deg=4.0, trim_max=4.0,
        bank_k_track=1.4, bank_max=25.0, dt=0.05, t_max=240.0):
    v = gs_kt * KTS
    r_plan = radius_nm * NM
    turn_bank = turn_dir * math.degrees(math.atan2(v * v, G * r_plan))

    radial = 270.0                      # entry radial, west of the centre
    r = r_plan + err0_nm * NM
    x = r * math.sin(math.radians(radial))
    y = r * math.cos(math.radians(radial))
    track = 0.0                         # tangent on a right-hand arc
    bank = 0.0
    last_err = err0_nm
    t = 0.0
    settled = None
    peak = abs(err0_nm)
    max_cmd = 0.0
    while t < t_max:
        radial = math.degrees(math.atan2(x, y)) % 360.0
        r = math.hypot(x, y)
        err = (r - r_plan) / NM
        rate = (err - last_err) / dt if t > 0.0 else 0.0
        last_err = err
        tangent = radial + turn_dir * 90.0
        rot = max(-30.0, min(30.0, math.degrees(math.atan2(err, 1.0))))
        desired = tangent + turn_dir * rot
        track_err = norm180(desired - track)
        corr = max(-trim_max, min(trim_max, 0.3 * bank_k_track * track_err))
        corr_radial = arc_radial_corr(err, rate, turn_bank, gain, damp, max_deg)
        cmd = max(-bank_max, min(bank_max, turn_bank + corr + corr_radial))
        max_cmd = max(max_cmd, abs(cmd))
        bank += max(-3.0 * dt, min(3.0 * dt, 0.2 * (cmd - bank) * dt))
        bank = max(-bank_max, min(bank_max, bank))
        track = (track + math.degrees(G * math.tan(math.radians(bank)) / v) * dt) % 360.0
        x += v * math.sin(math.radians(track)) * dt
        y += v * math.cos(math.radians(track)) * dt
        peak = max(peak, abs(err))
        if settled is None and abs(err) < 0.1 and t > 5.0:
            settled = t
        swept = (radial - 270.0) * turn_dir % 360.0
        t += dt
        if swept > sweep_deg:
            break
    return settled, peak, t, max_cmd


CASES = [
    ("entry 0.9 NM outside, R14.1 / 350 kt, 24 deg",
     dict(radius_nm=14.1, gs_kt=350.0, err0_nm=0.9, sweep_deg=24.4)),
    ("mid-arc 0.5 NM inside, R6.0 / 300 kt, 39 deg",
     dict(radius_nm=6.0, gs_kt=300.0, err0_nm=-0.5, sweep_deg=38.9)),
]

GRID = [
    ("1.2.65  g4  max4  trim4", dict(gain=4.0, max_deg=4.0, trim_max=4.0)),
    ("1.2.66  g8  max6  trim10", dict(gain=8.0, max_deg=6.0, trim_max=10.0)),
    ("g10 max8  trim10", dict(gain=10.0, max_deg=8.0, trim_max=10.0)),
    ("g12 max10 trim10", dict(gain=12.0, max_deg=10.0, trim_max=10.0)),
]


def main():
    for title, kw in CASES:
        print(f"\n== {title}")
        print(f"{'law':26} {'t<0.1NM':>9} {'peak':>6} {'|cmd|max':>9} {'flown':>7}")
        for name, params in GRID:
            t_set, peak, flown, max_cmd = run(**kw, **params)
            s = f"{t_set:8.1f}s" if t_set else "   never"
            print(f"{name:26} {s:>9} {peak:6.2f} {max_cmd:8.1f}° {flown:6.0f}s")


if __name__ == "__main__":
    main()
