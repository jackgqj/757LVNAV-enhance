"""Host RF tracking comparisons for the FF757 RF review (2026-12-22).

This is an analysis model, not a flight-qualified simulation. It uses polar
kinematics and a simple FD/bank lag fitted to the FF757 flight notes so the
LR330 port and candidate laws can be compared on the same scenarios.

Axes: radial bearing from circle centre (clockwise from north), track true
clockwise from north, bank negative for a left arc. Positive radial error is
outside the circle.
"""
import math
from dataclasses import dataclass

G = 9.80665
NM_M = 1852.0
KT_MPS = 1852.0 / 3600.0


def norm180(x):
    return (x + 180.0) % 360.0 - 180.0


def clamp(x, lo, hi):
    return max(lo, min(hi, x))


def arc_radial_bank_correction(err, rate, turn_bank, gain=8.0, damp=8.0, max_deg=6.0):
    if gain <= 0.0 or max_deg <= 0.0 or not math.isfinite(err) or abs(err) <= 0.1:
        return 0.0
    rate = rate if math.isfinite(rate) else 0.0
    raw = gain * err + damp * rate
    capped = clamp(raw, -max_deg, max_deg)
    limit = max(0.0, abs(turn_bank) - 0.5)
    sign = 1.0 if turn_bank >= 0.0 else -1.0
    return sign * clamp(capped, -limit, limit)


def fallback(turn_bank, track_err, k_track, max_bank, trim_max):
    corr = clamp(0.3 * k_track * track_err, -trim_max, trim_max)
    cmd = turn_bank + corr
    if cmd * turn_bank < 0.0:
        return turn_bank
    return clamp(cmd, -max_bank, max_bank)


@dataclass
class State:
    turn: int
    nominal_bank: float
    track_err: float
    tangent_err: float
    radial_err: float
    radial_rate: float
    desired: float
    track: float
    tangent: float
    bank_cmd: float
    actual_bank: float
    arc_deg: float
    total_deg: float
    radial_now: float
    nominal_now: float


def law_old_generic(s, k_track, max_bank, dt):
    # FF757 1.2.91 generic feed-forward + radial, no direction gate here
    # (the gate is counted separately in the analysis).
    trim_max = 10.0
    corr = clamp(0.3 * k_track * s.track_err, -trim_max, trim_max)
    corr_radial = arc_radial_bank_correction(
        s.radial_err, s.radial_rate, s.nominal_now, 8.0, 8.0, 6.0)
    return clamp(s.nominal_now + corr + corr_radial, -max_bank, max_bank)


def law_lr_port(s, k_track, max_bank, dt, inside_gain=None, inside_error_weight=False):
    trim_max = 10.0
    inside = s.radial_err < 0.0
    if inside:
        gain = k_track if inside_gain is None else inside_gain
        if inside_error_weight:
            # Fade the large capture gain out as the radial error closes:
            # full gain at 0.15 NM inside, small trim near the circle.
            w = clamp(abs(s.radial_err) / 0.15, 0.0, 1.0)
            gain = 0.42 + (gain - 0.42) * w
        corr = gain * s.track_err
        return clamp(s.nominal_now + corr, -max_bank, max_bank)
    corr = clamp(0.3 * k_track * s.track_err, -trim_max, trim_max)
    corr_radial = arc_radial_bank_correction(
        s.radial_err, s.radial_rate, s.nominal_now, 8.0, 8.0, 6.0)
    return clamp(s.nominal_now + corr + corr_radial, -max_bank, max_bank)


def law_hybrid(s, k_track, max_bank, dt):
    # Unconditional RF radial capture with bounded track trim and a gentle
    # inside capture gain, always keeping the nominal bank as the base.
    trim_max = 8.0
    corr = clamp(0.3 * k_track * s.track_err, -trim_max, trim_max)
    corr_radial = arc_radial_bank_correction(
        s.radial_err, s.radial_rate, s.nominal_now, 8.0, 8.0, 6.0)
    return clamp(s.nominal_now + corr + corr_radial, -max_bank, max_bank)


