# Gesture detection notes (Hari)

Goal, minimum: flick up, flick down, shake/wiggle.
Stretch: tilt, then soft versus strong (strength).

## Mental model

1. The IMU is two sensors. The accelerometer reports how hard the board is being pushed along 3 axes, in g. At rest it reads 1 g because gravity pushes on it. The gyroscope reports how fast the board is rotating around 3 axes, in degrees per second.
2. The readings arrive as a stream: about 100 per second, one every 10 ms. Plotted, the stream is a trace, like a heart monitor.
3. A gesture is a shape in that trace. A flick is one sharp spike. A shake is a run of spikes that keep flipping sign.
4. A threshold detector watches the trace for that shape: a number above a limit, a sign (up or down), and a count within a time window.
5. Thresholds cannot be guessed. They come from looking at plots of your own motions.

## Pieces of a threshold detector

- Gravity removal: a slow running average follows gravity, and subtracting it leaves only the motion.
- Threshold: the peak must be bigger than ordinary hand jitter.
- Sign: positive or negative along an axis tells up from down, or left from right.
- Cooldown: after a detection, ignore input for a short time so the return stroke is not counted.
- State machine: IDLE, then a peak seen, then COOLDOWN, then back to IDLE.
- Window: for a shake, count sign flips inside the last few hundred milliseconds.

## Experiments to do with imu_viewer (accelerometer first, then gyro)

1. Lay the board flat and still. Note the three lines and "total". Total should sit near 1.
2. Tilt the board on each edge in turn. Work out which line (ax, ay, az) goes to about +1 or -1 for each direction. Write the result in the table below.
3. Move the board up fast and stop, 10 times. Then down, 10 times. Look for a spike, then an opposite spike.
4. Shake side to side, then up and down, about 5 shakes each.
5. Repeat 3 and 4 with the gyro switch on (PLOT_GYRO 1).
6. Screenshot the plotter for each and note the peak sizes.

## Axis map (fill in)

| Board direction | Line that goes positive |
|---|---|
| Tilted so the long edge points up | |
| Tilted so the USB end points up | |
| Flat, component side up | |

NOTES (Claude, take this and update tables where possible):

PLOT GYRO = 0:
- when board is flat on table, top of microcontroller facing up: az = 1, ax and ay near 0
- when board is titled side such that the usb port is facing up, top of controller facing away from me: ax = -1, ay and az near 0
- when board is tilted to its right side such that the usb port is facing me, top of board facing to the right: ay = -1, ax and az near 0

PLOT GYRO = 1:
- 

## Measurements (from 33 recordings by Hari, reviewed 12/8; breadboard held with USB toward the body)

| Motion | Signal | What it looks like | Numbers |
|---|---|---|---|
| Rest (held still) | all gyro axes | flat | peak below 36 deg/s |
| Other (so far, too gentle) | all gyro axes | small wobble | peak below 125 deg/s |
| Flick up | gy | big positive peak, then a smaller negative return 0.12 to 0.34 s later | lead peak +703 to +1277 (median 1000), 22 flicks |
| Flick down | gy | big negative peak, then a smaller positive return 0.04 to 0.25 s later | lead peak -918 to -1678 (median 1268), 25 flicks |
| Shake (side to side) | gz | burst of about 4 to 5 alternating swings, about 4.8 Hz | gz swings of +-500 to +-1000; 7 or more alternating peaks beyond 250 in 0.6 s |

Other findings:
- The accelerometer clips at +-4 g on every flick and shake, so use the gyro for these gestures.
- The gyro range is +-2000 deg/s. The hardest flick reached 1678, so there is about 16 percent headroom.
- Flicks never had more than 2 alternating gz peaks (beyond 250) in 0.6 s. Shakes always had 7 or more. Rest and other had 0.
- Gap between flicks was at least 0.78 s.
- Effective sampling rate is about 67 samples per second (14 to 16 ms apart, sometimes up to 26 ms), not 100. Cause not investigated.
- Every declared flick count matched the number of lead peaks.

## Candidate rules (not final, tuned on Hari only)

