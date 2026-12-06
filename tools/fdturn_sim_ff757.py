"""Closed-loop simulation of the FD-led fly-by turn with the FF757 autopilot model.

Pure Python, no dependencies:  python tools/fdturn_sim_ff757.py
Branch tolix-turn, fitted to the flight log of 2026-12-02 (ZSHC departure):
  AP  : roll rate = clamp(0.2 * (FD(t-1.5s) - bank), +/-3 deg/s)
  FD  : slew limit 3 deg/s + lead limiter (|FD - bank| <= max_lead)
Companion of tools/fdturn_sim.py (generic fast AP).  Use it to compare laws,
not as an absolute prediction; the flight test decides the final tuning.
"""
"""FF757-fitted closed-loop sim of the FD-led fly-by turn (branch tolix-turn).
AP: roll rate = clamp(gain*(FD(t-delay) - bank), +/-cap), fitted to the 2026-12-02 flight log.
FD: slew limit + lead limiter (|FD - bank| <= max_lead)."""
import math
NM=1852.0; G=9.80665
def n180(a): return (a+180)%360-180
def clamp(v,a,b): return max(a,min(b,v))
def run(V_kt=300.0, delta=90.0, sign=1, bank=22.0, lead_s=12.0, k=2.5, slew=3.0, max_lead=8.0,
        ap_gain=0.2, ap_delay=1.5, cap=3.0, roll_in_s=2.0, tail_s=5.0, margin=2.0,
        rollout_mode="out", T=None, dt=0.02, trace=False):
    V=V_kt*0.514444
    R=V*V/(G*math.tan(math.radians(bank))); d=R*math.tan(math.radians(delta/2))
    omega=math.degrees(V/R); ff=sign*bank
    eff=min(slew, ap_gain*(max_lead if max_lead>0 else 14.0))
    roll_in=max(1.0,min(omega*roll_in_s,delta/2))
    # roll-out: window ends tail_s before the arc end, length = omega * roll-out time
    ro_len=min(omega*(bank/max(eff,0.5))+margin, delta*0.5)
    ro_end=max(delta-min(omega*tail_s, delta*0.25), ro_len)   # w reaches 0 here
    ro_start=ro_end-ro_len
    lead_deg=omega*lead_s
    C=(-d,-sign*R); OUT=sign*delta
    T=T or (3*NM+2*d+math.pi*R*2)/V+40
    x,y,psi,phi,fdt=-3*NM-d,0.0,0.0,0.0,0.0
    prev=psi; buf=[]; t=0
    maxout=maxin=0; over=0; t_move=None; t20=None; maxgap=0; mingap=0; t_tan=None; bank_end=None; rows=[]
    while t<T:
        in_zone = x >= -d-(lead_deg/omega*V if lead_deg else 0)-0.1*NM
        tgt=0.0; sarc=None; rerr=None
        if in_zone:
            ang=math.degrees(math.atan2(-(y-C[1]), x-C[0])); sarc=n180(sign*ang+90.0)
            rerr=math.hypot(x-C[0],y-C[1])-R
            arc=max(0.0,min(delta,sarc))
            w=min(clamp((sarc+lead_deg)/roll_in,0,1), clamp((ro_end-sarc)/ro_len,0,1))
            if sarc<delta:
                if sarc<=0: te=n180(-psi); tgt=w*ff+k*te
                elif sarc>=ro_start and rollout_mode=="out": te=n180(OUT-psi); tgt=w*ff+1.4*te-0.5*trk_rate
                else:
                    te=n180(sign*sarc+math.degrees(math.atan2(rerr,2.0*NM))-psi); tgt=w*ff+k*te
                if arc>0: maxout=max(maxout,rerr/NM); maxin=max(maxin,-rerr/NM)
            else:
                te=n180(OUT-psi); tgt=1.4*te
            if t_tan is None and sarc>=0 and bank_end is None and sarc>=delta-0.01: pass
        else:
            te=n180((0 if x<-d else OUT)-psi); tgt=1.4*te
        tgt=clamp(tgt,-25,25)
        if max_lead>0: tgt=clamp(tgt,phi-max_lead,phi+max_lead)
        fdt+=clamp((tgt-fdt)*10,-slew*dt,slew*dt)
        trk_rate=n180(psi-prev)/dt; prev=psi
        buf.append(fdt); fd=buf[0]
        if len(buf)>int(ap_delay/dt): buf.pop(0)
        gap=fd-phi
        if t_tan is None and x>=-d: t_tan=t; bank_tan=phi
        if abs(phi)<bank-1.5: maxgap=max(maxgap,gap)
        if abs(phi)>bank-2 and t20 is None and t_move is not None: t20=t
        if t_move is None and abs(fd)>0.3: t_move=t
        if sarc is not None and sarc>=delta and bank_end is None: bank_end=phi; over0=psi
        if bank_end is not None and sign*n180(psi-OUT)<-0.3: over=max(over,-sign*n180(psi-OUT))
        phi+=clamp(ap_gain*gap,-cap,cap)*dt
        psi+=math.degrees(G*math.tan(math.radians(phi))/V)*dt
        x+=V*math.cos(math.radians(psi))*dt; y-=V*math.sin(math.radians(psi))*dt
        if trace and t_tan is not None and int((t-t_tan)/dt)%50==0 and sarc is not None and -15<sarc<delta+12:
            rows.append(f"  t={t-t_tan:5.0f}s arc={sarc:6.1f} w={w:4.2f} FD={fd:6.1f} tgt={tgt:6.1f} bank={phi:6.1f} gap={gap:5.1f} trk-OUT={n180(psi-OUT):6.1f} rerr={rerr/NM:+.3f}")
        t+=dt
    return dict(maxout=maxout,maxin=maxin,over=over,gap=maxgap,ri=(t20-t_move if t_move and t20 else None),
                bank_end=bank_end if bank_end is not None else float('nan'), bank_tan=bank_tan, rows=rows, ro=(ro_start,ro_end))
if __name__=="__main__":
    cases=((300.0,90.0),(265.0,75.0),(400.0,60.0),(200.0,90.0),(180.0,30.0))
    def line(label,**kw):
        out=[]
        for kt,dl in cases:
            r=run(V_kt=kt,delta=dl,**kw)
            out.append(f"{kt:.0f}/{dl:.0f}: {r['maxout']:.2f}/{r['maxin']:.2f} g{r['gap']:.0f} bT{r['bank_tan']:.0f} bE{r['bank_end']:.0f} o{-r['over']:.1f}")
        print(f"{label:28s}| "+" | ".join(out))
    print("cols: outside/inside the planned circle (NM) | max FD-bank gap (deg) | bank at tangent point (deg)"
          " | bank at arc end (deg) | overshoot past the outbound course (deg)")
    line("first build (no lead limit)",max_lead=0.0,lead_s=3.0,tail_s=0.0)
    line("shipped (L8 lead12 tail5)",max_lead=8.0,lead_s=12.0,tail_s=5.0)
    line("alt (L10 lead12 tail5)",max_lead=10.0,lead_s=12.0,tail_s=5.0)
    line("alt (L6 lead15 tail5)",max_lead=6.0,lead_s=15.0,tail_s=5.0)
