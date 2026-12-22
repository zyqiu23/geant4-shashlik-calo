#!/usr/bin/env python3
"""Emit Markdown tables from the text result files in plots/."""
import argparse, os
from pathlib import Path

def kv(path):
    d = {}
    if not os.path.exists(path): return d
    for line in open(path):
        line=line.strip()
        if not line or line.startswith('#'): continue
        p=line.split()
        if len(p)>=2:
            try: d[p[0]]=float(p[1])
            except ValueError: d[p[0]]=p[1]
    return d

def tab(path):
    rows=[]
    if not os.path.exists(path): return rows
    for line in open(path):
        line=line.strip()
        if not line or line.startswith('#'): continue
        try: rows.append([float(x) for x in line.split()])
        except ValueError: pass
    return rows

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--plots', default='../g4work/data/geom467/plots'); ap.add_argument('--out', default='../docs/results_tables.md')
    a=ap.parse_args(); P=Path(a.plots)
    cal=kv(P/'calib_params.txt'); res=kv(P/'resolution_params.txt'); peaks=tab(P/'energy_peaks.txt')
    pos_raw=tab(P/'position_results.txt'); pos_cal=tab(P/'position_s_curve_results.txt'); depth=tab(P/'depth_results.txt')
    ps=tab(P/'ps_effect.txt'); pid=kv(P/'pid_results.txt'); pi0=kv(P/'pi0_results.txt')
    out=[]
    out.append('## Energy peaks and calibration residuals\n')
    out.append('| E_true [GeV] | mu [MeV] | sigma [MeV] | raw sigma/mu | calibrated sigma/E | residual [%] | N |')
    out.append('|---:|---:|---:|---:|---:|---:|---:|')
    for r in peaks:
        E,mu,me,sg,se,n = r[:6]
        pred = cal.get('a',0)*mu + cal.get('b',0)
        resid = 100*(E*1000-pred)/(E*1000)
        rcal = 100*abs(cal.get('a',0)*sg)/pred if pred > 0 else 0.0
        out.append(f'| {E:.0f} | {mu:.2f} ± {me:.2f} | {sg:.2f} ± {se:.2f} | {100*sg/mu:.2f}% | {rcal:.2f}% | {resid:+.2f} | {n:.0f} |')
    out.append(f'\nLinear fit: a = {cal.get("a",0):.5f} ± {cal.get("a_err",0):.5f}, b = {cal.get("b",0):.2f} ± {cal.get("b_err",0):.2f} MeV, chi2/ndf = {cal.get("linearity_chi2ndf",0):.2f}.\n')
    out.append(f'Resolution fit: alpha = {res.get("alpha",0)*100:.3f} ± {res.get("alpha_err",0)*100:.3f} % sqrt(GeV), beta = {res.get("beta",0)*100:.3f} ± {res.get("beta_err",0)*100:.3f} %, gamma = {res.get("gamma",0)*1000:.2f} ± {res.get("gamma_err",0)*1000:.2f} MeV, chi2/ndf = {res.get("chi2ndf",0):.2f}.\n')
    out.append('## Raw position resolution (energy-weighted centroid; half68 and RMS)\n')
    out.append('| E [GeV] | N | <x_reco - x_imp> [mm] | half68 x [mm] | RMS x [mm] | <y_reco - y_imp> [mm] | half68 y [mm] | RMS y [mm] |')
    out.append('|---:|---:|---:|---:|---:|---:|---:|---:|')
    for r in pos_raw:
        E,n,mx,hx,my,hy,rmsx,rmsy=r[:8]
        out.append(f'| {E:.0f} | {n:.0f} | {mx:+.2f} | {hx:.2f} | {rmsx:.2f} | {my:+.2f} | {hy:.2f} | {rmsy:.2f} |')
    out.append('\n## S-curve + L(E) position calibration\n')
    out.append('| E [GeV] | raw half68 x | raw half68 y | cor half68 x | cor half68 y | raw RMS x | raw RMS y | cor RMS x | cor RMS y |')
    out.append('|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
    for r in pos_cal:
        E,rxh,ryh,cxh,cyh,rxr,ryr,cxr,cyr=r[:9]
        out.append(f'| {E:.0f} | {rxh:.2f} | {ryh:.2f} | {cxh:.2f} | {cyh:.2f} | {rxr:.2f} | {ryr:.2f} | {cxr:.2f} | {cyr:.2f} |')
    out.append('\n## Longitudinal depth\n')
    out.append('| E [GeV] | N | zbar [mm] | zbar RMS [mm] | strongest layer z [mm] | centroid from SPD front [mm] |')
    out.append('|---:|---:|---:|---:|---:|---:|')
    for r in depth:
        E,n,z,rms,zs=r[:5]
        out.append(f'| {E:.0f} | {n:.0f} | {z:.1f} | {rms:.1f} | {zs:.1f} | {z+233.5:.1f} |')
    out.append('\n## PS inclusion\n')
    out.append('| E [GeV] | mu (PS+ECAL) [MeV] | res (PS+ECAL) | mu (ECAL only) [MeV] | res (ECAL only) |')
    out.append('|---:|---:|---:|---:|---:|')
    for r in ps:
        E,mw,rw,mn,rn=r[:5]
        out.append(f'| {E:.0f} | {mw:.1f} | {100*rw:.2f}% | {mn:.1f} | {100*rn:.2f}% |')
    out.append('\n## PID confusion matrices\n')
    for tag,label in [('training','Training'),('validation','Validation')]:
        out.append(f'\n**{label}**\n')
        out.append('| true \\ reco | gamma | e | pi | efficiency |')
        out.append('|---|---:|---:|---:|---:|')
        for n,lab in [('gamma','gamma'),('e','e'),('pi','pi')]:
            g=100*pid.get(f'{tag}_{n}_to_gamma',0); e=100*pid.get(f'{tag}_{n}_to_e',0); p=100*pid.get(f'{tag}_{n}_to_pi',0); ef=100*pid.get(f'{tag}_{n}_eff',0)
            out.append(f'| {lab} | {g:.1f}% | {e:.1f}% | {p:.1f}% | {ef:.1f}% |')
        out.append(f'\nAverage correct: {100*pid.get(tag+"_overall_accuracy",0):.2f}%.')
    out.append('\n## pi0 summary\n')
    keys=[('pi0_events','N pi0'),('pi0_reconstructed','pass'),('pi0_efficiency','efficiency'),('single_photon_events','single photon N'),('single_photon_fake','single photon fake'),('mass_fit_lo_MeV','fit lo [MeV]'),('mass_fit_hi_MeV','fit hi [MeV]'),('mass_mean_MeV','mu [MeV]'),('mass_mean_err_MeV','mu err [MeV]'),('mass_sigma_MeV','sigma [MeV]'),('mass_sigma_err_MeV','sigma err [MeV]'),('mass_w68_MeV','w68 [MeV]'),('mass_chi2ndf','chi2/ndf'),('raw_mass_mean_MeV','raw mu [MeV]'),('raw_mass_sigma_MeV','raw sigma [MeV]'),('raw_mass_w68_MeV','raw w68 [MeV]'),('raw_mass_chi2ndf','raw chi2/ndf')]
    out.append('| quantity | value |')
    out.append('|---|---:|')
    for k,label in keys:
        if k in pi0: out.append(f'| {label} | {pi0[k]:.6g} |')
    Path(a.out).write_text('\n'.join(out)+'\n')
    print('wrote', a.out)

if __name__=='__main__': main()
