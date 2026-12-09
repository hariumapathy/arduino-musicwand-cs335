# data/

Raw motion recordings used to tune and test the gesture detector. Made with `tools/record.py`.
The PC replay test (`tools/host_test/`) runs every CSV here through the real `gesture.cpp`.

## File names

`<person>_<label>_<date>_<time>.csv`, for example `Hari_flick_up_20261207_101500.csv`.
The label is what the person was asked to do, so the test knows the right answer:

| Label | Meaning | Expected detections |
|---|---|---|
| `flick_up`, `flick_down` | Repeated flicks in one direction | only that flick |
| `shake` | Side-to-side shakes | only shake |
| `rest` | Board held still or lying down | none |
| `other` | Normal movement that is not a gesture | none |

Each CSV has a matching `.png` plot (made by `record.py`; `tools/view.py` opens a zoomable one).

Current set (59 recordings): Hari 52 (11 flick down, 10 flick up, 10 shake, 9 rest, 12 other), Jack 7.
Jack helped record but is not on the team.

## Columns

`person, label, count, t_ms, ax, ay, az, gx, gy, gz`

- `count`: how many gestures the person said they would do (may be empty).
- `t_ms`: board time in milliseconds.
- `ax ay az`: accelerometer, in g (clips at +-4 g).
- `gx gy gz`: gyroscope, in degrees per second. `gy` = up/down wrist turn, `gz` = side to side
  (board held with the USB connector toward the body).

## live_tests/

Text logs saved by `tools/gesture_test.py` while trying gestures live on the board.
