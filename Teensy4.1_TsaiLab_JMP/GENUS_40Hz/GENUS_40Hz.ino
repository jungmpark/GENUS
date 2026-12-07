/*
  Lab Light + Sound 2.3.0 | Teensy 4.1 | 40 Hz | AUTOMATIC POWER-ON RUN

  PUBLICATIONS THIS SKETCH IS INTENDED TO FOLLOW (40 Hz mouse A+V timing):
  [1] Martorell AJ et al. (2019). Multi-sensory Gamma Stimulation Ameliorates
      Alzheimer's-Associated Pathology and Improves Cognition.
      Cell 177, 256-271.e22. https://doi.org/10.1016/j.cell.2019.02.014
      Methods: auditory/visual stimuli for electrophysiology; GENUS stimulation.
  [2] Murdock MH et al. (2024). Multisensory gamma stimulation promotes
      glymphatic clearance of amyloid. Nature 627, 149-156.
      https://doi.org/10.1038/s41586-024-07132-6
      Methods: Noninvasive multisensory stimulation.

  TARGET PULSE ENVELOPES, FROM THOSE METHODS:
    Repetition: 40 Hz = one shared onset every 25 ms.
    LIGHT: HIGH for 12.5 ms, then LOW for 12.5 ms (50% duty cycle).
    SOUND GATE: HIGH for 1 ms, then LOW for 24 ms (4% duty cycle).
    Both pulses START together; they do NOT have the same ending time.

  REQUIRED EXTERNAL SOUND SETTING: a 10 kHz tone during each 1 ms gate.
  Configure the sound device to play that tone only while the gate is HIGH
  (or use a rising-edge trigger configured for a 1 ms, 10 kHz tone burst).
  This pin supplies the tone's envelope, NOT its 10 kHz audio waveform.
  The code alone cannot set/calibrate sound level, light intensity, device
  latency, or neural entrainment. Measure physical outputs at the animal
  and follow the selected paper's apparatus, intensity, and exposure methods.
  Matching these control pulses is not a claim of full protocol replication.

  EVERY POWER-ON / RESET / UPLOAD:
    1. Wait 30 seconds with BOTH outputs LOW.
    2. Pulse BOTH outputs for ONE HOUR (3600 seconds).
    3. Stop with BOTH outputs LOW; stay stopped until power/reset or serial s.
  Upload once: this sequence then runs whenever power comes on, with no
  computer, Serial Monitor, or Start button required.
  The 30-second startup buffer is our requested convenience setting, not a
  habituation duration taken from either publication.

  EDIT THE TWO PIN NUMBERS BELOW to match your wiring.
  Keep PulseFirmware.h in the same folder as this file.

  Wiring (the names below refer to the settings, not fixed pin numbers):
    LIGHT_OUTPUT_PIN --> light driver's control input
    SOUND_OUTPUT_PIN --> sound device's trigger/gate input
    Teensy GND ------+-> light driver's control-input ground
                     +-> sound device's control-input ground

  Both signals share the same ground reference. Do NOT join the two signal
  wires together. These are 3.3 V logic/control outputs, not power outputs
  for a light or speaker. Use devices with compatible control inputs.
  The sound device supplies the sound; this sketch only gates/triggers it.
  It does not generate an audio waveform or set the sound's pitch/volume.

  Both pins follow one timer phase. Their writes occur one after another
  in the same interrupt; exact electrical or light/sound simultaneity has
  not been measured. Device delays must also be checked on the bench.
*/
#include <Arduino.h>

// =====================================================================
// CHOOSE YOUR TWO OUTPUT PINS HERE
// Use the digital pin numbers printed on the Teensy 4.1 (not header position).
// Change these two numbers, save, then compile/upload this sketch again.
// Choose TWO DIFFERENT pins from 0 through 41; reserve them for this sketch.
// GND is a physical GND connection on the board, not a setting in the code.
// =====================================================================
constexpr int LIGHT_OUTPUT_PIN = 10;  // Signal wire to the LIGHT driver.
constexpr int SOUND_OUTPUT_PIN = 11;  // Signal wire to the SOUND device.

// PUBLISHED 40 Hz PULSE TIMING: shared onset, separate HIGH durations.
// 1,000 microseconds (us) = 1 millisecond (ms). LOW = PERIOD - that pin's HIGH.
constexpr uint32_t PERIOD_US = 25000UL;      // BOTH repeat every 25 ms: 40 Hz.
constexpr uint32_t LIGHT_HIGH_US = 12500UL;  // LIGHT: 12.5 ms HIGH, 12.5 ms LOW.
constexpr uint32_t SOUND_HIGH_US = 1000UL;   // SOUND GATE: 1 ms HIGH, 24 ms LOW.
// Set 10 kHz on the EXTERNAL sound device. No tone carrier is generated here.

// =====================================================================
// POWER-ON WAIT AND SESSION LENGTH - EDIT THESE VALUES IF NEEDED
// The countdown begins when this sketch starts after power-on/reset/upload.
// BOTH pins remain LOW during the wait. 30UL means a 30-second wait.
constexpr uint32_t STARTUP_DELAY_SECONDS = 30UL;

// 3600UL = ONE HOUR OF PULSES, measured from the first HIGH, AFTER the wait.
// Total sequence: about 30 seconds waiting + 60 minutes stimulation.
// After the hour, BOTH outputs stay LOW. It does not repeat automatically.
// A new power cycle/reset starts the full wait and one-hour session again.
// Optional: 0UL means no automatic time limit. Maximum: 2,147,483 seconds.
constexpr uint32_t SESSION_SECONDS = 3600UL;
// =====================================================================

// HOW TO RUN: select Teensy 4.1 and USB Type: Serial in Arduino IDE.
// Upload once, then supply power: the wait and session run AUTOMATICALLY.
// Optional Serial Monitor commands at 9600 baud:
//   x = stop BOTH immediately and cancel any pending automatic start.
//   s = arm a NEW 30-second wait and session after Stop/completion.
//   ? = report WAITING / RUNNING / STOPPED and the configured settings.
// s during a wait/run does not reset it or skip the wait. Enter is optional.
// USB disconnect/reconnect without a reset does not restart the sequence.
// Power loss/reset starts over; elapsed session time is not saved.
// The released v2.0.0 Windows app does not yet support this firmware version.
// The timer and command-handling code is in the companion file below.
#include "PulseFirmware.h"
