#include "speaker.h"

static uint32_t nextUs = 0;

// Wait until the next chunk of audio is due, then schedule the one after it.
static void pace(uint32_t periodUs) {
  while ((int32_t)(micros() - nextUs) < 0) {
  }
  // If we fell far behind, start over instead of rushing to catch up.
  if (micros() - nextUs > 20000) nextUs = micros();
  nextUs += periodUs;
}

#if SPEAKER_OUTPUT == SPEAKER_LAPTOP

void speakerBegin() {
  Serial.begin(115200);  // USB serial ignores the baud rate
}

void speakerWrite(const int16_t *samples) {
  pace(SPEAKER_BLOCK * 1000000UL / SPEAKER_RATE);
  if (Serial) {  // only send while the laptop is listening
    Serial.write((const uint8_t *)samples, SPEAKER_BLOCK * sizeof(int16_t));
  }
}

#elif SPEAKER_OUTPUT == SPEAKER_MCP4725

#include <Adafruit_MCP4725.h>
#include <Wire.h>

static Adafruit_MCP4725 dac;

#ifdef DAC_USE_LIBRARY  // build flag: the original, simpler way (too slow for 8 kHz, sounds scratchy)

void speakerBegin() {
  dac.begin(0x62);  // default address; some breakouts differ
  Wire.setClock(400000);
}

void speakerWrite(const int16_t *samples) {
  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    pace(1000000UL / SPEAKER_RATE);
    // Signed 16-bit to the DAC's unsigned 12-bit range.
    dac.setVoltage((uint16_t)(samples[i] + 32768) >> 4, false, 400000);
  }
}

#else  // default: drive the chip's I2C hardware directly (fast, steady 8 kHz)

// Why: through the Wire library one DAC write takes ~190 us (measured), but 8 kHz audio allows only 125 us per
// sample. Most of that time is library overhead and waiting. Here the chip's own I2C hardware block ("TWIM0",
// the one Wire uses for A4/A5) is told directly "send these 2 bytes", which takes the CPU about a microsecond.
//
// How it works:
//   - speakerWrite() puts samples into a waiting line (a ring buffer). If the line is full, it waits:
//     that is what keeps the main loop running at the speed of the audio.
//   - A hardware timer (TIMER4) interrupts the program every 125 us, exactly. Its handler takes the next sample
//     from the line and starts sending it to the DAC. The bytes then go out on their own (~68 us on the wires).
//   - If the line is ever empty (the loop fell behind), the DAC simply keeps its last value: a tiny glitch,
//     not a crash. The counters below record how often that happens (print them with -DSPEAKER_DEBUG).
// The library is still used once at startup to find the DAC and set up the pins.

static const uint32_t DAC_ADDR = 0x62;
static const uint16_t RING_SIZE = 256;  // 32 ms of audio; must be a power of two
static volatile uint8_t ring[RING_SIZE][2];
static volatile uint16_t ringHead = 0;  // next free slot (written by speakerWrite)
static volatile uint16_t ringTail = 0;  // next sample to send (written by the timer handler)
static uint8_t txBytes[2];              // the 2 bytes being sent right now (read by the hardware)
static volatile bool sending = false;
static volatile uint32_t underruns = 0;  // ticks with no sample ready (loop too slow)
static volatile uint32_t busyTicks = 0;  // ticks where the previous send had not finished
static volatile uint32_t busErrors = 0;  // the DAC did not answer

// Runs every 125 us, in between whatever the main program is doing.
static void onSampleTick() {
  NRF_TIMER4->EVENTS_COMPARE[0] = 0;
  (void)NRF_TIMER4->EVENTS_COMPARE[0];  // make sure the clear has happened before returning
  NRF_TWIM_Type *twim = NRF_TWIM0;

  if (twim->EVENTS_ERROR) {  // no answer from the DAC: stop this transfer, try again next tick
    twim->EVENTS_ERROR = 0;
    twim->ERRORSRC = twim->ERRORSRC;
    twim->TASKS_STOP = 1;
    busErrors++;
    return;
  }
  if (sending && !twim->EVENTS_STOPPED) {  // previous 2 bytes still on the wires
    busyTicks++;
    return;
  }
  twim->EVENTS_STOPPED = 0;
  twim->EVENTS_LASTTX = 0;

  if (ringTail != ringHead) {
    txBytes[0] = ring[ringTail][0];
    txBytes[1] = ring[ringTail][1];
    ringTail = (ringTail + 1) & (RING_SIZE - 1);
  } else {
    underruns++;  // nothing new: send the last value again
  }
  twim->TXD.PTR = (uint32_t)txBytes;
  twim->TXD.MAXCNT = 2;
  twim->TASKS_STARTTX = 1;
  sending = true;
}

