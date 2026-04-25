# 🔐 Arduino QRNG — Quantum Random Number Generator

> A hardware-based One-Time Password (OTP) generator that harvests true randomness from physical light sensor noise — no software RNG, all hardware entropy.

---

## 📌 Overview

This project implements a **Quantum Random Number Generator (QRNG)** on an Arduino using dual **LDR (Light Dependent Resistor)** sensors as physical entropy sources. It generates a cryptographically stronger **6-digit OTP every 10 seconds**, displayed on a **16x2 LCD**, similar to how Google Authenticator works — but powered entirely by hardware randomness.

---

## ✨ Features

- ⚡ **True Hardware Entropy** — Uses real-world light sensor noise instead of software pseudo-randomness
- 🎲 **Von Neumann Debiasing** — Eliminates statistical bias from LDR readings
- 🔑 **FNV-1a 32-bit Hashing** — Fast hash with strong avalanche effect for bit diffusion
- 🌊 **Entropy Pooling** — Combines ADC floating-pin noise + timing jitter for extra randomness
- 🖥️ **Dual Output** — Displays OTP on 16x2 LCD and Serial Monitor (HEX + 6-digit decimal)
- 🔄 **Auto-refresh** — Generates a new OTP every 10 seconds

---

## 🛠️ Hardware Required

| Component | Quantity |
|---|---|
| Arduino Uno / Nano | 1 |
| LDR (Light Dependent Resistor) | 2 |
| 16x2 LCD Display | 1 |
| 10kΩ Resistor (for LDRs) | 2 |
| 10kΩ Potentiometer (LCD contrast) | 1 |
| Breadboard + Jumper Wires | As needed |

---

## 🔌 Circuit Connections

### LCD (LiquidCrystal — 4-bit mode)
| LCD Pin | Arduino Pin |
|---|---|
| RS | 12 |
| EN | 11 |
| D4 | 5 |
| D5 | 4 |
| D6 | 3 |
| D7 | 2 |
| VSS, RW | GND |
| VCC | 5V |
| V0 | Potentiometer middle pin |

### LDR Sensors
| Component | Arduino Pin |
|---|---|
| LDR 1 (with 10kΩ pull-down) | A0 |
| LDR 2 (with 10kΩ pull-down) | A1 |
| Floating Pin (entropy) | A2 |

> ⚠️ **A2 must be left unconnected** — it acts as a floating ADC pin to harvest electrical noise.

---

## ⚙️ How It Works

```
┌─────────────┐     ┌──────────────────────┐     ┌─────────────────┐
│  LDR 1 & 2  │────▶│  Von Neumann Debiaser│────▶│  32-bit Raw OTP │
└─────────────┘     └──────────────────────┘     └────────┬────────┘
                                                           │ XOR
┌─────────────┐     ┌──────────────────────┐     ┌────────▼────────┐
│ Floating Pin│────▶│  Entropy Pool        │────▶│  Mixed Entropy  │
│ + micros()  │     │  (FNV-1a hash)       │     └────────┬────────┘
└─────────────┘     └──────────────────────┘              │
                                                  ┌────────▼────────┐
                                                  │ Double FNV-1a   │
                                                  │ Hash (diffusion)│
                                                  └────────┬────────┘
                                                  ┌────────▼────────┐
                                                  │  6-digit OTP    │
                                                  │  on LCD+Serial  │
                                                  └─────────────────┘
```

### Step-by-step breakdown:

1. **LDR Sampling** — Both LDRs are read multiple times and averaged to get stable analog values
2. **Von Neumann Debiasing** — Pairs of bit readings are compared; only differing pairs are kept to remove directional bias from the sensors
3. **Entropy Pool** — Floating ADC pin noise and `micros()` timing jitter are XOR'd together and hashed using FNV-1a
4. **Mixing** — Raw OTP bits are XOR'd with the entropy pool for combined randomness
5. **Double Hash** — FNV-1a is applied twice for thorough bit diffusion
6. **6-Digit Output** — Final 32-bit value is reduced to 6 digits using modulo 1,000,000

---

## 📺 Serial Monitor Output

```
─────────────────────
OTP (32-bit HEX): 0x3F7A2C1B
OTP (32-bit DEC): 1065287707
OTP (6-digit):    287707
─────────────────────
```

---

## 🖥️ LCD Display

```
┌────────────────┐
│ HEX: 0x3F7A2C1B│
│ PIN: 287707    │
└────────────────┘
```

---

## 📁 Project Structure

```
OTP_Generator/
├── OTP_Generator.ino   # Main Arduino sketch
└── README.md           # Project documentation
```

---

## 🚀 Getting Started

1. **Clone the repo**
   ```bash
   git clone https://github.com/your-username/OTP_Generator.git
   ```

2. **Open in Arduino IDE**
   - Open `OTP_Generator.ino` in Arduino IDE

3. **Install Library**
   - `LiquidCrystal` is included with Arduino IDE by default — no extra install needed

4. **Wire the circuit** as described in the connections table above

5. **Upload & Run**
   - Select your board and COM port, then click Upload
   - Open Serial Monitor at **9600 baud** to see output

---

## 🔬 Why This Is Better Than `random()`

| Feature | Software `random()` | This QRNG |
|---|---|---|
| Entropy Source | Mathematical formula | Physical light noise |
| Bias Removal | None | Von Neumann debiasing |
| Unpredictability | Predictable with seed | Hardware non-deterministic |
| Hashing | None | FNV-1a double hash |
| Real-world randomness | ❌ | ✅ |

---

## 📜 License

This project is open-source and available under the [MIT License](LICENSE).

---

## 🙋‍♂️ Author

Made with ❤️ and a passion for hardware security.  
Feel free to fork, star ⭐, and contribute!
