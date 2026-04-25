#include <LiquidCrystal.h>

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

const int LDR1_PIN = A0;
const int LDR2_PIN = A1;
const int FLOAT_PIN = A2;       // Unconnected pin for ADC noise
const int OTP_BITS   = 32;      // Upgrade to 32-bit OTP
const int SAMPLES    = 4;       // Samples averaged per LDR read

// ── FNV-1a 32-bit hash (fast, good avalanche effect) ──────────────────────
uint32_t fnv1a(uint32_t data, uint32_t hash = 2166136261UL) {
  uint8_t* bytes = (uint8_t*)&data;
  for (int i = 0; i < 4; i++) {
    hash ^= bytes[i];
    hash *= 16777619UL;
  }
  return hash;
}

// ── Collect multiple ADC reads and return their average ───────────────────
int stableRead(int pin) {
  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(pin);
    delayMicroseconds(50);   // Let ADC settle
  }
  return sum / SAMPLES;
}

// ── Von Neumann Debiasing ─────────────────────────────────────────────────
// Eliminates LDR bias: reads pairs of bits; keeps only (0,1)→0 or (1,0)→1
// Discards (0,0) and (1,1) pairs to remove systematic skew
int vonNeumannBit(int timeout = 200) {
  int attempts = 0;
  while (attempts < timeout) {
    int v1a = stableRead(LDR1_PIN);
    int v2a = stableRead(LDR2_PIN);
    byte bit1 = (v1a > v2a) ? 1 : 0;

    delayMicroseconds(100);

    int v1b = stableRead(LDR1_PIN);
    int v2b = stableRead(LDR2_PIN);
    byte bit2 = (v1b > v2b) ? 1 : 0;

    if (bit1 != bit2) return bit1;   // Unbiased bit found
    attempts++;
  }
  // Fallback: use floating ADC pin noise if LDRs are stuck
  return analogRead(FLOAT_PIN) & 1;
}

// ── Gather extra entropy from timing jitter + ADC noise ───────────────────
uint32_t harvestEntropyPool() {
  uint32_t pool = micros();                         // Timing jitter

  for (int i = 0; i < 8; i++) {
    pool ^= (uint32_t)analogRead(FLOAT_PIN) << (i * 4);   // Floating pin noise
    pool ^= (uint32_t)analogRead(LDR1_PIN)  << i;
    pool ^= (uint32_t)analogRead(LDR2_PIN)  << i;
    pool ^= micros();                                      // Loop timing varies
    delayMicroseconds(37);                                 // Prime delay (odd)
  }

  return fnv1a(pool);   // Mix pool bits thoroughly
}

// ── Build raw OTP from Von Neumann bits ───────────────────────────────────
uint32_t buildRawOTP() {
  uint32_t raw = 0;
  for (int i = 0; i < OTP_BITS; i++) {
    raw <<= 1;
    raw |= vonNeumannBit();
  }
  return raw;
}

// ── Final OTP = hash(raw bits XOR entropy pool) ───────────────────────────
// Even if raw bits have weak randomness, hashing destroys patterns
uint32_t generateOTP() {
  uint32_t raw    = buildRawOTP();
  uint32_t pool   = harvestEntropyPool();
  uint32_t mixed  = raw ^ pool;          // XOR combines both sources
  return fnv1a(fnv1a(mixed));            // Double-hash for extra diffusion
}

// ── 6-digit decimal OTP (like Google Authenticator) ───────────────────────
uint32_t toSixDigit(uint32_t val) {
  return val % 1000000UL;
}

// ─────────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  randomSeed(analogRead(FLOAT_PIN) ^ micros());   // Seed built-in RNG too

  lcd.begin(16, 2);
  lcd.setCursor(0, 0); lcd.print("OTP Generator");
  lcd.setCursor(0, 1); lcd.print("  Secure v2.0");
  delay(1500);
  lcd.clear();
}

void loop() {
  // Show "generating" indicator while working
  lcd.setCursor(0, 0); lcd.print("Generating...   ");
  lcd.setCursor(0, 1); lcd.print("                ");

  uint32_t otp      = generateOTP();
  uint32_t sixDigit = toSixDigit(otp);

  // ── Serial output ──────────────────────────────────────────────────────
  Serial.println("─────────────────────");
  Serial.print("OTP (32-bit HEX): 0x");
  Serial.println(otp, HEX);
  Serial.print("OTP (32-bit DEC): ");
  Serial.println(otp, DEC);
  Serial.print("OTP (6-digit):    ");
  if (sixDigit < 100000) Serial.print("0");   // Leading zero padding
  Serial.println(sixDigit, DEC);
  Serial.println("─────────────────────");

  // ── LCD output ─────────────────────────────────────────────────────────
  lcd.setCursor(0, 0);
  lcd.print("HEX: 0x");
  lcd.print(otp, HEX);
  lcd.print("  ");

  lcd.setCursor(0, 1);
  lcd.print("PIN: ");
  if (sixDigit < 100000) lcd.print("0");
  lcd.print(sixDigit);
  lcd.print("     ");

  delay(10000);   // New OTP every 10 seconds
}
