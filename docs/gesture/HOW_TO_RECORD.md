# How to record gesture data

You need: Python with pyserial and matplotlib. In a terminal (Anaconda Prompt or VS Code terminal):

    pip install pyserial matplotlib

## One-time

1. In the Arduino IDE, open tools/sketches/imu_logger/imu_logger.ino and upload it to the board.
2. CLOSE the Serial Monitor and Serial Plotter. Only one program can use the USB port.

## Each session

1. Open a terminal in the repo folder.
2. Run:

       python tools/record.py --person Hari

   Add --port COM5 (use your own port number) if it cannot find the board by itself.
3. Type a label (flick_up, flick_down, shake, rest, or other), then how many gestures you will do.
4. Press Enter, grab the board (USB connector facing your body), and wait for GO.
5. Do the gesture repeatedly, with a short pause between each, until STOP. The default is 8 seconds.
6. It prints the min and max of every signal and saves a .csv and a .png into the data folder.
7. Repeat for the next label. Type q to quit.

Keep the same grip every time. Record rest and other motion too, because the detector must also
know what is NOT a gesture.

## Looking at a recording

    python tools/view.py                     (newest recording)
    python tools/view.py data/FILENAME.csv

The window has a toolbar: magnifier = zoom, cross arrows = pan, house = reset.
Zoom in on the time axis to inspect a single flick.

## Sharing data with Claude

The data folder is inside the connected project folder, so just say "look at the latest recordings"
and the files can be read from there.

## Troubleshooting

- "No data received": the imu_logger sketch is not uploaded, the Serial Monitor/Plotter is still open,
  or the wrong port was chosen.
- Port in use or access denied: close the Arduino IDE serial windows, then unplug and replug the board.
- Only a straight line in the plot: the board is not moving, or the wrong sketch is running.
- "module 'serial' has no attribute 'Serial'": a different package named serial is installed next to pyserial.
  Run `pip uninstall -y serial pyserial`, then `pip install pyserial`.
