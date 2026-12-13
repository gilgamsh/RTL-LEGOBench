## Module Name: `i2c_mux`

---

## Overview
The `i2c_mux` module is a hardware I2C multiplexer compatible with register access patterns of the **TCA9544A** device. It allows routing an I2C slave interface to one of multiple I2C master interfaces based on a register-select mechanism.

The module features filtering and signal conditioning to handle I2C rise times and prevent glitches during high-impedance transitions.

---

## Parameters

| Parameter     | Width | Default | Description |
|---------------|-------|---------|-------------|
| `FILTER_LEN`  | int   | 4       | Length of signal filter used for clock/data transitions. |
| `RISE_LEN`    | int   | 8       | Depth of register used to determine rising edge transition to high-impedance state. |
| `DEV_ADDR`    | 7     | 7'h70   | 7-bit I2C device address for this multiplexer. |
| `PORTS`       | int   | 4       | Number of downstream (master-side) I2C ports. |

---

## Port Description

### System Interface

| Name             | Direction | Width        | Description                         |
|------------------|-----------|--------------|-------------------------------------|
| `clk`            | Input     | 1            | System clock.                       |
| `rst`            | Input     | 1            | System reset (not used in logic).   |
| `selected_port`  | Output    | PORTS        | One-hot encoded active I2C port.    |

---

### I2C Slave Interface (Upstream)

| Name           | Direction | Width | Description                                 |
|----------------|-----------|-------|---------------------------------------------|
| `slave_scl_i`  | Input     | 1     | Slave SCL input from I2C master.            |
| `slave_scl_o`  | Output    | 1     | Slave SCL output (after mux filtering).     |
| `slave_scl_t`  | Output    | 1     | Slave SCL tri-state control.                |
| `slave_sda_i`  | Input     | 1     | Slave SDA input from I2C master.            |
| `slave_sda_o`  | Output    | 1     | Slave SDA output (after mux filtering).     |
| `slave_sda_t`  | Output    | 1     | Slave SDA tri-state control.                |

---

### I2C Master Interfaces (Downstream)

| Name             | Direction | Width       | Description                                      |
|------------------|-----------|-------------|--------------------------------------------------|
| `master_scl_i`   | Input     | PORTS       | Clock input lines from downstream devices.       |
| `master_scl_o`   | Output    | PORTS       | Clock output lines to downstream devices.        |
| `master_scl_t`   | Output    | PORTS       | Clock tri-state control for each downstream.     |
| `master_sda_i`   | Input     | PORTS       | Data input lines from downstream devices.        |
| `master_sda_o`   | Output    | PORTS       | Data output lines to downstream devices.         |
| `master_sda_t`   | Output    | PORTS       | Data tri-state control for each downstream.      |

---

## Functional Description

### I2C Register Access
- The module includes a simplified I2C register interface, which allows configuration of its internal behavior.
- Writing specific values to this interface controls how downstream connections are activated.

### Port Selection Logic
- A status output indicates which communication path is currently active.
- Depending on the value received through the register, the module may enable a particular output or remain idle.

### Signal Routing
- When enabled, signals from one side of the interface are conditionally passed through to a selected connection point.
- Only one downstream connection is active at a time to ensure isolated communication.

### Glitch Filtering
- Basic filtering mechanisms are used to maintain signal stability and reduce unintended transitions.
- These mechanisms help manage timing and electrical integrity during certain transitions.
---

