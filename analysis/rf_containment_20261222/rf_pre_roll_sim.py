"""RF pre-roll host model for the LS610 -> LS614 excursion (analysis only).

Math frame: entry at (0,0), inbound heading east (+x). Left turn has
turn=+1, center (0,+R); right turn has turn=-1, center (0,-R). Heading
h is CCW radians, so right bank makes h decrease.
"""
import math


def clamp(x, lo, hi):
    return max(lo, min(hi, x))


def wrap180(x):
    return (x + 180.0) % 360.0 - 180.0


def sim(gs_kt=375.0, radius_nm=6.0, turn=1, total_deg=90.3,
        start_swept_deg=-16.0, bank0=-1.4, heading0_offset_deg=0.0,
        do_pre_roll=True, fd_slew=3.0, ap_gain=0.2, ap_cap=3.0,
        ap_delay=1.0, dt=0.05, k_track=1.4, verbose=False,
        e_initial_fraction=None, base_lead=12.0, lag_sec=3.0,
        radial_gain=8.0, radial_damp=8.0, radial_max=6.0,
        trim_cap=10.0, old_fd=None, rf_lookahead_nm=1.0,
        pre_lead_override=None, pre_simple_weight=False):
    """Start on the inbound tangent line `start_swept_deg` before entry."""
    v = gs_kt * 1852.0 / 3600.0          # m/s
    v_nm = gs_kt / 3600.0
    R = radius_nm
    cy = turn * R
    # Start point on the line through the entry tangent: radial angle = -turn*lead
    # For left turn (center north), tangent line is y=0. A point x<0 has
    # swept = -atan(-x/R for left). General formula below via atan2.
    # d = R*tan(|start_swept|)
    d = R * math.tan(math.radians(abs(start_swept_deg)))
    x, y = -d, 0.25 * 0.0
    # entry radial angle: -turn*pi/2 (left: -90deg; right: +90deg)
    phi0 = -turn * math.pi / 2.0
    def swept_and_r():
        rx, ry = x, y - cy
        phi = math.atan2(ry, rx)
        swept = wrap180(turn * (math.degrees(phi) - math.degrees(phi0)))
        return swept, math.hypot(rx, ry) - R
    h = math.radians(heading0_offset_deg)  # heading relative to east
    bank = bank0
    fd = bank0
    omega = math.degrees(v_nm * 1852.0 / (R * 1852.0))  # v/R rad/s -> deg/s
    nominal_mag = math.degrees(math.atan2(v * v, 9.80665 * R * 1852.0))
    nominal = -turn * nominal_mag                # bank sign: right positive
    # Effective roll rate used by FF757 flyby lead law: min(FD slew, 0.2*8)
    eff_roll = max(min(fd_slew, ap_gain * 8.0), 0.5)
    roll_in_sec_cfg = 2.0
    t = 0.0
    # delay queue 1s
    from collections import deque
    n_delay = max(1, int(round(ap_delay / dt)))
    hist = deque([bank0] * n_delay, maxlen=n_delay)
    max_err = 0.0
    max_path_xtk = 0.0
    peak = None
    rows = []
    in_rf = False
    prev_err = None
    rf_dt = dt
    for step in range(int(600 / dt)):
        swept, err = swept_and_r()
        rvec = (x, y - cy)
        radial_deg = math.degrees(math.atan2(rvec[1], rvec[0]))
        tangent_deg = radial_deg + turn * 90.0
        # heading in compass-like degrees? Convert h (math CCW from east) to
        # a clockwise-from-north course c = 90 - deg(h).
        c = 90.0 - math.degrees(h)
        tangent_c = 90.0 - tangent_deg
        corr = clamp(math.degrees(math.atan2(err, rf_lookahead_nm)), -30.0, 30.0)
        # Compass direction reverses with the math-frame heading (90 - h), so
        # a left math turn (+1) is a decreasing compass heading.
        desired_c = tangent_c - turn * corr
        t_err = wrap180(desired_c - c)
        inbound_c = 90.0
        pre_err = wrap180(inbound_c - c)
        rf_now = swept >= -1.0
        if rf_now and not in_rf:
            in_rf = True
        if in_rf:
            # final RfBankTargetDeg analogue (rollout disabled here; we stop early)
            inside = err < 0.0
            gain = 0.3 * k_track
            if inside:
                tt = clamp(-err / 0.15, 0.0, 1.0)
                smooth = tt * tt * (3.0 - 2.0 * tt)
                gain += (k_track - gain) * smooth
            trim = clamp(gain * t_err, -trim_cap, trim_cap)
            sign = 1.0 if nominal >= 0.0 else -1.0
            rate = 0.0 if prev_err is None else clamp((err - prev_err) / rf_dt, -2.0, 2.0)
            raw = radial_gain * err + radial_damp * rate
            limit = max(0.0, abs(nominal) - 0.5)
            rad = sign * clamp(clamp(raw, -radial_max, radial_max), -limit, limit)
            cmd = clamp(nominal + trim + rad, -25.0, 25.0)
            if cmd * nominal < 0.0:
                cmd = max(cmd, -8.0) if nominal > 0.0 else min(cmd, 8.0)
        else:
            cmd = 0.0
            if do_pre_roll:
                # mirror FdTurnRollInLeadSec / reversal extension / lead window
                leadSec = max(base_lead, abs(nominal) / eff_roll + lag_sec)
                if nominal * bank < 0.0:
                    rev = (abs(nominal) + abs(bank)) / eff_roll
                    leadSec = max(leadSec, rev)
                if pre_lead_override is not None:
                    leadSec = pre_lead_override
                leadDeg = clamp(omega * leadSec, 1.0, total_deg * 0.5)
                rollInDeg = clamp(max(omega * roll_in_sec_cfg,
                                      omega * max(roll_in_sec_cfg,
                                                  leadSec - lag_sec)),
                                  1.0, total_deg * 0.5)
                weight = clamp((swept + leadDeg) / rollInDeg, 0.0, 1.0)
                if pre_simple_weight:
                    weight = clamp((swept + leadDeg) / leadDeg, 0.0, 1.0)
                # FdTurnLeadInBankDeg: schedule or hold same-sign current bank
                hold = 0.0
                if bank * nominal > 0.0:
                    hold = clamp(abs(bank) / abs(nominal), 0.0, 1.0)
                base = nominal * max(weight, hold)
                # same-sign intercept, max kTrack*err capped 6 deg
                extra = 0.0
                if pre_err * nominal > 0.0:
                    extra = (1.0 if nominal > 0.0 else -1.0) * min(k_track * abs(pre_err), 6.0)
                pre = clamp(base + extra, -25.0, 25.0)
                # FD lead limit: bar maxLeadDeg ahead of wings
                pre = clamp(pre, bank - 8.0, bank + 8.0)
                cmd = pre
            else:
                cmd = 0.0
        prev_err = err if in_rf else None
        hist.append(cmd)
        delayed = hist[0]
        fd += clamp(delayed - fd, -fd_slew * dt, fd_slew * dt)
        bank += clamp(ap_gain * (fd - bank), -ap_cap * dt, ap_cap * dt)
        bank = clamp(bank, -25.0, 25.0)
        # Integrate kinematics. Math heading decreases with right (positive)
        # bank. Use standard turn rate g*tan(bank)/v -> h_dot = -rate.
        hdot = -9.80665 * math.tan(math.radians(bank)) / v
        h += hdot * dt
        x += v_nm * math.cos(h) * dt
        y += v_nm * math.sin(h) * dt
        t += dt
        swept, err = swept_and_r()
        if not in_rf:
            max_path_xtk = max(max_path_xtk, abs(y))
        path_metric = abs(err) if in_rf else abs(y)
        if path_metric > max_err:
            max_err = path_metric; peak = (t, swept, err if in_rf else y, bank, cmd, c, desired_c)
        rows.append((t, swept, err, bank, bankCmd if False else cmd, c, desired_c, fd))
        if verbose and len(rows) % 40 == 0:
            print(f't={t:5.1f} swept={swept:6.1f} err={err:+.3f} bank={bank:+5.1f} fd={fd:+5.1f} cmd={cmd:+5.1f} rf={in_rf}')
        if rf_now and swept >= total_deg - 0.5:
            break
    return dict(max_err=max_err, max_path_xtk=max_path_xtk, peak=peak, final=rows[-1], rows=rows)