void speakerBegin() {
  // 1. Let the library find the DAC and set up the A4/A5 pins, then park the output in the middle (silence).
  dac.begin(DAC_ADDR);
  Wire.setClock(400000);
  dac.setVoltage(2048, false);

  // 2. Take over the I2C hardware block the library used (block 0, measured 12/10) in its faster "TWIM" mode.
  //    The pin settings (SCL = P0.02 = A5, SDA = P0.31 = A4) stay as the library left them.
  NRF_TWIM_Type *twim = NRF_TWIM0;
  twim->ENABLE = 0;
  twim->INTENCLR = 0xFFFFFFFF;
  twim->FREQUENCY = TWIM_FREQUENCY_FREQUENCY_K400;
  twim->ADDRESS = DAC_ADDR;
  twim->SHORTS = TWIM_SHORTS_LASTTX_STOP_Msk;  // after the last byte, finish the message by itself
  twim->EVENTS_STOPPED = 0;
  twim->EVENTS_ERROR = 0;
  twim->ENABLE = TWIM_ENABLE_ENABLE_Enabled;

  // Each sample uses the DAC's 2-byte "fast mode" command: 0000 + top 4 bits, then the low 8 bits.
  txBytes[0] = (2048 >> 8) & 0x0F;
  txBytes[1] = 2048 & 0xFF;

  // 3. Timer 4 (unused by the Arduino core, checked 12/10): 1 MHz count, event every 125 us.
  NRF_TIMER4->TASKS_STOP = 1;
  NRF_TIMER4->TASKS_CLEAR = 1;
  NRF_TIMER4->MODE = TIMER_MODE_MODE_Timer;
  NRF_TIMER4->BITMODE = TIMER_BITMODE_BITMODE_32Bit;
  NRF_TIMER4->PRESCALER = 4;  // 16 MHz / 2^4 = 1 MHz, so one count = 1 us
  NRF_TIMER4->CC[0] = 1000000UL / SPEAKER_RATE;
  NRF_TIMER4->SHORTS = TIMER_SHORTS_COMPARE0_CLEAR_Msk;
  NRF_TIMER4->INTENSET = TIMER_INTENSET_COMPARE0_Msk;
  NVIC_SetVector(TIMER4_IRQn, (uint32_t)&onSampleTick);
  NVIC_SetPriority(TIMER4_IRQn, 2);
  NVIC_EnableIRQ(TIMER4_IRQn);
  // The timer is started by the first speakerWrite(), so the rest of startup (e.g. the gyro, ~1 s) is not
  // counted as missing samples.
}

void speakerWrite(const int16_t *samples) {
  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    uint16_t value = (uint16_t)(samples[i] + 32768) >> 4;  // signed 16-bit -> 0..4095
    uint16_t next = (ringHead + 1) & (RING_SIZE - 1);
    while (next == ringTail) {
    }  // line full: wait for the timer to play a sample (this paces the whole loop)
    ring[ringHead][0] = (value >> 8) & 0x0F;
    ring[ringHead][1] = value & 0xFF;
    ringHead = next;
  }
  static bool started = false;
  if (!started) {  // first block is ready: start the 125 us clock
    started = true;
    NRF_TIMER4->TASKS_START = 1;
  }
#ifdef SPEAKER_DEBUG
  static uint32_t lastReport = 0;
  if (Serial && millis() - lastReport > 5000) {
    lastReport = millis();
    Serial.print("[speaker] underruns ");
    Serial.print(underruns);
    Serial.print(", busy ticks ");
    Serial.print(busyTicks);
    Serial.print(", bus errors ");
    Serial.println(busErrors);
  }
#endif
}

#endif  // DAC_USE_LIBRARY

#elif SPEAKER_OUTPUT == SPEAKER_NONE

void speakerBegin() {
  Serial.begin(115200);
}

void speakerWrite(const int16_t *) {
  pace(SPEAKER_BLOCK * 1000000UL / SPEAKER_RATE);  // keep the same timing
}

#else
#error "Unknown SPEAKER_OUTPUT"
#endif
