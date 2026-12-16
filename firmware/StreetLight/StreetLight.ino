/*
 * Smart Automatic Street Light - final firmware
 * Target : Arduino Uno compatible (Keyestudio PLUS, ATmega328P @ 16 MHz)
 * IDE    : Arduino IDE, board "Arduino Uno"
 *
 * LIGHT RULE: the LED is ON only when it is DARK and MOTION is detected.
 *             It stays on 30 s after the last motion, and goes off at once
 *             when it gets bright. Safe state = LED OFF (start-up, warm-up).
 *
 * Bare-metal parts (see docs/03_firmware_registers.md):
 *   - ADC    : ADMUX, ADCSRA, DIDR0  (single conversion, ADC off between reads)
 *   - GPIO   : DDRB/PORTB (LED on PB0 = D8), DDRD/PIND (PIR on PD2 = D2)
 *   - Timer1 : CTC mode, 10 Hz tick interrupt (TCCR1A/B, OCR1A, TIMSK1)
 *   - PCINT  : pin-change interrupt on D2 wakes the CPU on motion (PCICR, PCMSK2)
 *   - Sleep  : idle sleep between interrupts (SMCR + SLEEP instruction)
 *   - Power  : unused peripherals switched off (PRR, ACSR, DIDR0)
 *   Note: Timer0 is stopped to save power, so millis()/delay() are NOT used.
 *
 * Serial 9600 8N1 (USB). Every line from the board:
 *   D,...*CS   data line, once per second (format in docs/06_communication.md)
 *   N,...*CS   noise-test sample (command n)
 *   E,id*CS    echo reply (command e<id>, used to measure latency)
 *   [hh:mm:ss] text event
 *   CS = XOR of all characters from the first letter up to (not including) '*',
 *        as two hex digits.
 *
 * Commands (end with newline):
 *   s  summary      r  reset counters     n  noise test (300 raw samples @ 10 Hz)
 *   p<c/kWh>        w<W> lamp power       z0 / z1  sleep off / on
 *   e<id> echo      h  help
 *
 * Wiring: LDR 5V->A0, 10k A0->GND | LED: D8 -> 330R -> LED -> GND
 *         PIR HC-SR501: VCC 5V, GND GND, OUT D2
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>      // sleep_cpu() = the SLEEP instruction only
#include <stdlib.h>

// ---------------- Configuration ----------------
#define USE_PIR          1      // 1 = DARK AND MOTION, 0 = test mode (LDR only)
#define LDR_ADC_CHANNEL  0      // 0 = A0

const uint16_t DARK_THRESHOLD   = 850;   // filtered ADC below -> DARK
const uint16_t BRIGHT_THRESHOLD = 900;   // filtered ADC above -> BRIGHT
const uint8_t  FILTER_SIZE      = 8;     // moving-average window (samples)
const uint8_t  TICK_HZ          = 10;    // Timer1 interrupt rate
const uint16_t HOLD_TICKS       = 30 * TICK_HZ;   // 30 s hold after motion
const uint16_t PIR_WARMUP_S     = 60;    // HC-SR501 settling time
const uint16_t NOISE_SAMPLES    = 300;   // noise test length

float pricePerKWh = 12.0f;   // c/kWh  (command p)
float lampPowerW  = 100.0f;  // W      (command w; breadboard LED ~0.045 W)

// ---------------- State machine ----------------
enum State : uint8_t { ST_WARMUP, ST_OFF_BRIGHT, ST_DARK_WAIT, ST_ON, ST_HOLD };
const char *const STATE_NAME[] = { "WARMUP", "OFF_BRIGHT", "DARK_WAIT", "ON", "HOLD" };
State state = ST_WARMUP;
uint16_t holdTicks = 0;

// ---------------- Interrupt flags (keep ISRs short) ----------------
volatile uint8_t tickFlag = 0;
volatile uint8_t pirFlag  = 0;

ISR(TIMER1_COMPA_vect) { tickFlag = 1; }   // 10 Hz time base
ISR(PCINT2_vect)       { pirFlag  = 1; }   // PIR output changed (D2)

// ---------------- Data ----------------
uint16_t samples[FILTER_SIZE];
uint8_t  sampleIdx = 0;
uint32_t sampleSum = 0;
uint16_t raw = 0, filtered = 0;
bool     isDark = false, ledOn = false, pirWas = false;
bool     sleepEnabled = true;

uint8_t  subTick = 0;
uint32_t uptimeS = 0, sessionOnS = 0, totalOnS = 0, seq = 0;
uint16_t switchOns = 0;
float    energyWh = 0, costC = 0, darkEnergyWh = 0, darkCostC = 0;

uint16_t noiseLeft = 0, noiseIdx = 0;      // noise test
uint16_t nBuf[FILTER_SIZE]; uint8_t nIdx = 0; uint32_t nSum = 0;

char    cmdBuf[24];
uint8_t cmdLen = 0;

// =====================================================================
// Register-level drivers
// =====================================================================
void adcInit() {
  ADMUX  = (1 << REFS0) | (LDR_ADC_CHANNEL & 0x0F);  // AVcc reference, channel
  DIDR0  = 0x3F;                                     // digital buffers off A0..A5
  ADCSRA = 0;                                        // ADC off until needed
}

uint16_t adcRead() {
  ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); // on, clk/128 = 125 kHz
  ADCSRA |= (1 << ADSC);                             // start one conversion
  while (ADCSRA & (1 << ADSC)) { }                   // ~200 us (25 ADC clocks: first conversion after enabling)
  uint16_t v = ADC;
  ADCSRA = 0;                                        // ADC off again (saves power)
  return v;
}

void gpioInit() {
  DDRB  |=  (1 << PB0);   PORTB &= ~(1 << PB0);      // D8 output, LED off (safe state)
  DDRD  &= ~(1 << PD2);   PORTD &= ~(1 << PD2);      // D2 input, no pull-up (PIR drives it)
}
inline void ledSet(bool on) { if (on) PORTB |= (1 << PB0); else PORTB &= ~(1 << PB0); }
inline bool pirHigh() { return USE_PIR ? (PIND & (1 << PD2)) != 0 : true; }

void timer1Init() {
  TCCR1A = 0;
  TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10); // CTC mode, prescaler 64 -> 250 kHz
  OCR1A  = 24999;                                    // 250000 / 25000 = 10 Hz
  TCNT1  = 0;
  TIMSK1 = (1 << OCIE1A);                            // compare-match A interrupt
}

void pirInterruptInit() {
  PCICR  |= (1 << PCIE2);                            // enable pin-change group 2 (PD0..PD7)
  PCMSK2 |= (1 << PCINT18);                          // only PD2 (D2)
}

void powerInit() {
  TIMSK0 = 0;                                        // stop Arduino's 1 kHz millis interrupt
  ACSR  |= (1 << ACD);                               // analog comparator off
  PRR    = (1 << PRTWI) | (1 << PRTIM2) | (1 << PRTIM0) | (1 << PRSPI); // clocks off: I2C, T2, T0, SPI
}

// Idle sleep until the next interrupt (Timer1, PIR pin change or UART byte)
void sleepUntilInterrupt() {
  if (!sleepEnabled) return;
  cli();
  if (tickFlag || pirFlag || Serial.available()) { sei(); return; }
  SMCR = (1 << SE);                                  // SM2..0 = 000 -> idle mode, enable
  sei();                                             // the next instruction always runs
  sleep_cpu();                                       // SLEEP: wakes on any interrupt
  SMCR = 0;                                          // sleep disabled again
}

// =====================================================================
// Filter: y[n] = (x[n] + ... + x[n-7]) / 8
// =====================================================================
void filterInit(uint16_t first) {
  for (uint8_t i = 0; i < FILTER_SIZE; i++) samples[i] = first;
  sampleSum = (uint32_t)first * FILTER_SIZE;
}
uint16_t filterUpdate(uint16_t x) {
  sampleSum -= samples[sampleIdx];
  samples[sampleIdx] = x;
  sampleSum += x;
  sampleIdx = (sampleIdx + 1) % FILTER_SIZE;
  return (uint16_t)(sampleSum / FILTER_SIZE);
}

// =====================================================================
// Output: lines with sequence number and XOR checksum
// =====================================================================
char    line[176];
uint8_t lineLen = 0;

void lbStart(char c)        { lineLen = 0; line[lineLen++] = c; }
void lbChar(char c)         { if (lineLen < sizeof(line) - 1) line[lineLen++] = c; }
void lbStr(const char *s)   { while (*s) lbChar(*s++); }
void lbU(uint32_t v)        { char b[11]; ultoa(v, b, 10); lbChar(','); lbStr(b); }
void lbF(float v, uint8_t d){ char b[16]; dtostrf(v, 1, d, b); lbChar(','); lbStr(b); }
void lbSend() {
  uint8_t cs = 0;
  for (uint8_t i = 0; i < lineLen; i++) cs ^= (uint8_t)line[i];
  const char hex[] = "0123456789ABCDEF";
  Serial.write((const uint8_t *)line, lineLen);
  Serial.write('*'); Serial.write(hex[cs >> 4]); Serial.write(hex[cs & 0x0F]);
  Serial.write('\n');
}

void sendDataLine() {
  lbStart('D');
  lbU(seq++);
  lbU(state); lbU(ledOn); lbU(raw); lbU(filtered); lbU(isDark); lbU(pirHigh());
  lbU(sessionOnS); lbU(totalOnS); lbU(switchOns); lbU(uptimeS);
  lbF(energyWh, 5); lbF(costC, 6); lbF(darkEnergyWh, 5); lbF(darkCostC, 6);
  lbF(pricePerKWh, 3); lbF(lampPowerW, 3); lbU(sleepEnabled);
  lbSend();
}

void print2(uint8_t v) { if (v < 10) Serial.print('0'); Serial.print(v); }
void printHMS(uint32_t s) {
  uint32_t h = s / 3600UL;
  if (h < 10) Serial.print('0');
  Serial.print(h); Serial.print(':'); print2((s / 60UL) % 60UL); Serial.print(':'); print2(s % 60UL);
}
void stamp() { Serial.print('['); printHMS(uptimeS); Serial.print(F("] ")); }

void printSummary() {
  stamp(); Serial.print(F("State ")); Serial.print(STATE_NAME[state]);
  Serial.print(F(" | ADC ")); Serial.print(filtered); Serial.print(isDark ? F(" DARK") : F(" BRIGHT"));
  Serial.print(F(" | LED ")); Serial.println(ledOn ? F("ON") : F("OFF"));
  stamp(); Serial.print(F("ON ")); printHMS(sessionOnS); Serial.print(F(" | total ")); printHMS(totalOnS);
  Serial.print(F(" | ")); Serial.print(switchOns); Serial.print(F(" switch-ons | ")); Serial.print(energyWh, 3);
  Serial.print(F(" Wh | ")); Serial.print(costC, 4); Serial.println(F(" c"));
}

void printHelp() {
  Serial.println(F("Commands: s summary | r reset | n noise test | p<c/kWh> | w<W> | z0/z1 sleep | e<id> echo | h help"));
}

// =====================================================================
// State machine (evaluated every tick and on every PIR change)
// =====================================================================
void setState(State s) {
  if (s == state) return;
  State old = state;
  state = s;
  bool newLed = (s == ST_ON || s == ST_HOLD);
  if (newLed != ledOn) {
    ledOn = newLed;
    ledSet(ledOn);
    if (ledOn) { sessionOnS = 0; switchOns++; }
  }
  stamp(); Serial.print(STATE_NAME[old]); Serial.print(F(" -> ")); Serial.print(STATE_NAME[s]);
  Serial.print(F(" | ADC ")); Serial.print(filtered);
  if (!ledOn && (old == ST_ON || old == ST_HOLD)) { Serial.print(F(" | was on ")); printHMS(sessionOnS); }
  Serial.println();
}

void updateState() {
  bool motion = pirHigh();
  if (USE_PIR && motion && !pirWas && state != ST_WARMUP) {
    stamp(); Serial.println(isDark ? F("Motion detected (dark)") : F("Motion detected (bright, LED stays OFF)"));
  }
  pirWas = motion;

  switch (state) {
    case ST_WARMUP:
      if (!USE_PIR || uptimeS >= PIR_WARMUP_S) setState(isDark ? ST_DARK_WAIT : ST_OFF_BRIGHT);
      break;
    case ST_OFF_BRIGHT:
      if (isDark) setState(ST_DARK_WAIT);
      break;
    case ST_DARK_WAIT:
      if (!isDark) setState(ST_OFF_BRIGHT);
      else if (motion) setState(ST_ON);
      break;
    case ST_ON:
      if (!isDark) setState(ST_OFF_BRIGHT);
      else if (!motion) { holdTicks = HOLD_TICKS; setState(ST_HOLD); }
      break;
    case ST_HOLD:
      if (!isDark) setState(ST_OFF_BRIGHT);
      else if (motion) setState(ST_ON);
      else if (holdTicks == 0) setState(ST_DARK_WAIT);
      break;
  }
}

// =====================================================================
// Periodic work
// =====================================================================
void secondStep() {                       // once per second
  uptimeS++;
  raw = adcRead();
  filtered = filterUpdate(raw);
  if (filtered < DARK_THRESHOLD)        isDark = true;      // hysteresis
  else if (filtered > BRIGHT_THRESHOLD) isDark = false;

  float whs = lampPowerW / 3600.0f;
  if (ledOn)  { sessionOnS++; totalOnS++; energyWh += whs; costC += whs / 1000.0f * pricePerKWh; }
  if (isDark) { darkEnergyWh += whs; darkCostC += whs / 1000.0f * pricePerKWh; }  // LDR-only comparison
}

void noiseStep() {                        // 10 Hz while the noise test runs
  uint16_t x = adcRead();
  if (noiseIdx == 0) { for (uint8_t i = 0; i < FILTER_SIZE; i++) nBuf[i] = x; nSum = (uint32_t)x * FILTER_SIZE; nIdx = 0; }
  nSum -= nBuf[nIdx]; nBuf[nIdx] = x; nSum += x; nIdx = (nIdx + 1) % FILTER_SIZE;
  lbStart('N'); lbU(noiseIdx); lbU(x); lbU(nSum / FILTER_SIZE); lbSend();
  noiseIdx++;
  if (--noiseLeft == 0) { stamp(); Serial.println(F("Noise test done")); }
}

void onTick() {                           // 10 Hz
  if (state == ST_HOLD && holdTicks > 0) holdTicks--;
  if (noiseLeft) noiseStep();
  if (++subTick >= TICK_HZ) {
    subTick = 0;
    secondStep();
    updateState();
    sendDataLine();
  }
}

// =====================================================================
// Commands
// =====================================================================
void handleCommand(char *cmd) {
  char c = cmd[0];
  if (c == 's') printSummary();
  else if (c == 'r') {
    sessionOnS = totalOnS = 0; switchOns = 0;
    energyWh = costC = darkEnergyWh = darkCostC = 0;
    stamp(); Serial.println(F("Counters reset"));
  } else if (c == 'n') {
    noiseLeft = NOISE_SAMPLES; noiseIdx = 0;
    stamp(); Serial.println(F("Noise test started: keep the light constant for 30 s"));
  } else if (c == 'p') {
    float v = atof(cmd + 1);
    if (v >= 0 && v < 1000) { pricePerKWh = v; stamp(); Serial.print(F("Price ")); Serial.print(v, 3); Serial.println(F(" c/kWh")); }
  } else if (c == 'w') {
    float v = atof(cmd + 1);
    if (v >= 0 && v < 100000) { lampPowerW = v; stamp(); Serial.print(F("Lamp power ")); Serial.print(v, 3); Serial.println(F(" W")); }
  } else if (c == 'z') {
    sleepEnabled = (cmd[1] != '0');
    stamp(); Serial.println(sleepEnabled ? F("Sleep ON") : F("Sleep OFF"));
  } else if (c == 'e') {
    lbStart('E'); lbChar(','); lbStr(cmd + 1); lbSend();
  } else if (c == 'h') printHelp();
}

void readCommands() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (cmdLen) { cmdBuf[cmdLen] = '\0'; handleCommand(cmdBuf); cmdLen = 0; }
    } else if (cmdLen < sizeof(cmdBuf) - 1) cmdBuf[cmdLen++] = c;
  }
}

// =====================================================================
void setup() {
  gpioInit();                       // LED off first (safe state)
  Serial.begin(9600);
  adcInit();
  filterInit(adcRead());
  raw = adcRead(); filtered = filterUpdate(raw);
  isDark = filtered < DARK_THRESHOLD;
  powerInit();
  timer1Init();
  if (USE_PIR) pirInterruptInit();
  sei();
  Serial.println();
  Serial.println(F("[00:00:00] Smart Automatic Street Light - LED ON only when DARK AND MOTION"));
  if (USE_PIR) Serial.println(F("[00:00:00] PIR warm-up 60 s: LED stays OFF"));
  else         Serial.println(F("[00:00:00] TEST MODE: LDR only"));
  printHelp();
}

void loop() {
  readCommands();
  uint8_t t, p;
  cli(); t = tickFlag; tickFlag = 0; p = pirFlag; pirFlag = 0; sei();
  if (t) onTick();
  if (p && !t) updateState();       // react to motion within microseconds
  sleepUntilInterrupt();
}