def law_hybrid_pd(s, k_track, max_bank, dt, k_e=6.0, k_rate=3.0):
    # Candidate: explicit radial PD plus tangent heading error in turn-signed
    # coordinates. No deadband discontinuity. Optional actual-bank damping is
    # unavailable in this pure geometric state, so heading is tangent-relative.
    turn = s.turn
    sign = float(turn)
    # Turn-relative quantities: positive means turn more in the arc direction.
    phi = sign * s.tangent_err          # track relative to arc tangent
    psi = sign * norm180(s.desired - s.tangent)  # target offset from tangent
    corr_track = clamp(0.3 * k_track * (psi - phi), -8.0, 8.0)
    corr_radial = clamp(k_e * s.radial_err + k_rate * s.radial_rate, -6.0, 6.0)
    return clamp(s.nominal_now + sign * corr_track + sign * corr_radial,
                 -max_bank, max_bank)


def law_rf757_candidate(s, k_track, max_bank, dt):
    """The 1.2.93 rf_bank.h law: LR330 dedicated capture, bounded for FF757."""
    base_gain = 0.3 * max(k_track, 0.0)
    gain = base_gain
    if s.radial_err < 0.0 and k_track > base_gain:
        t = clamp(-s.radial_err / 0.15, 0.0, 1.0)
        smooth = t * t * (3.0 - 2.0 * t)
        gain = base_gain + (k_track - base_gain) * smooth
    track_trim = clamp(gain * s.track_err, -10.0, 10.0)
    sign = 1.0 if s.nominal_now >= 0.0 else -1.0
    raw = 8.0 * s.radial_err + 8.0 * s.radial_rate
    limit = max(0.0, abs(s.nominal_now) - 0.5)
    radial_trim = sign * clamp(clamp(raw, -6.0, 6.0), -limit, limit)
    cmd = clamp(s.nominal_now + track_trim + radial_trim, -max_bank, max_bank)
    if cmd * s.nominal_now < 0.0:
        cmd = max(cmd, -8.0) if s.nominal_now > 0.0 else min(cmd, 8.0)
    return cmd


def run(law, radius_nm=12.0, gs_kt=230.0, turn=1, e0=0.0, heading_offset=0.0,
        bank0=0.0, total_deg=75.0, dt=0.05, tmax=600.0,
        fd_slew_rate=3.0, ap_roll_gain=0.2, ap_roll_max=3.0, ap_delay=1.0,
        k_track=1.4, max_bank=25.0, trigger_deg=None, rollout=True):
    v = gs_kt * KT_MPS
    r_plan = radius_nm * NM_M
    nominal = turn * math.degrees(math.atan2(v * v, G * r_plan))
    omega_deg_s = math.degrees(v / r_plan)
    effective_roll_rate = max(min(fd_slew_rate, ap_roll_gain * 8.0), 0.5)
    rollout_lead = min(omega_deg_s * abs(nominal) / effective_roll_rate,
                       total_deg * 0.45)
    radial = 0.0
    r = r_plan + e0 * NM_M
    track = (turn * 90.0 + heading_offset) % 360.0
    bank = bank0
    fd = bank0
    last_err = e0
    t = 0.0
    max_rerr = abs(e0)
    import collections
    delay_steps = max(1, int(round(ap_delay / dt)))
    cmd_hist = collections.deque([bank0] * delay_steps, maxlen=delay_steps)
    rows = []
    reversal_deg = 0.0
    timed_out = False
    while t < tmax:
        err_nm = (r - r_plan) / NM_M
        rate = (err_nm - last_err) / dt if t > 0.0 else 0.0
        last_err = err_nm
        swept = (turn * radial) % 360.0
        remaining = total_deg - swept
        bank_hold = 1.0
        if rollout and rollout_lead > 0.25 and remaining < rollout_lead:
            bank_hold = clamp(remaining / rollout_lead, 0.0, 1.0)
        nominal_now = nominal * bank_hold
        tangent = (radial + turn * 90.0) % 360.0
        rot = clamp(math.degrees(math.atan2(err_nm, 1.0)), -30.0, 30.0)
        if rollout and remaining <= rollout_lead:
            desired = (turn * (total_deg + 90.0)) % 360.0
        else:
            desired = (tangent + turn * rot) % 360.0
        track_err = norm180(desired - track)
        tangent_err = norm180(track - tangent)
        s = State(turn=turn, nominal_bank=nominal, track_err=track_err,
                  tangent_err=tangent_err, radial_err=err_nm, radial_rate=rate,
                  desired=desired, track=track, tangent=tangent,
                  bank_cmd=bank, actual_bank=bank, arc_deg=swept,
                  total_deg=total_deg, radial_now=radial, nominal_now=nominal_now)
        cmd = law(s, k_track, max_bank, dt)
        cmd_hist.append(cmd)
        delayed_cmd = cmd_hist[0]
        fd += clamp(delayed_cmd - fd, -fd_slew_rate * dt, fd_slew_rate * dt)
        bank += clamp(ap_roll_gain * (fd - bank), -ap_roll_max * dt, ap_roll_max * dt)
        bank = clamp(bank, -max_bank, max_bank)
        gs_nm_s = gs_kt / 3600.0
        # dr/dt = v*cos(track-radial); d(radial)/dt = v*sin(track-radial)/r.
        delta_track = math.radians(track - radial)
        dr = gs_nm_s * math.cos(delta_track)
        r = max(0.1 * NM_M, r + dr * dt * NM_M)
        radial = (radial + math.degrees(gs_nm_s * math.sin(delta_track) / (r / NM_M) * dt)) % 360.0
        turn_rate = math.degrees(G * math.tan(math.radians(bank)) / v)
        track = (track + turn_rate * dt) % 360.0
        max_rerr = max(max_rerr, abs(err_nm))
        if cmd * nominal < 0.0 and abs(cmd) > 1.0:
            reversal_deg = max(reversal_deg, -cmd * turn)
        rows.append((t, swept, err_nm, track_err, cmd, bank, fd))
        t += dt
        if swept >= total_deg - 0.5:
            break
    else:
        timed_out = True
    final = rows[-1]
    # crossings of the circle and peak-to-peak radial error after first 20%
    return dict(final_rerr=final[2], max_rerr=max_rerr, final_cmd=abs(final[4]),
                reversal=max(0.0, reversal_deg), timeout=timed_out,
                final_track_err=final[3], final_bank=final[5], t=final[0],
                signed_final=final[4], rows=rows)


