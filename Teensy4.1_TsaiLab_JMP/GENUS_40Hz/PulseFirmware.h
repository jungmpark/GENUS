#ifndef LAB_LIGHT_SOUND_FIRMWARE_H
#define LAB_LIGHT_SOUND_FIRMWARE_H
/*
  Lab Light + Sound 2.3.0 - Teensy 4.1 automatic power-on session.
  The GENUS_40Hz sketch follows pulse-envelope/onset timing reported by:
  Martorell et al., Cell (2019), doi:10.1016/j.cell.2019.02.014;
  Murdock et al., Nature (2024), doi:10.1038/s41586-024-07132-6.
  Read the opening comments in that sketch for the external 10 kHz tone
  requirement and the distinction between control timing and physical output.
  To change pins or timing, edit the SETTINGS in your .ino sketch instead.

  setup() runs once after reset; loop() handles USB/serial commands.
  One hardware timer calls pulseTick() every 500 us for BOTH outputs.
  Power-on/reset arms one delayed session. No USB host or Start command
  is needed. The same timer handles the countdown and individual pulses.
  The timer grid is not a measurement of physical accuracy or jitter.

  A powered board continues after USB loss/app crash until x is received,
  a finite session expires, reset, or power removal. No USB-loss watchdog.
  Once setup() runs, reset returns both pins to LOW and begins a NEW countdown
  followed by a NEW full session. It does not resume an interrupted session.
  Bootloader/reset intervals are outside this sketch's control; hardware
  gating is needed if LOW must be guaranteed throughout those intervals.
  Serial Stop is not a hardware emergency stop.
*/
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#if !defined(ARDUINO_TEENSY41)
  #error "This two-output firmware is for Teensy 4.1. Select that board."
#endif
#include <IntervalTimer.h>

// Catch wiring-setting mistakes at compile time, before an upload.
// Limit choices to the 42 digital pins accessible along the board's edges.
// int (not uint8_t) keeps negative/oversized pin edits from wrapping silently.
static_assert(LIGHT_OUTPUT_PIN >= 0 && LIGHT_OUTPUT_PIN <= 41,
              "LIGHT_OUTPUT_PIN must be a Teensy 4.1 digital pin from 0 to 41.");
static_assert(SOUND_OUTPUT_PIN >= 0 && SOUND_OUTPUT_PIN <= 41,
              "SOUND_OUTPUT_PIN must be a Teensy 4.1 digital pin from 0 to 41.");
static_assert(LIGHT_OUTPUT_PIN != SOUND_OUTPUT_PIN,
              "Choose different LIGHT_OUTPUT_PIN and SOUND_OUTPUT_PIN values.");

// Every edge lands on this 500 us grid. Both supplied presets fit exactly.
constexpr uint32_t TICK_US = 500UL;
constexpr uint32_t PERIOD_TICKS = PERIOD_US / TICK_US;
constexpr uint32_t LIGHT_HIGH_TICKS = LIGHT_HIGH_US / TICK_US;
constexpr uint32_t SOUND_HIGH_TICKS = SOUND_HIGH_US / TICK_US;
constexpr uint32_t STARTUP_DELAY_TICKS = STARTUP_DELAY_SECONDS * (1000000UL / TICK_US);
constexpr uint32_t SESSION_TICKS = SESSION_SECONDS == 0 ? 1UL :
                                 SESSION_SECONDS * (1000000UL / TICK_US);
static_assert(PERIOD_US >= 1000 && PERIOD_US % TICK_US == 0,
              "Period must be a 500 us multiple, at least 1000 us.");
static_assert(LIGHT_HIGH_US >= TICK_US && LIGHT_HIGH_US < PERIOD_US && LIGHT_HIGH_US % TICK_US == 0,
              "LIGHT_HIGH_US must be a 500 us multiple below the period.");
static_assert(SOUND_HIGH_US >= TICK_US && SOUND_HIGH_US < PERIOD_US && SOUND_HIGH_US % TICK_US == 0,
              "SOUND_HIGH_US must be a 500 us multiple below the period.");
