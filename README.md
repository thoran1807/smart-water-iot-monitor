# Smart water monitor

Two ESP32 sketches that watch a small water network and report to the Blynk phone app:

| Sketch | Measures | Reports |
|---|---|---|
| [`leak_detect.cpp`](leak_detect.cpp) | Water volume in a main pipe and its two branches, and line pressure | Volumes, pressure, a leak alarm, push notifications |
| [`tank_level.cpp`](tank_level.cpp) | Water level in a tank, in four steps | Level label, a low-level alarm, push notifications |

## Leak detection

Three pulse-output flow meters count pulses on interrupts. Volume in litres is the pulse
count divided by a per-sensor calibration constant (`factor1` to `factor3`, in pulses per
litre), so each meter can be calibrated on its own.

```
main pipe (V1) ──┬── branch L (V2)
                 └── branch R (V3)

lost water = V1 − (V2 + V3)
```

The serial dashboard shows `V1`, `V2`, `V3`, their sum and the difference, updated every
two seconds. A growing difference means water leaves between the main meter and the
branch meters.

**The alarm uses pressure, not the difference.** The first time the main pipe has moved
0.1 L, the current pressure is stored as the baseline. From then on, a drop of more than
15 kPa below the baseline raises the leak alarm, and the alarm clears when pressure comes
back.

Pressure comes from an analog transducer: `kPa = (volts − 0.33) × 400`, with the 12-bit
ADC read as 0 to 3.3 V.

## Tank level

Four probes sit at increasing heights in the tank and are read as analog values. Each has
its own threshold, and levels are checked from the bottom up, so a probe only counts if
every probe below it is also above its threshold:

| Bottom probes above threshold | Level |
|---|---|
| 0 | Critical (Very Low) |
| 1 | Low (25%) |
| 2 | Medium (50%) |
| 3 | High (75%) |
| 4 | Very High (100%) |

Entering and leaving "Critical" sends a notification.

## Wiring

| Sketch | Signal | ESP32 pin |
|---|---|---|
| `leak_detect` | Main pipe flow meter | 32 |
| `leak_detect` | Branch L flow meter | 33 |
| `leak_detect` | Branch R flow meter | 27 |
| `leak_detect` | Pressure transducer | 34 |
| `tank_level` | Probes, bottom to top | 32, 33, 34, 35 |

All analog inputs are on ADC1 pins, which keep working while Wi-Fi is on. Flow meter pins
use the internal pull-up.

## Setup

1. Install the ESP32 board package and the Blynk library for the Arduino IDE. The sketches
   are saved as `.cpp`; in the IDE, put each in its own folder named after it and rename it
   to `.ino`.
2. Create a Blynk template. `leak_detect` uses virtual pins V0 to V2 for volumes and V3
   for the leak LED. `tank_level` uses V4 for the level text.
3. Create the events `leak_detected`, `leak_resolved`, `low_tank` and `tank_refilled`.
4. Replace the placeholders at the top of each sketch (`YOUR_TEMPLATE_ID`,
   `YOUR_TEMPLATE_NAME`, `YOUR_AUTH_TOKEN`, `YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`). Do
   not commit real values.
5. Upload, and open the serial monitor at 115200 baud.

## Known limitations

- Volumes are totals since boot, not flow rates, and are lost on reset.
- The pressure baseline is taken once per boot and never updated, so slow pressure changes
  from the supply side look like a leak.
- The volume difference is displayed but does not trigger the alarm.
- Pulses are not debounced, and the probe thresholds are fixed constants.
