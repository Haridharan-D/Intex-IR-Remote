# Capture review

Source: supplied labeled serial log. Shell history, user directories, installation traces, and PC-specific details preceding the actual capture have been excluded. The original IR capture section is preserved. Both peer MACs are intentionally unset in the public firmware.

The parser checked the 24 data spaces (short = 0, long = 1) of every one of the 62 frames and reconstructed the reported LSB-first code. A 51-duration frame excludes the initial idle gap. All data marks and spaces were within explicit tolerance ranges. This distinguishes consistent capture from button-label correctness.

## Four mappings to recapture

| Button | Recorded value(s) | Problem |
|---|---|---|
| 1 | 0xD302CF | Same code as 4 |
| 4 | 0xD302CF | Same code as 1 |
| INFO | 0xC303CF | Shares a code captured under HOME |
| HOME | 0xC303CF / 0xEF010F | Two different payloads |

All four are blocked in the transmitter rather than guessed. The 49 others are ready for testing, not guaranteed TV functions.

## Targeted recapture

1. Upload RemoteCapture to ESP32-S3.
2. Close Arduino Serial Monitor and run:
   `python tools/ir_logger.py --port COM25 --output recapture_session.txt`
3. Type `G 1`, press physical 1 twice separately with a two-second pause. Wait until logging finishes.
4. Repeat with `G 4`, `G INFO`, `G HOME`, always checking the printed label before pressing.
5. Type Q. Keep the original log unchanged. Run:
   `python tools/extract_codes.py --recapture recapture_session.txt`
6. The parser replaces only captured button groups with the new observations, recalculates duplicates and regenerates files. Preserve the clean recapture log separately if publishing new data, and update tests to reflect the new evidence.

If a recapture has UNKNOWN, overflow, non-24-bit data or an inconsistent waveform, the parser rejects that log instead of guessing. Capture again. Use a fresh file for each recapture session; if using R, start a clean log to prevent rejected or older frames from being incorporated.
