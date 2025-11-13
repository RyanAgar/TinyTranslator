#define TINYSCREEN_NO_DMA
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

// ===== HARDWARE CONFIG =====
#define AUDIO_PIN       A0
#define AMP_SCALE       0.60f
#define SAMPLE_RATE     16000   // matches Flask output

// Optional: disable Wi-Fi & BLE noise during playback
#define WIFI_CS_PIN     8
#define BLE_RESET_PIN   6
#define BLE_WAKE_PIN    7

// ===== GLOBALS =====
volatile bool playing = false;
uint8_t *audioPtr = NULL;     // RAM buffer pointer
size_t audioLen = 0;          // RAM buffer length
size_t audioPos = 0;          // current reading position

// ===== HELPERS =====
void disableWireless() {
  pinMode(WIFI_CS_PIN, OUTPUT);
  digitalWrite(WIFI_CS_PIN, HIGH);
  pinMode(BLE_RESET_PIN, OUTPUT);
  digitalWrite(BLE_RESET_PIN, LOW);
  pinMode(BLE_WAKE_PIN, OUTPUT);
  digitalWrite(BLE_WAKE_PIN, LOW);
  delay(30);
}

void enableWireless() {
  digitalWrite(BLE_RESET_PIN, HIGH);
  digitalWrite(BLE_WAKE_PIN, HIGH);
  delay(30);
}

// ===== TIMER ISR =====
// Called at SAMPLE_RATE (16 kHz)
void TC3_Handler() {
  TC3->COUNT16.INTFLAG.bit.MC0 = 1;  // clear interrupt flag

  if (!playing || audioPos >= audioLen) {
    DAC->DATA.reg = 512;  // idle mid-value
    return;
  }

  static const float mid = 512.0f;
  static const float scale = 32767.0f / (AMP_SCALE * 1024.0f);

  int16_t s = (int16_t)(audioPtr[audioPos] | (audioPtr[audioPos + 1] << 8));
  audioPos += 2;

  int val = (int)(mid + (s / scale));
  if (val < 0) val = 0;
  else if (val > 1023) val = 1023;

  DAC->DATA.reg = val;
}

// ===== TIMER SETUP =====
void setupTC3Timer(uint32_t sampleRate) {
  GCLK->CLKCTRL.reg = GCLK_CLKCTRL_CLKEN |
                      GCLK_CLKCTRL_GEN_GCLK0 |
                      GCLK_CLKCTRL_ID_TCC2_TC3;
  while (GCLK->STATUS.bit.SYNCBUSY);

  TC3->COUNT16.CTRLA.reg &= ~TC_CTRLA_ENABLE;
  while (TC3->COUNT16.STATUS.bit.SYNCBUSY);

  TC3->COUNT16.CTRLA.reg =
    TC_CTRLA_MODE_COUNT16 |
    TC_CTRLA_WAVEGEN_MFRQ |
    TC_CTRLA_PRESCALER_DIV1;

  uint32_t compare = (48000000UL / sampleRate) - 1;
  TC3->COUNT16.CC[0].reg = (uint16_t)compare;
  while (TC3->COUNT16.STATUS.bit.SYNCBUSY);

  NVIC_EnableIRQ(TC3_IRQn);
  TC3->COUNT16.INTENSET.bit.MC0 = 1;
  TC3->COUNT16.CTRLA.reg |= TC_CTRLA_ENABLE;
  while (TC3->COUNT16.STATUS.bit.SYNCBUSY);
}

void stopTC3Timer() {
  TC3->COUNT16.CTRLA.reg &= ~TC_CTRLA_ENABLE;
  while (TC3->COUNT16.STATUS.bit.SYNCBUSY);
  NVIC_DisableIRQ(TC3_IRQn);
}

// ===== WAV PARSER =====
bool parseWavHeaderFromBuffer(uint8_t *buf, size_t len, size_t &pcmOffset) {
  if (len < 44) return false;

  // Check RIFF/WAVE
  if (buf[0] != 'R' || buf[1] != 'I' || buf[2] != 'F' || buf[3] != 'F')
    return false;
  if (buf[8] != 'W' || buf[9] != 'A' || buf[10] != 'V' || buf[11] != 'E')
    return false;

  // Find "data" chunk
  for (size_t i = 12; i < len - 8; i++) {
    if (buf[i] == 'd' && buf[i+1] == 'a' && buf[i+2] == 't' && buf[i+3] == 'a') {
      pcmOffset = i + 8;
      return true;
    }
  }
  return false;
}

// ===== PLAY PCM PCM BUFFER (FROM RAM) =====
bool playAudio(uint8_t *buffer, size_t len) {
  if (!buffer || len < 44) return false;

  size_t pcmIndex = 0;
  if (!parseWavHeaderFromBuffer(buffer, len, pcmIndex)) {
    SerialUSB.println("❌ Bad WAV header");
    return false;
  }

  audioPtr = buffer + pcmIndex;
  audioLen = len - pcmIndex;
  audioPos = 0;

  disableWireless();
  analogWriteResolution(10);

  playing = true;
  setupTC3Timer(SAMPLE_RATE);

  // Play until finished
  while (playing && audioPos < audioLen) {
    delayMicroseconds(50);
  }

  playing = false;
  stopTC3Timer();
  analogWrite(AUDIO_PIN, 512);
  enableWireless();

  return true;
}
