#!/usr/bin/env python3
"""Small summary figures built from the text result files (no ROOT needed)."""
import argparse, os, re
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.colors import LogNorm

ORANGE = "#f2a541"
TEAL = "#1b7f79"
NAVY = "#0b3c5d"
RED = "#c0392b"
BLUE = "#2e6f9e"

def parse_kv(path):
    out = {}
    if not os.path.exists(path):
        return out
    for line in open(path):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) >= 2:
            try:
                out[parts[0]] = float(parts[1])
            except ValueError:
                out[parts[0]] = parts[1]
    return out

def make_confusion(plots, outdir):
    pid = parse_kv(os.path.join(plots, "pid_results.txt"))
    if not pid:
        return
    names = ["gamma", "e", "pi"]
    labels = [r"$\gamma$", r"$e^-$", r"$\pi^+$"]
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.5))
    for ax, tag, title in [(axes[0], "training", "Training sample"),
                           (axes[1], "validation", "Independent validation")]:
        mat = np.zeros((3, 3))
        for i, n in enumerate(names):
            for j, m in enumerate(names):
                mat[i, j] = 100.0 * pid.get(f"{tag}_{n}_to_{m}", 0.0)
        im = ax.imshow(mat, vmin=0, vmax=100, cmap="Blues")
        for i in range(3):
            for j in range(3):
                ax.text(j, i, f"{mat[i,j]:.1f}%", ha="center", va="center",
                        color="white" if mat[i, j] > 55 else "black", fontsize=11)
        ax.set_xticks(range(3), labels)
        ax.set_yticks(range(3), labels)
        ax.set_xlabel("reconstructed")
        ax.set_ylabel("true")
        ax.set_title(title)
    cbar = fig.colorbar(im, ax=axes, fraction=0.025, pad=0.02)
    cbar.set_label("row-normalised fraction [%]")
    T = pid.get("spd_threshold_MeV", 2.25)
    Ec = pid.get("energy_cut_MeV", 7500.0)
    fig.suptitle(rf"PID confusion matrices (E = PS+ECAL; SPD seed threshold {T:.2f} MeV; E cut {Ec/1000:.2f} GeV)",
                 fontsize=10.5)
    fig.savefig(os.path.join(outdir, "pid_confusion.png"), dpi=170, bbox_inches="tight", pad_inches=0.12)
    plt.close(fig)

def make_ps_effect(plots, outdir):
    path = os.path.join(plots, "ps_effect.txt")
    if not os.path.exists(path):
        return
    rows = []
    for line in open(path):
        if line.startswith("#") or not line.strip():
            continue
        p = line.split()
        rows.append([float(x) for x in p[:5]])
    if not rows:
        return
    a = np.array(rows)
    E, res_w, res_n = a[:, 0], a[:, 2] * 100, a[:, 4] * 100
    fig, ax = plt.subplots(figsize=(7.2, 4.8))
    ax.plot(E, res_n, "o--", color=RED, label="without PS (ECAL only)")
    ax.plot(E, res_w, "o-", color=TEAL, label="with PS (PS+ECAL, required)")
    ax.set_xscale("log")
    ax.set_xlabel("photon energy [GeV]")
    ax.set_ylabel(r"core $\sigma(E)/E$ [%]")
    ax.set_title("Effect of including the preshower layer in the energy")
    ax.grid(True, which="both", alpha=0.25)
    ax.legend()
    for x, y in zip(E, res_w):
        ax.annotate(f"{y:.2f}%", (x, y), textcoords="offset points", xytext=(4, -12),
                    fontsize=8, color=TEAL)
    fig.savefig(os.path.join(outdir, "ps_effect.png"), dpi=170, bbox_inches="tight", pad_inches=0.12)
    plt.close(fig)


