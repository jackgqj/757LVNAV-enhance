"""Closed-loop simulation of the fly-by turn laws (branch tolix-turn, 2026-12-02).

Pure Python, no dependencies:  python tools/fdturn_sim.py
mode 0 = legacy feed-forward (1.2.55), mode 1 = FD-led path turn (lnav_turn_mode=1).
Models: AP roll lag tau_ap, FD slew limit roll_rate, bank clamp max_bank.
Columns: roll-in time | max radial error outside/inside the planned circle (NM)
         | heading lag at mid-arc (deg) | overshoot past the outbound course (deg).
The AP model is generic (not the FF757's), so use the numbers to compare laws,
not as absolute predictions; the flight test decides the final tuning.
"""
import math
NM=1852.0; G=9.80665
def n180(a): return (a+180)%360-180
def clamp(v,a,b): return max(a,min(b,v))
def run(mode, V_kt=265.0, delta=75.0, roll_rate=3.0, k_arc=2.5, k_cap=1.4, tau_ap=0.6, bank=22.0, lead=1.0, T=130.0, dt=0.05, margin=2.0, factor=1.0, damp=0.5, lead_in_sec=0.0, max_bank=25.0, verbose=False):
    V=V_kt*0.514444
    R=V*V/(G*math.tan(math.radians(bank)))*lead; d=R*math.tan(math.radians(delta/2))
    omega=math.degrees(V/R); ff=bank
    roll_in=max(1.0,min(omega*2.0,delta/2)); roll_out=max(2.0,min(omega*(bank/max(roll_rate,0.5))*factor+margin,delta/2))
    lead_deg=omega*lead_in_sec
    C=(-d,-R); IN=90.0; OUT=90+delta
    x,y,psi,phi,fdt=-3*NM-d,0.0,IN,0.0,0.0
    t=0; maxr=0; maxin=0; t_on=None; t_full=None; over=0; prev_psi=IN; track_rate=0.0; lag_mid=None; t_tan=(-d)/V+3*NM/V
    while t<T:
        arc=None; rerr=None; in_zone = x >= -d-(lead_deg/omega*V if lead_deg else 0)-0.1*NM
        tgt=None
        if in_zone:
            ang=math.degrees(math.atan2(y-C[1], x-C[0])); sarc=n180(90-ang); arc=max(0.0,min(delta,sarc))
            rerr=math.hypot(x-C[0],y-C[1])-R
            if 0<arc<delta: maxr=max(maxr,rerr/NM); maxin=max(maxin,-rerr/NM)
        if in_zone and sarc<delta:
            if 0<arc<delta: pass
            w=min(clamp((sarc+lead_deg)/roll_in,0,1), clamp((delta-sarc)/roll_out,0,1))
            if mode==1:
                if sarc>=delta-roll_out: te=n180(OUT-psi); tgt=w*ff+k_cap*te-damp*track_rate
                elif sarc>0: te=n180(IN+sarc+math.degrees(math.atan2(rerr,2.0*NM))-psi); tgt=w*ff+k_arc*te
                else: te=n180(IN-psi); tgt=w*ff+k_arc*te
            else:
                te=n180((OUT if arc>=delta-4 else IN+max(arc,0))-psi)
                tgt=(ff+max(-4,min(4,0.42*te))) if (0<arc<delta-4) else 1.4*te
        else:
            te=n180((IN if x<-d else OUT)-psi); tgt=1.4*te
        tgt=clamp(tgt,-max_bank,max_bank)
        track_rate=n180(psi-prev_psi)/dt; prev_psi=psi
        fdt+=max(-roll_rate*dt,min(roll_rate*dt,tgt-fdt))
        phi+=(fdt-phi)*dt/tau_ap
        if t_on is None and abs(phi)>0.5: t_on=t
        if t_full is None and abs(phi)>bank-1: t_full=t
        if lag_mid is None and arc is not None and arc>=delta/2: lag_mid=sarc-(psi-IN)
        psi=(psi+math.degrees(G*math.tan(math.radians(phi))/V)*dt)%360
        x+=V*math.sin(math.radians(psi))*dt; y+=V*math.cos(math.radians(psi))*dt
        if in_zone and sarc is not None and sarc>=delta-0.5 and n180(OUT-psi)<-0.3: over=min(over,n180(OUT-psi))
        if verbose and abs(t-round(t))<dt/2 and t_tan-6<t<t_tan+55: print("  t=%5.1f sarc=%6s bank=%6.1f fd=%6.1f rerr=%7s psi=%6.1f"%(t, "-" if sarc is None else "%.1f"%sarc, phi, fdt, "-" if rerr is None else "%.3f"%(rerr/NM), psi))
        t+=dt
    E=(C[0]+R*math.sin(math.radians(90-delta)),C[1]+R*math.cos(math.radians(90-delta)))
    xtk=(x-E[0])*math.cos(math.radians(OUT))-(y-E[1])*math.sin(math.radians(OUT))
    return dict(R=R/NM,d=d/NM,omega=omega,roll_in=roll_in,roll_out=roll_out,t_on=t_on,t_full=t_full,roll_in_s=(t_full-t_on if t_on and t_full else None),maxr=maxr,maxin=maxin,over=over,xtk_end=xtk/NM,lag_mid=lag_mid,t_tan=t_tan)
if __name__=="__main__":
    print("cols: roll-in(s) | max outside/inside NM in arc | heading lag at mid-arc deg | overshoot past outbound deg")
    print("legacy:", end="")
    for kt,delta in ((265.0,75.0),(450.0,90.0),(180.0,30.0),(180.0,90.0)):
        r=run(0,roll_rate=6.0,V_kt=kt,delta=delta,bank=20.0,lead=1.4)
        print(f"  {kt:.0f}kt/{delta:.0f}: {r['roll_in_s'] and round(r['roll_in_s'],1)}s {r['maxr']:.3f}/{r['maxin']:.3f} lag {r['lag_mid'] and round(r['lag_mid'],1)} over {-r['over']:.2f} |", end="")
    print()
    for bank,lsec,k,fa in ((22.0,0.0,2.5,1.0),(22.0,2.0,2.5,1.0),(22.0,3.0,2.5,1.0),(22.0,4.0,2.5,1.0),(25.0,3.0,2.5,1.0),(22.0,3.0,4.0,1.0)):
        print(f"FD-led bank={bank:.0f} lead={lsec:.0f}s k={k}:", end="")
        for kt,delta in ((265.0,75.0),(450.0,90.0),(180.0,30.0),(180.0,90.0)):
            r=run(1,roll_rate=3.0,V_kt=kt,delta=delta,bank=bank,lead_in_sec=lsec,k_arc=k,factor=fa)
            print(f"  {kt:.0f}kt/{delta:.0f}: {r['roll_in_s'] and round(r['roll_in_s'],1)}s {r['maxr']:.3f}/{r['maxin']:.3f} lag {r['lag_mid'] and round(r['lag_mid'],1)} over {-r['over']:.2f} |", end="")
        print()
