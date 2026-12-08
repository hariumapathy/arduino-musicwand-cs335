"""wandplot.py - load, summarize and plot recordings made by record.py.

Used by record.py and view.py. You do not run this file directly.
"""
import csv
import os

COLUMNS = ["t_ms", "ax", "ay", "az", "gx", "gy", "gz"]


def load(path):
    """Read one recording. Returns (info, data).

    info = {"person", "label", "count"}; data = {column name: list of numbers}.
    """
    data = {c: [] for c in COLUMNS}
    info = {"person": "", "label": "", "count": ""}
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            info["person"] = row["person"]
            info["label"] = row["label"]
            info["count"] = row["count"]
            for c in COLUMNS:
                data[c].append(float(row[c]))
    return info, data


def summary(data):
    """A few lines of text: how many samples, the rate, and min/max of every column."""
    n = len(data["t_ms"])
    if n < 2:
        return ["Not enough samples."]
    secs = (data["t_ms"][-1] - data["t_ms"][0]) / 1000.0
    lines = ["%d samples over %.1f s = about %.0f samples per second" % (n, secs, n / secs)]
    for c in COLUMNS[1:]:
        v = data[c]
        lines.append("  %s: min %8.2f   max %8.2f" % (c, min(v), max(v)))
    return lines


def plot_file(path, show=False):
    """Plot a recording: accelerometer on top, gyroscope below.

    Always saves a PNG next to the CSV and returns its path.
    show=True also opens a window where you can zoom and pan with the toolbar.
    """
    import matplotlib
    if not show:
        matplotlib.use("Agg")   # draw to a file only, no window
    import matplotlib.pyplot as plt

    info, data = load(path)
    t0 = data["t_ms"][0]
    t = [(x - t0) / 1000.0 for x in data["t_ms"]]

    fig, (top, bottom) = plt.subplots(2, 1, sharex=True, figsize=(12, 7))
    for c in ("ax", "ay", "az"):
        top.plot(t, data[c], label=c)
    top.set_ylabel("acceleration (g)")
    top.legend(loc="upper right")
    top.grid(True)

    for c in ("gx", "gy", "gz"):
        bottom.plot(t, data[c], label=c)
    bottom.set_ylabel("rotation speed (deg/s)")
    bottom.set_xlabel("time (s)")
    bottom.legend(loc="upper right")
    bottom.grid(True)

    title = "%s - %s" % (info["person"], info["label"])
    if info["count"]:
        title += " - %s gestures" % info["count"]
    fig.suptitle(title)
    fig.tight_layout()

    png = os.path.splitext(path)[0] + ".png"
    fig.savefig(png, dpi=110)
    if show:
        plt.show()
    plt.close(fig)
    return png
