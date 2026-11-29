# Audio model report

Test set: ESC-50 fold 5 (clips never seen in training), 2680 one-second windows.

- Float accuracy: **87.0%**
- int8 accuracy (what runs on the ESP32): **87.4%**
- Model size: **22.6 KB** int8, 15,334 parameters

## int8 confusion matrix

| true \ pred | background | glass_break | knock | alarm | dog_bark | footsteps | recall |
|---|---|---|---|---|---|---|---|
| **background** | 1834 | 22 | 21 | 85 | 50 | 73 | 88% |
| **glass_break** | 3 | 26 | 0 | 0 | 0 | 0 | 90% |
| **knock** | 2 | 0 | 69 | 0 | 0 | 4 | 92% |
| **alarm** | 26 | 0 | 0 | 242 | 0 | 0 | 90% |
| **dog_bark** | 29 | 0 | 0 | 0 | 77 | 0 | 73% |
| **footsteps** | 16 | 0 | 7 | 0 | 0 | 94 | 80% |
