# Sound Event Classification with TinyML on ESP32-S3
### Risk Alerting for Hearing-Impaired People in Public Spaces

> **TCC — Análise e Desenvolvimento de Sistemas | Centro Universitário IBMEC, Rio de Janeiro**  
> Submitted to SBrT 2026 — XLIV Brazilian Symposium on Telecommunications and Signal Processing

---

## Overview

This project implements a **TinyML-based embedded system** that classifies environmental risk sounds in real time directly on an ESP32-S3 microcontroller, with no internet connectivity required. The system targets hearing-impaired individuals in public spaces, providing immediate awareness of acoustic risk events that would otherwise go undetected.

The core premise: all intelligence runs **on-device**. No cloud, no smartphone, no user action needed.

---

## Sound Classes

| Class | Role | Urgency |
|---|---|---|
| **Vehicle horn** | Active risk alert | High |
| **Ambulance siren** | Active risk alert | Critical |
| **Speech** | Rejection layer (non-alerting) | — |

The speech class acts as an active false-positive filter, preventing conversational audio from triggering alerts in noisy public environments.

---

## Hardware

| Component | Function |
|---|---|
| ESP32-S3 | Main microcontroller — runs TinyML inference |
| MAX9814 | Electret microphone with AGC — audio capture |
| Arduino IDE | Firmware development and deployment |

> **Next stage (proposed):** ESP32 + DRV2605L haptic driver + LRA actuator + LiPo 500mAh — wrist-worn wearable delivering coded vibration alerts via BLE 5.0.

---

## Model Performance

| Metric | Value |
|---|---|
| Validation Accuracy | **95.9%** |
| Validation Loss | 0.13 |
| Weighted F1-Score | 0.96 |
| Weighted Precision | 0.96 |
| Weighted Recall | 0.96 |
| AUC (ROC) | 1.00 |
| Inference Latency | **5 ms** |
| Peak RAM Usage | 14.7 KB |
| Flash Usage | 41.2 KB |

### Confusion Matrix

| | Pred: Horn | Pred: Siren | Pred: Speech | F1 |
|---|---|---|---|---|
| **Vehicle horn** | **100%** | 0% | 0% | 0.94 |
| **Ambulance siren** | 6.6% | **91.8%** | 1.6% | 0.96 |
| **Speech** | 0% | 0% | **100%** | 0.92 |

---

## Training Pipeline

Built entirely on **Edge Impulse** — no manual TensorFlow or Python configuration required.

```
MP3 audio files
    ↓
Edge Impulse ingestion (16kHz mono WAV, 1s windows)
    ↓
Data augmentation (±200ms shift, 0.5–1.5× amplitude, Gaussian noise)
    ↓
MFE feature extraction (40 Mel bands, 256-pt FFT, 20ms stride)
    ↓
1D CNN training (Adam, 100 epochs, LR 0.005)
    ↓
int8 post-training quantization (EON Compiler)
    ↓
Arduino library export → ESP32-S3 deploy
```

### Model Architecture

```
Input (3960 MFE features)
→ Reshape (40 columns)
→ Conv1D (8 filters, kernel 3)
→ Dropout (0.25)
→ Conv1D (16 filters, kernel 3)
→ Dropout (0.25)
→ Flatten
→ Dense + Softmax (3 classes)
```

---

## Firmware Logic

The firmware runs a **dual-stage pipeline** to minimize unnecessary computation:

1. **Amplitude gate** — continuously monitors peak-to-peak signal envelope. If below threshold (2100), inference is skipped entirely → saves energy during silence.
2. **Neural inference** — triggered only when amplitude exceeds threshold. Buffer is normalized and passed to TFLM runtime. Predictions below 80% confidence are suppressed.

---

## Proposed Haptic Encoding (Next Stage)

When the BLE wearable is integrated, each detected class will trigger a distinct vibration pattern:

| Sound Event | Vibration Pattern | Urgency |
|---|---|---|
| Vehicle horn | 1 medium pulse | High |
| Ambulance siren | 3 long pulses (repeat) | Critical |
| Fire alarm *(future)* | 5 rapid short pulses | Critical |

---

## Repository Structure

```
├── firmware/           # Arduino IDE sketch for ESP32-S3
├── model/              # Exported Edge Impulse TFLite library
├── dataset/            # Audio dataset structure and augmentation notes
├── docs/               # Paper, diagrams and references
└── README.md
```

---

## References

| # | Authors | Title | Source | Year |
|---|---|---|---|---|
| [1] | IBGE | Censo Demográfico 2022: Pessoas com deficiência | ibge.gov.br | 2022 |
| [2] | Bautista-Villalpando & Lomas-Barrie | A TinyML device for risk identification for people with hearing loss | Internet of Things, Elsevier | 2026 |
| [3] | Liu et al. | A Wearable Assistant Device for the Hearing Impaired to Recognize Emergency Vehicle Sirens | Sensors, MDPI | 2023 |
| [4] | Heydari & Mahmoud | Tiny Machine Learning and On-Device Inference: A Survey | Sensors, MDPI | 2025 |
| [5] | Edge Impulse Inc. | Edge Impulse Documentation: Audio Classification | docs.edgeimpulse.com | 2025 |

---

## Authors

**Eduardo F. Parga Carvalho** · Samuel de Jesus Monteiro de Barros · Rigel P. Fernandes · Thiago Silva de Souza  
Centro Universitário IBMEC — Rio de Janeiro, Brazil  
`edu.f.parga@gmail.com`

---

*Submitted to SBrT 2026 — XLIV Brazilian Symposium on Telecommunications and Signal Processing, Salvador BA, September 29 – October 2, 2026.*