static_assert(SESSION_SECONDS <= 2147483UL, "Session exceeds counter capacity.");
static_assert(STARTUP_DELAY_SECONDS <= 2147483UL, "Startup delay exceeds counter capacity.");

// volatile marks values shared with the interrupt. Short interrupt-disabled
// sections keep commands and status snapshots consistent with the timer.
volatile bool running = false;
volatile bool waiting = false;
volatile bool lightHigh = false;
volatile bool soundHigh = false;
volatile bool firstOnset = true;
volatile uint32_t phaseTick = 0;
volatile uint32_t sessionTick = 0;
volatile uint32_t startupTick = 0;
volatile uint8_t pendingOnsets = 0;
bool timerReady = false;
bool statusRequested = false;
char statusBuffer[384];
size_t statusLength = 0, statusOffset = 0;
IntervalTimer pulseTimer;

// Each pin has its OWN HIGH duration, with a shared cycle start. Call only
// from the timer interrupt, or with interrupts disabled. At phase zero both
// writes occur in this same interrupt, one after the other. Exact electrical
// simultaneity is not guaranteed; physical light/sound delays need measurement.
inline void setOutputs(bool light, bool sound) {
  if (light != lightHigh) {
    digitalWriteFast(LIGHT_OUTPUT_PIN, light ? HIGH : LOW);
    lightHigh = light;
  }
  if (sound != soundHigh) {
    digitalWriteFast(SOUND_OUTPUT_PIN, sound ? HIGH : LOW);
    soundHigh = sound;
  }
}

// Short interrupt: no serial traffic, delays, allocation, or catch-up loops.
// One phase counter drives both pins; separate clocks cannot drift apart.
// Phase wraps each cycle without depending on micros() rollover.
void pulseTick() {
  if (waiting) {
    // BOTH pins stay LOW for the entire countdown. Once the requested
    // number of 500 us ticks has elapsed, start on the following tick.
    // The extra tick avoids shortening the wait if arming occurs between
    // timer ticks. Nominal wait: 30 seconds plus up to one 500 us tick.
    if (startupTick < STARTUP_DELAY_TICKS) {
      ++startupTick;
      return;
    }
    waiting = false;
    running = true;
  }
  if (!running) return;
  if (SESSION_SECONDS != 0 && sessionTick >= SESSION_TICKS) {
    running = false;
    setOutputs(false, false);
    return;
  }
  // 40 Hz preset: both rise at phase zero; sound falls at 1 ms, light at
  // 12.5 ms. Both are LOW before the next shared onset at 25 ms.
  setOutputs(phaseTick < LIGHT_HIGH_TICKS, phaseTick < SOUND_HIGH_TICKS);
  if (firstOnset) {
    firstOnset = false;
    pendingOnsets = 1;
  }
  if (++phaseTick >= PERIOD_TICKS) phaseTick = 0;
  if (SESSION_SECONDS != 0) ++sessionTick;
}

bool initializeTimer() {
  // IntervalTimer uses one PIT timer channel for both signals. Other code
  // can consume timer channels or delay this interrupt. Priority 64 is
  // retained from v2.0.0 (smaller numbers mean higher interrupt priority).
  // Do not use other libraries/peripherals that drive either chosen pin.
  const bool ok = pulseTimer.begin(pulseTick, TICK_US);
  if (ok) pulseTimer.priority(64);
  return ok;
}

void armSession() {
  if (!timerReady) return;
  noInterrupts();
  if (!running && !waiting) {
    setOutputs(false, false);
    phaseTick = 0; sessionTick = 0;
    startupTick = 0;
    firstOnset = true; pendingOnsets = 0;
    waiting = true; // Countdown now; pulse time/session time have not begun.
  }
  interrupts();
}

void stopOutputs() {
  noInterrupts();
  running = false; waiting = false; pendingOnsets = 0;
  setOutputs(false, false); // Both LOW when x is processed; may shorten a pulse.
  interrupts();
}