def make_energy_residuals(plots, outdir):
    cal = parse_kv(os.path.join(plots, "calib_params.txt"))
    rows = []
    path = os.path.join(plots, "energy_peaks.txt")
    if not os.path.exists(path) or not cal:
        return
    for line in open(path):
        if line.startswith("#") or not line.strip():
            continue
        p = line.split()
        rows.append([float(x) for x in p[:6]])
    if not rows:
        return
    a, b = cal.get("a", 0), cal.get("b", 0)
    E = np.array([r[0] for r in rows])
    resid = np.array([100.0 * (r[0] * 1000.0 - (a * r[1] + b)) / (r[0] * 1000.0) for r in rows])
    fig, ax = plt.subplots(figsize=(7.2, 4.8))
    ax.axhline(0, color="gray", lw=1)
    ax.plot(E, resid, "o-", color=TEAL)
    for x, y in zip(E, resid):
        ax.annotate(f"{y:+.2f}%", (x, y), textcoords="offset points", xytext=(5, 5), fontsize=8)
    ax.set_xscale("log")
    ax.set_xlabel("photon energy [GeV]")
    ax.set_ylabel(r"$(E_{true} - (a\mu+b))/E_{true}$ [%]")
    ax.set_title("Residuals of the linear energy calibration")
    ax.grid(True, which="both", alpha=0.25)
    fig.savefig(os.path.join(outdir, "energy_residuals.png"), dpi=170, bbox_inches="tight", pad_inches=0.12)
    plt.close(fig)

def make_energy_calibration(plots, outdir):
    """Combined linearity fit (top) and calibration residual (bottom)."""
    cal = parse_kv(os.path.join(plots, "calib_params.txt"))
    path = os.path.join(plots, "energy_peaks.txt")
    if not os.path.exists(path) or not cal:
        return
    rows = []
    for line in open(path):
        if line.startswith("#") or not line.strip():
            continue
        p = line.split()
        rows.append([float(x) for x in p[:6]])
    if not rows:
        return
    a, b = cal.get("a", 0), cal.get("b", 0)
    E = np.array([r[0] for r in rows])
    mu = np.array([r[1] / 1000.0 for r in rows])
    mu_err = np.array([r[2] / 1000.0 for r in rows])
    resid = np.array([100.0 * (r[0] * 1000.0 - (a * r[1] + b)) / (r[0] * 1000.0) for r in rows])

    fig, (ax1, ax2) = plt.subplots(
        2, 1, figsize=(4.4, 4.7),
        gridspec_kw={"height_ratios": [1.55, 1.0]})
    ax1.errorbar(mu, E, xerr=mu_err, fmt="o", color=TEAL, ecolor=TEAL,
                 markersize=4, linewidth=1, capsize=2)
    xx = np.linspace(0.0, mu.max() * 1.03, 200)
    ax1.plot(xx, a * xx + b / 1000.0, color=RED, lw=1.5)
    ax1.set_xlim(0.0, 52.0)
    ax1.set_ylim(0.0, 325.0)
    ax1.set_xlabel(r"reconstructed peak $\mu$ [GeV]", fontsize=9)
    ax1.set_ylabel(r"$E_{\rm true}$ [GeV]", fontsize=9)
    ax1.tick_params(labelsize=8)
    ax1.grid(True, alpha=0.25)
    ax1.text(0.04, 0.90, r"$E_{\rm true}=a\mu+b$", transform=ax1.transAxes, fontsize=9)

    ax2.axhline(0, color="gray", lw=1)
    ax2.plot(E, resid, "o-", color=TEAL, markersize=3.5, lw=1.1)
    ax2.set_xscale("log")
    ax2.set_xlim(0.8, 420.0)
    ax2.set_xlabel("photon energy [GeV]", fontsize=9)
    ax2.set_ylabel(r"residual [%]", fontsize=9)
    ax2.tick_params(labelsize=8)
    ax2.grid(True, which="both", alpha=0.22)
    fig.tight_layout(pad=0.35)
    fig.savefig(os.path.join(outdir, "energy_calibration.png"),
                dpi=200, bbox_inches="tight", pad_inches=0.06)
    plt.close(fig)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--plots", default="../g4work/data/geom467/plots")
    ap.add_argument("--outdir", default="figures")
    args = ap.parse_args()
    os.makedirs(args.outdir, exist_ok=True)
    make_confusion(args.plots, args.outdir)
    make_ps_effect(args.plots, args.outdir)
    make_energy_residuals(args.plots, args.outdir)
    make_energy_calibration(args.plots, args.outdir)
    print("summary figures written to", args.outdir)
