# Enhanced Direct Memory Access (EDMA) Engine RTL Specification

## Overview

The edma top module is a parameterized, descriptor-based Enhanced Direct Memory Access engine designed for high-performance data movement in embedded and on-chip network systems. It integrates a flexible datapath (edma_dp), a control state machine (edma_ctrl), and a configurable register interface (edma_regs) to support both simple and chained DMA transfers across a network-on-chip (NoC) using the EMESH protocol.

## Parameterization

- **AW (Address Width)**: Width of address/data fields, default is 32.
- **PW (Packet Width)**: Calculated as 3\*AW + 8 to match the EMESH packet format.

## Interfaces

### Power & Clocks

- `clk`: System clock for all synchronous operations.
- `nreset`: Active-low asynchronous reset.
- `vdd`, `vss`: Power/ground placeholders for simulation completeness.

### Main Data Path (Memory Access)

- `access_in`: Input access trigger for incoming packets.
- `packet_in [PW-1:0]`: Incoming data/control EMESH packet.
- `wait_out`: Output wait signal to apply backpressure.
- `access_out`: Output access valid signal for downstream.
- `packet_out [PW-1:0]`: Output EMESH-formatted data/control packet.
- `wait_in`: Wait signal from downstream to indicate backpressure.

### Register & Descriptor Configuration Interface

- `reg_access_in`: Access signal for configuration or descriptor read/write.
- `reg_packet_in [PW-1:0]`: Incoming EMESH packet for register/descriptor.
- `reg_wait_out`: Wait signal indicating readiness.
- `reg_access_out`: Output descriptor/register fetch access.
- `reg_packet_out [PW-1:0]`: Outgoing fetch packet.
- `reg_wait_in`: Wait signal from the register/descriptor target.

### Output

- `irq`: Interrupt request output (not yet functional; fixed 0).

## Submodules and Functionality

### 1. edma_regs – Configuration and Status Registers

Handles decoding of EMESH register writes and maintains:

- `config_reg` (DMA enable, chaining, manual/master mode, data/control modes)
- `count_reg`: Transfer count register
- `stride_reg`: 2D transfer stride values
- `srcaddr_reg`, `dstaddr_reg`: Source and destination base addresses
- `status_reg`: DMA status and descriptor pointers

Provides update capability on completion of a transfer iteration, supports descriptor chaining, and generates fetch packets when commanded by `edma_ctrl`.

#### Configuration Bits

- Bit 0: `dma_en`
- Bit 1: `mastermode`
- Bit 2: `chainmode`
- Bit 3: `manualmode` (inverted)
- Bits 5:6: `datamode`
- Bit 4: `irqmode` (currently unused)

#### Descriptor Registers

- `next_descr [15:0]`: Points to next descriptor in chain
- `curr_descr [15:0]`: Current descriptor pointer (auto-updated)

### 2. edma_ctrl – Control State Machine

Implements a robust DMA controller with an FSM that manages:

- Descriptor fetch pipeline (5-stage fetch)
- Data movement inner/outer loops
- Completion and chaining logic
- Master access assertion (`master_active`) when generating new memory operations
- `update` and `update2d` pulses to synchronize with datapath

#### FSM States

- `DMA_IDLE`: Wait for trigger (`dma_en`)
- `DMA_FETCH0` to `DMA_FETCH4`: Sequential descriptor fetch
- `DMA_INNER`: Transfer loop execution
- `DMA_OUTER`: 2D stride adjustment
- `DMA_DONE`: Completion and optional chaining
- `DMA_ERROR`: Placeholder for fault handling

Generates EMESH packets for descriptor fetch using `emesh2packet` submodule.

### 3. edma_dp – DMA Datapath

Transfers data by dynamically building EMESH packets:

- Supports address increment based on stride
- Uses `count_reg` to decrement and update transfer count
- Separately handles master_active and slave-side `access_in`
- Adjusts outgoing address/data/control depending on mode
- Handles 2D stride using `update2d` pulses
- Includes dynamic mode switching between master and slave via `packet2emesh` and `emesh2packet` submodules.

## Functional Details

### Descriptor-Based DMA Transfers

The EDMA engine fetches transfer descriptors from memory that contain source/destination addresses, transfer counts, strides, and next descriptor pointers. This enables:

- Autonomous operation for multi-block memory moves
- Complex 2D/strided memory copying patterns
- Hardware-level chaining for back-to-back transfers without CPU involvement

### Manual vs Automatic Mode

- **Manual Mode**: Direct register-programmed execution triggered by an access.
- **Automatic Mode**: Descriptor-fetch based, using `mastermode` and `chainmode` control bits.

### Transfer Counting and Looping

- **Inner Loop**: Handles single linear transfers (`count[15:0]`)
- **Outer Loop**: For 2D transfers with stride (`count[31:16]`)

Transition from `INNER` to `OUTER` is triggered when inner count hits zero.

### Master Access Packet Generation

During `master_active`, the datapath:

- Generates `access_out` and `packet_out` targeting the destination address
- Uses `srcaddr_reg` and `dstaddr_reg` with stride application for address updates

### Register Updating

At the end of every iteration (signaled by `update`):

- `count_reg`, `srcaddr_reg`, and `dstaddr_reg` are updated to reflect the next state

### Descriptor Fetching Sequence

The controller fetches descriptor contents in 5 EMESH transactions:

1. Configuration Word (`fetch0`)
2. Count Word (`fetch1`)
3. Source Address Word (`fetch2`)
4. Destination Address Word (`fetch3`)
5. Status (`fetch4`)

The source of fetch requests is the next or current descriptor pointer depending on chaining.

### Data Direction and Mode

- **Write Mode**: For master-driven transfers
- **Data Modes**: Byte (8-bit), Halfword (16-bit), Word (32-bit) modes defined via `datamode`

### Wait Handling

- `wait_out` propagates stall conditions
- `wait_in` used to pause packet emission from `edma_dp`

### Interrupt (IRQ)

- IRQ output currently hardwired to zero, reserved for future use

### EMESH Packet Structure (PW bits wide)

- `[0]`: Write bit
- `[2:1]`: Data mode
- `[7:3]`: Control mode
- `[8 +: AW]`: Destination address
- `[8+AW +: AW]`: Data
- `[8+2*AW +: AW]`: Source address

## Example Operation

### Simple Transfer (Manual)

1. Set `config_reg` with DMA enable + manual mode bit set.
2. Write `srcaddr`, `dstaddr`, `count`, and optionally `stride`.
3. Assert `access_in` to trigger a transfer.
4. Observe data movement in `packet_out`.

### Descriptor Chaining

1. Create descriptors in memory:
   - Descriptor 0: Includes pointer to Descriptor 1
   - Descriptor 1: Includes pointer to Descriptor 2, etc.
2. Set `config_reg` with chaining enabled.
3. DMA will fetch each descriptor sequentially and execute associated transfers.

## Summary

The EDMA module is a feature-rich, EMESH-compatible, highly configurable DMA engine supporting:

- Manual and automatic descriptor fetching
- 1D and 2D transfer patterns via programmable strides
- Master/slave access flexibility
- Clean RTL modularization for ease of integration and test
- Future support for IRQ and error handling extensions
