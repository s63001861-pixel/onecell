"""CC/CV loop (averaged behavioural model), balancer channel switching, tolerance Monte Carlo."""
import pathlib, numpy as np, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
here = pathlib.Path(__file__).resolve().parent
plt.rcParams.update({"font.family":"serif","font.serif":["Times New Roman","Liberation Serif"],
                     "font.size":12,"axes.grid":True,"lines.linewidth":2})
# 1. Ideal CC/CV: 1 A limit, 3.55 V limit, cell = source + 80 mohm
R, ICC, VCV = 0.08, 1.0, 3.55
for ocv in (3.0, 3.2, 3.4, 3.5):
    i = max(0.0, min(ICC, (VCV - ocv) / R))
    print(f"CC/CV ideal, cell {ocv} V: {i:.2f} A ({'CC' if i >= ICC else 'CV'})")
# 2. Channel change: output capacitor keeps the old cell voltage
Cout, Ron = 100e-6, 2*0.1          # two PhotoMOS in series, 0.1 ohm each
for dv in (0.05, 0.3):
    print(f"Switching with {dv*1e3:.0f} mV left on the bus: {dv/(Ron+R):.2f} A peak, tau {(Ron+R)*Cout*1e6:.0f} us")
for Rb in (100.0, 1000.0):
    print(f"Bleed {Rb:.0f} ohm: 3.6 V to 0.3 V in {Rb*Cout*np.log(3.6/0.3)*1e3:.0f} ms")
# 3. Monte Carlo of CV set point, 1 % feedback resistors, 1 % reference
rng = np.random.default_rng(1); n = 100000
vref = 0.8*rng.uniform(0.99, 1.01, n)
r1 = 34.4e3*rng.uniform(0.99, 1.01, n); r2 = 10e3*rng.uniform(0.99, 1.01, n)
v = vref*(1 + r1/r2)
print(f"CV set point: mean {v.mean():.3f} V, min {v.min():.3f}, max {v.max():.3f}, above 3.600 V: {100*(v>3.6).mean():.2f} %")
fig, ax = plt.subplots(figsize=(7, 4)); ax.hist(v, bins=80)
ax.set_xlabel("CV set point (V)"); ax.set_ylabel("Samples"); fig.tight_layout(); fig.savefig(here/"cv_tolerance.png", dpi=200)
