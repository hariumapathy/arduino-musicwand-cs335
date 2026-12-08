"""view.py - open a recording in a window you can zoom and pan.

Run:   python tools/view.py                      (opens the newest file in data/)
       python tools/view.py data/Hari_flick_up_20261207_101500.csv

In the plot window use the toolbar: the magnifier box zooms, the cross arrows pan,
the house resets the view. Zooming on the x axis lets you inspect a single flick.
"""
import glob
import os
import sys

import wandplot


def main():
    if len(sys.argv) > 1:
        path = sys.argv[1]
    else:
        folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
        files = glob.glob(os.path.join(folder, "*.csv"))
        if not files:
            sys.exit("No recordings found in the data folder yet. Run record.py first.")
        path = max(files, key=os.path.getmtime)
    print("Opening", path)
    info, data = wandplot.load(path)
    for line in wandplot.summary(data):
        print(line)
    wandplot.plot_file(path, show=True)


if __name__ == "__main__":
    main()
