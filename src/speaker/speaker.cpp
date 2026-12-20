#include "speaker.h"

static uint32_t nextUs = 0;

// Wait until the next chunk of audio is due, then schedule the one after it.
static void pace(uint32_t periodUs) {
  while ((int32_t)(micros() - nextUs) < 0) {
  }
  // Far behind? Start over instead of rushing to catch up.
  if (micros() - nextUs > 20000) nextUs = micros();
  nextUs += periodUs;
}

#if SPEAKER_OUTPUT == SPEAKER_LAPTOP  // testing only

void speakerBegin() {
  Serial.begin(115200);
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

#ifdef DAC_USE_LIBRARY  // old version, no longer used: too slow for 8 kHz, so it sounds scratchy

void speakerBegin() {
  dac.begin(0x62);
  Wire.setClock(400000);
}

void speakerWrite(const int16_t *samples) {
  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    pace(1000000UL / SPEAKER_RATE);
    dac.setVoltage((uint16_t)(samples[i] + 32768) >> 4, false, 400000);
  }
}

#else  // the wand

// At 8 kHz there are 125 us per sample, but one DAC write through the Arduino library takes ~190 us. So the chip's
// I2C hardware (TWIM0, pins A4/A5) is driven directly:
//   - speakerWrite() puts samples into a ring buffer, and waits when it is full.
//   - A timer interrupt takes one sample out every 125 us and starts sending it; the hardware does the rest.
//   - If the buffer runs empty, the DAC keeps its last value.

static const uint32_t DAC_ADDR = 0x62;
static const uint16_t RING_SIZE = 256;  // 32 ms of audio; must be a power of two
static volatile uint8_t ring[RING_SIZE][2];
static volatile uint16_t ringHead = 0;  // next free slot
static volatile uint16_t ringTail = 0;  // next sample to send
static uint8_t txBytes[2];              // being sent right now
static volatile bool sending = false;
static volatile uint32_t underruns = 0;  // ticks with no sample ready (loop too slow)
static volatile uint32_t busyTicks = 0;  // ticks where the previous send had not finished
static volatile uint32_t busErrors = 0;  // the DAC did not answer

// Timer interrupt, every 125 us.
static void onSampleTick() {
  NRF_TIMER4->EVENTS_COMPARE[0] = 0;
  (void)NRF_TIMER4->EVENTS_COMPARE[0];  // read back, so the clear has happened before returning
  NRF_TWIM_Type *twim = NRF_TWIM0;

  if (twim->EVENTS_ERROR) {  // no answer from the DAC: stop this transfer, try again next tick
    twim->EVENTS_ERROR = 0;
    twim->ERRORSRC = twim->ERRORSRC;
    twim->TASKS_STOP = 1;
    busErrors++;
    return;
  }
  if (sending && !twim->EVENTS_STOPPED) {  // still sending the previous sample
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
    underruns++;  // nothing new: repeat the last value
  }
  twim->TXD.PTR = (uint32_t)txBytes;
  twim->TXD.MAXCNT = 2;
  twim->TASKS_STARTTX = 1;
  sending = true;
}

void speakerBegin() {
  // The library finds the DAC and sets up pins A4/A5. 2048 = middle = silence.
  dac.begin(DAC_ADDR);
  Wire.setClock(400000);
  dac.setVoltage(2048, false);

  // Then take over the same I2C block (keeping its pin settings) in the faster TWIM mode.
  NRF_TWIM_Type *twim = NRF_TWIM0;
  twim->ENABLE = 0;
  twim->INTENCLR = 0xFFFFFFFF;
  twim->FREQUENCY = TWIM_FREQUENCY_FREQUENCY_K400;
  twim->ADDRESS = DAC_ADDR;
  twim->SHORTS = TWIM_SHORTS_LASTTX_STOP_Msk;  // stop by itself after the last byte
  twim->EVENTS_STOPPED = 0;
  twim->EVENTS_ERROR = 0;
  twim->ENABLE = TWIM_ENABLE_ENABLE_Enabled;

  // The DAC's 2-byte "fast mode" command: 0000 + top 4 bits, then the low 8 bits.
  txBytes[0] = (2048 >> 8) & 0x0F;
  txBytes[1] = 2048 & 0xFF;

  // Timer 4 (unused by the Arduino core): an interrupt every 125 us.
  NRF_TIMER4->TASKS_STOP = 1;
  NRF_TIMER4->TASKS_CLEAR = 1;
  NRF_TIMER4->MODE = TIMER_MODE_MODE_Timer;
  NRF_TIMER4->BITMODE = TIMER_BITMODE_BITMODE_32Bit;
  NRF_TIMER4->PRESCALER = 4;  // 16 MHz / 2^4: one count = 1 us
  NRF_TIMER4->CC[0] = 1000000UL / SPEAKER_RATE;
  NRF_TIMER4->SHORTS = TIMER_SHORTS_COMPARE0_CLEAR_Msk;
  NRF_TIMER4->INTENSET = TIMER_INTENSET_COMPARE0_Msk;
  NVIC_SetVector(TIMER4_IRQn, (uint32_t)&onSampleTick);
  NVIC_SetPriority(TIMER4_IRQn, 2);
  NVIC_EnableIRQ(TIMER4_IRQn);
  // The first speakerWrite() starts the timer.
}

void speakerWrite(const int16_t *samples) {
  for (size_t i = 0; i < SPEAKER_BLOCK; i++) {
    uint16_t value = (uint16_t)(samples[i] + 32768) >> 4;  // signed 16-bit -> 0..4095
    uint16_t next = (ringHead + 1) & (RING_SIZE - 1);
    while (next == ringTail) {
    }  // full: wait for the timer to play a sample. This paces the whole loop.
    ring[ringHead][0] = (value >> 8) & 0x0F;
    ring[ringHead][1] = value & 0xFF;
    ringHead = next;
  }
  static bool started = false;
  if (!started) {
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

#elif SPEAKER_OUTPUT == SPEAKER_NONE  // testing only

void speakerBegin() {
  Serial.begin(115200);
}

void speakerWrite(const int16_t *) {
  pace(SPEAKER_BLOCK * 1000000UL / SPEAKER_RATE);
}

#else
#error "Unknown SPEAKER_OUTPUT"
#endif
