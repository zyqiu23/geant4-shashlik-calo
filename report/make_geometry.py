import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyArrowPatch
import numpy as np

# z positions in mm (detector centre z=0)
seg = [
    ('SPD', -233.5, 15.0, '#4c78a8'),
    ('vac', -218.5, 13.0, '#e6e6e6'),
    ('Pb',  -205.5, 15.0, '#8c564b'),
    ('vac', -190.5, 13.0, '#e6e6e6'),
    ('PS',  -177.5, 15.0, '#54a24b'),
    ('ECAL',-162.5, 396.0, '#f2c14e'),
]
source_z = -5233.5
ecal_front = -162.5
spd_front = -233.5
zbar = -61.2  # 10 GeV energy-weighted ECAL centroid (from ecalLayer)

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(12, 5.2),
                               gridspec_kw={'height_ratios':[1, 1.6]})

# --- full beamline (schematic; detector enlarged) ---
ax1.set_xlim(-5500, 600)
ax1.set_ylim(-1.3, 1.6)
ax1.axhline(0, color='k', lw=0.8)
ax1.plot([source_z], [0], 'o', color='crimson', ms=8)
ax1.text(source_z - 80, -0.9, 'source (0, 0, -5233.5 mm)', ha='left', va='top', fontsize=9, color='crimson')
# beam cone
for dy in (-0.35, 0.0, 0.35):
    ax1.plot([source_z, spd_front], [0, dy], color='orange', lw=1, alpha=0.8)
ax1.annotate('', xy=(spd_front, 0), xytext=(source_z, 0),
             arrowprops=dict(arrowstyle='<->', color='dimgray', lw=1))
ax1.text(-2700, 0.15, '5000 mm (source -> SPD front)', ha='center', fontsize=9, color='dimgray')
ax1.add_patch(Rectangle((spd_front, -0.55), 467, 1.1, facecolor='#f2c14e', edgecolor='k', lw=0.8))
ax1.text(0, 0.72, 'detector: 467 mm', ha='center', fontsize=9)
ax1.text(0, -0.95, 'beam cone: half-angle 0.01 rad', ha='center', fontsize=8, color='darkorange')
ax1.set_yticks([])
ax1.set_xlabel('z [mm]')
ax1.set_title('Beamline and detector placement (schematic)', fontsize=11)

# --- detector zoom ---
for name, z0, w, c in seg:
    ax2.add_patch(Rectangle((z0, -1), w, 2, facecolor=c, edgecolor='k', lw=0.7))
    if name == 'ECAL':
        ax2.text(z0 + 190, 0.35, name, ha='center', va='center', fontsize=10)
        ax2.text(z0 + 190, -0.45, '66 x (2 mm Pb + 4 mm scint) = 396 mm', ha='center', va='center', fontsize=8)
    elif name != 'vac':
        ax2.text(z0 + w/2, 0.35, name, ha='center', va='center', fontsize=9)
    else:
        ax2.text(z0 + w/2, -0.35, 'vac', ha='center', va='center', fontsize=7, color='gray')
ax2.axvline(ecal_front, color='k', ls=':', lw=1)
ax2.text(ecal_front + 4, 1.25, 'ECAL front z = -162.5 mm', fontsize=8)
ax2.axvline(spd_front, color='k', ls=':', lw=1)
ax2.text(spd_front + 4, 1.25, 'SPD front z = -233.5 mm', fontsize=8)
ax2.plot([zbar], [0], 'v', color='navy', ms=9)
ax2.annotate('10 GeV shower centroid: z ~ -61 mm\n(101 mm inside ECAL; 172 mm from SPD front)',
             xy=(zbar, 0), xytext=(20, 1.35), fontsize=8, color='navy',
             arrowprops=dict(arrowstyle='->', color='navy', lw=1))
ax2.annotate('', xy=(ecal_front, -1.25), xytext=(zbar, -1.25),
             arrowprops=dict(arrowstyle='<->', color='navy', lw=1))
ax2.text((ecal_front+zbar)/2, -1.45, 'L(10 GeV) ~ 101 mm', ha='center', fontsize=8, color='navy')
ax2.set_xlim(-245, 245)
ax2.set_ylim(-1.7, 2.2)
ax2.set_yticks([])
ax2.set_xlabel('z [mm]')
ax2.set_title('Detector layers (to scale), with the measured 10 GeV longitudinal centroid', fontsize=11)

plt.tight_layout()
plt.savefig('report/figures/geometry.png', dpi=160)
print('saved report/figures/geometry.png')