// This describes software state, not measured light or sound output.
// PIN and HIGH_US remain aliases of LIGHT_PIN and LIGHT_HIGH_US respectively.
// WAITING means both pins are LOW during the power-on/restart countdown.
// Formatting/transmitting happens in loop(), never inside the timer interrupt.
void prepareStatus() {
  noInterrupts();
  const bool isRunning = running;
  const bool isWaiting = waiting;
  interrupts();
  snprintf(statusBuffer, sizeof(statusBuffer),
    "LLP=2 FW=2.3.0 BOARD=TEENSY41 STATE=%s PIN=%d LIGHT_PIN=%d SOUND_PIN=%d PERIOD_US=%lu HIGH_US=%lu LIGHT_HIGH_US=%lu SOUND_HIGH_US=%lu STARTUP_DELAY_SECONDS=%lu SESSION_SECONDS=%lu\r\n",
    !timerReady ? "TIMER_ERROR" : (isRunning ? "RUNNING" : (isWaiting ? "WAITING" : "STOPPED")),
    LIGHT_OUTPUT_PIN, LIGHT_OUTPUT_PIN, SOUND_OUTPUT_PIN,
    (unsigned long)PERIOD_US, (unsigned long)LIGHT_HIGH_US,
    (unsigned long)LIGHT_HIGH_US, (unsigned long)SOUND_HIGH_US,
    (unsigned long)STARTUP_DELAY_SECONDS, (unsigned long)SESSION_SECONDS);
  statusLength = strlen(statusBuffer); statusOffset = 0;
  statusRequested = false;
}

void setup() {
  // Load LOW before enabling either output driver. No serial connection is
  // required. Both pins become LOW here and stay LOW throughout the wait.
  digitalWrite(LIGHT_OUTPUT_PIN, LOW);
  digitalWrite(SOUND_OUTPUT_PIN, LOW);
  pinMode(LIGHT_OUTPUT_PIN, OUTPUT);
  pinMode(SOUND_OUTPUT_PIN, OUTPUT);
  running = false; waiting = false; lightHigh = false; soundHigh = false; pendingOnsets = 0;
  phaseTick = 0; sessionTick = 0; firstOnset = true;
  startupTick = 0;
  statusLength = statusOffset = 0; statusRequested = false;
  // Teensy's core initializes native USB before setup(). Serial.begin() is
  // optional and can wait for a host. Omit it (and any while(!Serial) wait)
  // so the countdown has no dependency on a computer or Serial Monitor.
  timerReady = initializeTimer(); // Failure leaves both LOW and rejects Start.
  if (timerReady) armSession();   // Automatic on EVERY power-on/reset/upload.
}

void loop() {
  // Single-character commands, case-insensitive; line endings are ignored.
  // No computer is required. Opening USB does not restart an active session
  // or countdown. s after Stop/completion arms a fresh countdown and session.
  for (uint8_t i = 0; i < 32 && Serial.available() > 0; ++i) {
    const char command = Serial.read();
    if (command == 's' || command == 'S') { armSession(); statusRequested = true; }
    else if (command == 'x' || command == 'X') { stopOutputs(); statusRequested = true; }
    else if (command == '?') statusRequested = true;
  }
  if (statusOffset == statusLength && statusRequested) prepareStatus();
  if (Serial && statusOffset < statusLength) {
    // Send only what fits: a full host buffer must not delay Stop handling.
    const int freeBytes = Serial.availableForWrite();
    if (freeBytes > 0) {
      const size_t remain = statusLength - statusOffset;
      const size_t count = remain < (size_t)freeBytes ? remain : (size_t)freeBytes;
      statusOffset += Serial.write((const uint8_t*)statusBuffer + statusOffset, count);
    }
  }
  noInterrupts();
  const uint8_t events = pendingOnsets; pendingOnsets = 0;
  interrupts();
  // One best-effort marker at session onset, not one marker per pulse.
  // Drop it if USB is busy. This is not a precise timestamp of either pin.
  if (events && Serial && statusOffset == statusLength && Serial.availableForWrite() >= 3)
    Serial.println('1');
}
#endif