def metrics(law, **kw):
    r = run(law, **kw)
    return (f"rerr={r['final_rerr']:+.3f} max={r['max_rerr']:.3f} "
            f"rev={r['reversal']:5.1f} tre={r['final_track_err']:+6.1f} "
            f"cmd={r['final_cmd']:5.1f} {'TIMEOUT' if r['timeout'] else 'ok'}")


if __name__ == '__main__':
    laws = {
        '1.2.91 generic (no gate)': law_old_generic,
        'LR330 port kTrack=1.4': lambda s, k, b, d: law_lr_port(s, k, b, d),
        'LR330 inside gain .5': lambda s, k, b, d: law_lr_port(s, k, b, d, 0.5),
        'LR inside fade .42..1.4': lambda s, k, b, d: law_lr_port(s, k, b, d, 1.4, True),
        'hybrid uncond': law_hybrid,
        'hybrid PD': law_hybrid_pd,
        '1.2.93 rf757 candidate': law_rf757_candidate,
    }
    print('FF757 plant model: FD slew 3 deg/s, AP gain 0.2/s per deg, cap 3 deg/s, delay 1 s')
    for title, kw in [
        ('normal tangent entry, R12/230kt, 75 deg', dict(radius_nm=12, gs_kt=230, e0=0, heading_offset=0, bank0=0)),
        ('logged entry frame: R12/230kt, e=-0.44, hdg +21.75 deg', dict(radius_nm=12, gs_kt=230, e0=-0.44, heading_offset=21.75, bank0=4.8)),
        ('stress bad entry: e=-0.44, hdg +45 deg', dict(radius_nm=12, gs_kt=230, e0=-0.44, heading_offset=45, bank0=4.8)),
        ('moderate outside entry: R12/240kt, e=+0.4, hdg -8', dict(radius_nm=12, gs_kt=240, e0=0.4, heading_offset=-8, bank0=0)),
        ('midarc inside e=-0.35 hdg +5, bank nominal', dict(radius_nm=6, gs_kt=300, e0=-0.35, heading_offset=5, bank0=18, total_deg=90)),
        ('short arc inside e=-0.25 hdg +3, bank nominal', dict(radius_nm=4.7, gs_kt=160, e0=-0.25, heading_offset=3, bank0=-18, turn=-1, total_deg=90)),
    ]:
        print('\n==', title)
        for name, law in laws.items():
            print(f'{name:28} {metrics(law, **kw)}')
