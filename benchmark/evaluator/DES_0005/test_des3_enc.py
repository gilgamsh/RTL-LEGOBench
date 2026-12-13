from __future__ import annotations

import random

import cocotb
from cocotb.clock import Clock
from cocotb.triggers import FallingEdge, RisingEdge, Timer

from reference_model import tdes_ede


KNOWN = [
    (0x0123456789ABCDEF, 0x0123456789ABCDEFFEDCBA9876543210ABCDEF9876543210, 0xA4688B153DA3F95B),
    (0xFEDCBA9876543210, 0x0123456789ABCDEFFEDCBA9876543210ABCDEF9876543210, 0x7B9325D305515107),
    (0x4321432143214321, 0xB1FECAFEBEBAB1FEABCDABCDABCDABCD8765432187654321, 0x2749C9EFCAED543A),
    (0x123456789ABCDEF0, 0xB1FECAFEBEBAB1FEABCDABCDABCDABCD8765432187654321, 0x984D23ECEF8DF5FD),
    (0x1234123412341234, 0xABCDABCDABCDABCD8765432187654321B1FECAFEBEBAB1FE, 0x972161012599C927),
]


async def reset_dut(dut) -> None:
    dut.i_valid.value = 0
    dut.i_data.value = 0
    dut.i_key.value = 0
    dut.rst_async_n.value = 0
    await Timer(1, unit="ns")
    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")
    dut.rst_async_n.value = 1
    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")
    assert int(dut.o_valid.value) == 0


@cocotb.test()
async def test_asynchronous_reset_clears_valid_immediately(dut):
    cocotb.start_soon(Clock(dut.clk, 10, unit="ns").start())
    await reset_dut(dut)
    dut.i_valid.value = 1
    dut.i_data.value = 0x0123456789ABCDEF
    dut.i_key.value = 0x0123456789ABCDEFFEDCBA9876543210ABCDEF9876543210
    for _ in range(49):
        await RisingEdge(dut.clk)
        await Timer(1, unit="ns")
    assert int(dut.o_valid.value) == 1
    await FallingEdge(dut.clk)
    await Timer(2, unit="ns")
    dut.rst_async_n.value = 0
    await Timer(1, unit="ns")
    assert int(dut.o_valid.value) == 0, "o_valid must clear before the next clock edge"


async def drive_and_check(dut, vectors, cycle, pending):
    for data, key, valid in vectors:
        await FallingEdge(dut.clk)
        dut.i_data.value = data
        dut.i_key.value = key
        dut.i_valid.value = valid
        await RisingEdge(dut.clk)
        await Timer(1, unit="ns")
        cycle += 1
        if valid:
            pending.append((cycle, tdes_ede(data, key)))
        if int(dut.o_valid.value):
            assert pending, f"unexpected output at cycle {cycle}"
            accepted_cycle, expected = pending.pop(0)
            assert cycle - accepted_cycle + 1 == 48, f"latency {cycle - accepted_cycle + 1}, expected 48"
            assert int(dut.o_data.value) == expected, f"data mismatch at cycle {cycle}"
    return cycle


@cocotb.test()
async def test_known_vectors(dut):
    cocotb.start_soon(Clock(dut.clk, 10, unit="ns").start())
    pending = []
    await reset_dut(dut)
    cycle = await drive_and_check(dut, [(data, key, 1) for data, key, _ in KNOWN], 0, pending)
    await drive_and_check(dut, [(0, 0, 0)] * 60, cycle, pending)
    assert not pending


@cocotb.test()
async def test_original_random_reset_budget(dut):
    cocotb.start_soon(Clock(dut.clk, 10, unit="ns").start())
    cycle = 0
    for reset in range(4):
        pending = []
        await reset_dut(dut)
        rng = random.Random(0xD350005 + reset)
        vectors = [(rng.getrandbits(64), rng.getrandbits(192), rng.randrange(2)) for _ in range(1000)]
        cycle = await drive_and_check(dut, vectors, cycle, pending)
        cycle = await drive_and_check(dut, [(0, 0, 0)] * 60, cycle, pending)
        assert not pending
