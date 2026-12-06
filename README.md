# Open-Source 20-DoF Humanoid Robot (Split-Brain Architecture)

A low-cost, 3D-printable 20-DoF bipedal humanoid robot (~60 cm tall, ~3.5 kg) built around a deterministic **Split-Brain** control architecture combining High-Level Edge AI compute on Linux with a Real-Time FreeRTOS motion hub.

---

## System Architecture

The control system is decoupled into two isolated computing domains to guarantee sub-millisecond determinism for balance control while running heavy computer vision and RL locomotion policies on Linux:

```text
+-------------------------------------------------------------------+
|  BRAIN: Orange Pi 4 Pro (Linux, C++20, POSIX)                     |
|  • Computer Vision & SLAM (OpenCV / ONNX Runtime)                 |
|  • RL Locomotion Policies & Inverse Kinematics (50–200 Hz)        |
+---------------------------------+---------------------------------+
                                  | USB-OTG (USB CDC)
                                  | Protobuf + COBS + CRC32
+---------------------------------v---------------------------------+
|  SPINE: ESP32-S3 (FreeRTOS, Static Allocation, 500–1000 Hz)       |
|  • Trajectory Interpolation & Joint Safety Bounds                 |
|  • Sensor Fusion & Heartbeat Watchdog (Graceful Damping on Fault) |
+--------+--------------------+--------------------+----------------+
         | UART0 (1 Mbps)     | UART1 (1 Mbps)     | UART2 (1 Mbps)   | SPI (1 kHz)
         v                    v                    v                v
   [Left Leg: 6 DoF]   [Right Leg: 6 DoF]  [Arms & Head: 8 DoF]  [ICM-42688-P IMU]
    Feetech STS3215     Feetech STS3215      Feetech STS3215     + Foot Contact Sensors
```

---

## Key Features & Engineering Decisions

* **Zero-Allocation Real-Time Firmware:** Written in C/C++ on ESP-IDF & FreeRTOS with strictly static memory allocation, `IRAM`-resident critical paths, and hardware watchdog protection.
* **Deterministic Binary Framing:** Uses **Protobuf** (`libprotobuf` on Linux / `Nanopb` on MCU) wrapped in **COBS** (Consistent Overhead Byte Stuffing) and **CRC32** for zero-ambiguity packet recovery over USB CDC.
* **Parallel Actuator Buses:** Splits 20 smart bus servos (**Feetech STS3215-12V**, 30 kg·cm, 12-bit magnetic encoders) across 3 independent 1 Mbps Half-Duplex TTL UART buses (`74LVC125` tri-state level shifters) utilizing `SYNC WRITE` and `SYNC READ` broadcast commands.
* **Isolated Power Distribution:** Custom **3S2P 21700 Li-Ion** battery pack (11.1V nominal, 10 Ah, 40A symmetric BMS) directly driving the 12V servo buses with bulk Low-ESR capacitance, paired with isolated 5V/5A buck converters for logic stability.
* **Accessible Mechanics:** Fully 3D-printable PETG structural frame with dual-supported clevis joints (flange bearings + M3 brass heat-set inserts) and TPU 95A high-traction foot soles.

---

## Hardware Stack & BOM Summary

| Subsystem | Component / Specification | Purpose |
| :--- | :--- | :--- |
| **Brain (High-Level)** | Orange Pi 4 Pro (Linux, C++20) | CV, SLAM, Inverse Kinematics, RL Policy Inference |
| **Spine (Real-Time Hub)** | ESP32-S3 (240 MHz, Dual-Core, FreeRTOS) | 500–1000 Hz control loop, trajectory interpolation, safety bounds |
| **Actuators** | 20× Feetech STS3215-12V (30 kg·cm) | Half-Duplex TTL UART (1 Mbps), 12-bit magnetic encoders |
| **Level Shifting** | SN74LVC125AN / 74LVC2G241 | 3.3V ↔ 5V Half-Duplex tri-state bus transceivers (RTS-controlled) |
| **IMU & Sensors** | ICM-42688-P (SPI, 1 kHz) + 4× FSR402 | Pelvis attitude estimation & foot-ground contact detection |
| **Power System** | 3S2P 21700 Li-Ion (11.1V, 10 Ah) + 40A BMS | Direct 12V actuator rail + isolated 5V/5A buck converters for compute |

---

## Degrees of Freedom (20 DoF)

| Subsystem | DoF | Joint Configuration |
| :--- | :---: | :--- |
| **Left / Right Legs** | 6 × 2 | Hip (Yaw, Roll, Pitch), Knee (Pitch), Ankle (Pitch, Roll) |
| **Left / Right Arms** | 3 × 2 | Shoulder (Pitch, Roll), Elbow (Pitch) |
| **Head** | 2 | Neck (Pan, Tilt) for stereo/RGB-D vision |

---

## Repository Structure

```text
├── brain/                  # C++20 Linux control node (IK, RL inference, POSIX USB CDC)
├── spine/                  # ESP32-S3 FreeRTOS real-time hub firmware (ESP-IDF)
│   ├── components/
│   │   ├── proto_transport/# Nanopb + COBS + CRC32 framing layer
│   │   ├── sts3215_driver/ # Half-duplex UART SYNC_WRITE / SYNC_READ driver
│   │   └── imu_icm42688/   # 1 kHz SPI driver & attitude estimator
├── proto/                  # Shared .proto definitions and Nanopb .options
├── hardware/               # Carrier board schematics & power distribution BOM
└── cad/                    # 3D printable STL/STEP files (PETG/TPU) & URDF model
```

---

## Safety Mechanisms

1. **Heartbeat & Graceful Damping:** Spine monitors incoming `seq_num` packets from Brain. If communication drops for >10 ms, actuators smoothly transition into passive damping mode rather than cutting torque abruptly.
2. **Hardware E-Stop:** Physical high-current cutoff switch isolating the 12V actuator bus independently of microcontroller state.
3. **Joint Limit & Slew-Rate Enforcement:** Firmware clamps target positions, velocities, and torque limits before dispatching commands to the servo buses.

---

## Roadmap

- [x] System architecture, bus topology & power budget design
- [ ] Shared Protobuf schema & COBS/CRC32 transport layer implementation
- [ ] Single-leg (6 DoF) test bench & `SYNC_WRITE`/`SYNC_READ` latency profiling
- [ ] Full 20-DoF chassis assembly & MuJoCo / Isaac Gym URDF calibration
- [ ] Sim-to-Real RL walking policy deployment on Orange Pi 4 Pro

---

## License

This project is open-source and available under the [MIT License](LICENSE).
