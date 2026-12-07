TEENSY 4.1 - 40 Hz LIGHT AND SOUND GATES - FIRMWARE 2.3.0

WHAT TO SEND / KEEP TOGETHER
  GENUS_40Hz/GENUS_40Hz.ino
  GENUS_40Hz/PulseFirmware.h
Both files are required. Keep them in the same GENUS_40Hz folder.
Extract this ZIP before opening the sketch; do not upload from inside the ZIP.

SOFTWARE AND UPLOAD
1. Install Arduino IDE with PJRC Teensy board support:
   https://www.pjrc.com/teensy/td_download.html
   For Arduino IDE 2, add this in Preferences > Additional Boards Manager URLs:
   https://www.pjrc.com/teensy/package_teensy_index.json
   Then use Boards Manager to install Teensy support.
   This source was compiled with Teensy core 1.62.0.
2. Open GENUS_40Hz/GENUS_40Hz.ino. PulseFirmware.h must stay beside it.
3. Select Teensy 4.1, USB Type: Serial, and the connected board/port.
4. Use a USB data cable and upload. No separate third-party sketch libraries,
   Python installation, Windows setup executable, or computer are required
   for subsequent standalone operation. IntervalTimer comes with Teensy support.

BEHAVIOR AFTER UPLOAD, POWER-ON, OR RESET
  Both outputs LOW for 30 seconds after sketch startup.
  Then a full one-hour session of 40 Hz pulses.
  Then both outputs LOW indefinitely until power/reset or optional serial s.
  It starts automatically after uploading too; no Start command is required.
  A power cycle/reset starts a fresh wait and hour, not a resumed session.

HARDWARE THEY STILL NEED TO CONFIGURE
  A Teensy 4.1, an appropriate board power source, and compatible external
  light/sound equipment with 3.3 V-compatible control inputs.
  Default pin 10 -> light driver's control input.
  Default pin 11 -> sound generator's trigger/gate input.
  Teensy GND -> BOTH devices' control-input grounds (shared common ground).
  The signal pins supply control signals, not power for a light or speaker.
  Edit LIGHT_OUTPUT_PIN and SOUND_OUTPUT_PIN near the top if wiring differs.

  Light gate: 12.5 ms HIGH + 12.5 ms LOW.
  Sound gate: 1 ms HIGH + 24 ms LOW.
  Both onsets are scheduled together every 25 ms (40 Hz).
  The EXTERNAL sound device must generate a 10 kHz tone during each 1 ms gate,
  or be configured to trigger a 1 ms, 10 kHz burst on each rising edge.
  The Teensy pin does not generate the 10 kHz audio carrier.

OPTIONAL SERIAL MONITOR
  ? = state/settings; x = stop/cancel wait; s = fresh wait/session after Stop.
  No Serial Monitor connection is needed to run. 9600 baud is fine for monitor
  settings; Teensy native USB does not use that setting to time the pulses.

REFERENCES AND VERIFICATION
  Opening sketch comments identify Martorell et al., Cell (2019),
  doi:10.1016/j.cell.2019.02.014, and Murdock et al., Nature (2024),
  doi:10.1038/s41586-024-07132-6, as pulse-envelope/onset timing references.
  The 30-second buffer is a user-requested addition, not study habituation.
  Source development passed 31 host cases and three Teensy target builds.
  The two source files here are byte-identical to the compiled 40 Hz inputs.
  No physical upload/power-cycle or electrical/optical/acoustic testing has
  been performed. Confirm actual gate signals, light/sound envelopes, onset
  alignment, brightness and sound level at the animal before experiments.
  Pin state during bootloader/reset intervals is outside sketch control.
