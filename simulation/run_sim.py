"""Run the ngspice models, save plots and a summary. Needs ngspice, numpy, matplotlib."""
import pathlib, subprocess, tempfile, numpy as np, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
here = pathlib.Path(__file__).resolve().parent
plt.rcParams.update({"font.family": "serif", "font.serif": ["Times New Roman", "Liberation Serif"],
                     "font.size": 12, "axes.grid": True, "lines.linewidth": 2})

def run(text, vecs):
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        text = text.replace(".tran 0 ", ".tran 100n ")  # ngspice rejects the LTspice-style TSTEP of 0
        body = (text.rstrip() + "\n").replace(".end\n", f".control\nrun\nwrdata {d/'o'} {vecs}\n.endc\n.end\n")
        (d/"c.cir").write_text(body)
        subprocess.run(["ngspice", "-b", str(d/"c.cir")], capture_output=True, check=False)
        a = np.loadtxt(d/"o")
    return a[:, 0], [a[:, i] for i in range(1, a.shape[1], 2)]

buck = (here/"buck.cir").read_text()
def steady(c):
    t, (v, i) = run(c, "v(out) i(L1)")
    m = t > 4e-3
    return t, v, i, np.trapezoid(v[m], t[m])/np.ptp(t[m]), np.ptp(v[m]), i[m].max(), np.ptp(i[m])

print("case, Vout avg (V), Vripple (mV), IL peak (A), IL ripple (A), start-up IL peak (A)")
cases = {"base": buck,
         "ESR 50 mohm": buck.replace("C1 out 0 100u", "C1 out e 100u\nResr e 0 50m"),
         "L = 10u": buck.replace("22u", "10u"), "L = 47u": buck.replace("22u", "47u")}
for name, c in cases.items():
    t, v, i, va, vr, ip, ir = steady(c)
    print(f"{name}, {va:.3f}, {vr*1e3:.1f}, {ip:.2f}, {ir:.2f}, {i.max():.2f}")
    if name == "base":
        fig, ax = plt.subplots(2, 1, sharex=True, figsize=(7, 5))
        ax[0].plot(t*1e3, v); ax[0].set_ylabel("Output voltage (V)")
        ax[1].plot(t*1e3, i); ax[1].set_ylabel("Inductor current (A)"); ax[1].set_xlabel("Time (ms)")
        fig.tight_layout(); fig.savefig(here/"buck.png", dpi=200)

print("\nOpen loop into a cell (voltage source + 80 mohm cell and wiring): cell V, average current (A)")
for vc in (3.0, 3.2, 3.4, 3.6):
    c = buck.replace("R1 out 0 3.6", f"Rw out b 80m\nVb b 0 {vc}").replace("C1 out 0 100u", f"C1 out 0 100u IC={vc}")
    c = c.replace(".tran 0 5m 0 50n", ".tran 0 20m 0 100n uic")
    t, (i,) = run(c, "i(L1)")
    m = t > 18e-3
    print(f"{vc}, {np.trapezoid(i[m], t[m])/np.ptp(t[m]):.2f}")

t, (v, i) = run((here/"precharge.cir").read_text(), "v(out) i(V1)")
i = -i
print(f"\nPrecharge: peak current {i.max():.3f} A, 95 % reached at {(t[np.argmax(v > 0.95*29.2)]-1e-3)*1e3:.0f} ms")
fig, ax = plt.subplots(2, 1, sharex=True, figsize=(7, 5))
ax[0].plot(t*1e3, v); ax[0].set_ylabel("Capacitor voltage (V)")
ax[1].plot(t*1e3, i); ax[1].set_ylabel("Current (A)"); ax[1].set_xlabel("Time (ms)")
fig.tight_layout(); fig.savefig(here/"precharge.png", dpi=200)