1. Flick up: gy rises above about +400 deg/s. Flick down: gy falls below about -400 deg/s. (Every lead peak was at least 703. Nothing non-gesture exceeded 125.)
2. After a flick, ignore input for about 0.5 s. This swallows the return stroke, which can be as strong as the weakest lead peak of the opposite gesture.
3. Shake: at least 4 alternating-sign gz peaks beyond +-250 deg/s within 0.6 s.

## Decisions made (12/6)

1. Board on a small breadboard, held with the USB connector facing the body (subject to change).
2. Shake: side to side only.
3. Flick up and down: use the gyroscope (wrist rotation). Accelerometer stays available.
4. A flick waits about 200 ms before firing, to rule out a shake. Accuracy over speed.
5. No hold-to-gesture button for the proof of concept. Reconsider soon.

## Still pending

- The threshold numbers (from plots and recorded trials).
- Tilt and soft versus strong strength (stretch).

## Making thresholds that generalize across people

People flick with different speed and force, so one person's thresholds will not fit everyone perfectly. Plan:

1. Record trials from several people: Hari, Dylan, and 2 or 3 others, about 10 flicks up, 10 down and 10 shakes each, plus "not a gesture" motion (waving, picking the board up, walking).
2. Tune on one person's trials only. Then test on the others WITHOUT changing anything. That number is the honest score. Tuning and scoring on the same trials flatters the result (overfitting).
3. For each candidate threshold, count misses (a real gesture not detected) and false triggers (a non-gesture detected). Pick the point with margin, below the weakest real gestures and above the strongest non-gesture motion.
4. Prefer features that vary less between people than raw size: a short spike, the sign pattern, the peak followed by an opposite peak.
5. Give instant feedback (a beep or a print) when a gesture is detected. People adjust their motion to the device within a few tries.
6. Stretch: a 3-flick calibration at start-up that sets the threshold to about half of the person's average peak.
7. Report the per-person hit rates in the written report.

## Second review (12/8 night): 59 recordings, incl. Jack (held-out person)

Ran a replay of the candidate detector on every recording (tools/simulate_detector.py data).
Proposed starting rules (NOT yet approved by Hari/Dylan):
- Flick: |gy| > 500 deg/s. Wait 0.2 s, direction = sign of the biggest gy in that window. Ignore if biggest |gz| in the window is larger than the gy peak (that is a shake, not a flick). 0.5 s cooldown.
- Shake: >= 4 alternating-sign gz peaks beyond +-250 deg/s within 0.6 s. One event per burst (burst ends after 0.5 s quiet). Fires ~0.3-0.5 s after the first swing.

Results (fixed rules, tuned on Hari, then run on Jack):
- Flicks: 70 detected for Hari, 19 for Jack, every one in the right direction (0 wrong-direction). Hari flick_up: 33 detected vs 34 declared (one possible miss).
- Shakes: 12/12 shake files detected (10 Hari, 2 Jack); no flick misfires in shake files.
- Rest + other: 0 false triggers across 23 files.
- Earlier version (flick threshold 400, no gz check) misfired once: Jack's shake had a gy of ~-490 during a hard gz swing. Fixed by threshold 500 + gz check.
- Flick threshold sweep: any value 400-650 gives the same flick results; 700 starts missing real flicks. 500 chosen for margin on both sides.

Caveats:
- "Other" is still gentle: biggest non-gesture values were gx 516, gy 308, gz 293 deg/s, accel 3.2 g. Nothing yet hard enough to test the false-trigger margin (threshold 500). Need: walking, arm swings, waving, twisting the wand about its long axis, picking up/putting down, tapping, fast tilting.
- Jack: only 5 gesture files, 1 flick_down file. Jack's up flicks are weaker (lead peaks ~630-1080) with returns sometimes bigger than the lead (-880 vs +690). Only the 0.5 s cooldown prevents a up->down misread there.
- Declared counts are unreliable (blank in some files; Jack_flick_up says 3, trace shows 6 flicks; some shake files declared 4-5 bursts but 1-2 detected, maybe bursts closer than 0.5 s). Do not use declared counts as ground truth yet.