if __name__ == '__main__':
    for gs in (350, 375):
        for lead in (0, 12, 16, 20, 25):
            r = sim(gs_kt=gs, do_pre_roll=lead > 0, start_swept_deg=-max(lead, 4.0), bank0=-1.4)
            print(f'gs={gs} lead={lead:2}: pre={lead>0} max={r["max_err"]:.3f} pre_xtk={r["max_path_xtk"]:.3f} peak_swept={r["peak"][1]:.1f} final={r["final"][2]:+.3f} bank_at_entry={r["rows"][max(0,next(i for i,x in enumerate(r["rows"]) if x[1]>=-1.0))][3]:+.1f}')
    print('--- reversal at start: R5.7 left18.4, bank+10 opposite ---')
    for lead in (0, 12, 16, 20, 25, 30):
        r = sim(gs_kt=375, radius_nm=5.7, turn=1, total_deg=18.4, start_swept_deg=-max(lead,4.0), bank0=10.0, do_pre_roll=lead>0)
        entry_i=next(i for i,x in enumerate(r['rows']) if x[1]>=-1.0)
        print(f'lead={lead:2}: max={r["max_err"]:.3f} pre_xtk={r["max_path_xtk"]:.3f} peak_swept={r["peak"][1]:.1f} bank_entry={r["rows"][entry_i][3]:+.1f} bankcmd_entry={r["rows"][entry_i][4]:+.1f} final={r["final"][2]:+.3f}')
