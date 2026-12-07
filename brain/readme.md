[DISCONNECTED] ──(открыт /dev/humanoid_spine)──▶ [HANDSHAKE]
      ▲                                               │
      │ (ошибка I/O / таймаут > 20 мс)       (получен валидный
      │                                       SpineTelemetry,
      │                                       fault_mask == 0)
      │                                               ▼
[FAULT_DAMPING] ◀──(fault_mask != 0)───────────── [ARMED]


DISCONNECTED: демон пытается открыть порт раз в 200 мс без падения процесса (удобно при перепрошивке ESP32-S3 на стенде).

HANDSHAKE: демон шлет BrainCommand с requested_mode = MODE_IDLE, наращивая seq_num, и ждет валидный SpineTelemetry с эхом last_rx_seq_num.

ARMED: перевод в MODE_ARMED и генерация тестового сигнала (например, синусоиды target_pos_rad на 20 осей) с непрерывным подсчетом RTT (now_us - tx_timestamp_us).
