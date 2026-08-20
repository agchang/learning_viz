# toy CPU vs memory bandwidth

One register, two instructions (`L` = load a byte from RAM, `A` = add a constant), a clock, and a
bus whose rate you pick. Open `cpu1.html` directly — no build step. `?selftest=1` checks the
simulator against the arithmetic.

## What it's for

One idea: **there are two independent rates — how fast the CPU asks for bytes, and how fast memory
delivers them — and the slower one wins.**

```
demand   = cores × clock × loads-per-instruction × bytes-per-load
achieved = min(demand, bus rate)
```

At 1 GHz running `L;A`, the CPU consumes one byte every 2 ns = 500 MB/s. Against a 1 GB/s bus it is
CPU-bound and the wire idles every other nanosecond. Reach the knee from either side — raise the
clock to 2 GHz, or drop the bus to 500 MB/s — and past it, more clock and more cores buy exactly
nothing. That part is real, and it is the thing worth internalizing.

## What is idealized, and where it could mislead

**1. No memory latency.** The biggest distortion. Here the only way to be memory-limited is to
saturate the bus, which implies a false dichotomy: CPU-bound or bandwidth-bound, pick one. Real
machines have a third and far more common state — **latency-bound**. A pointer-chasing loop on a
server with 200 GB/s can achieve ~50 MB/s while saturating neither resource; it is just waiting. So
"the bus is idle, therefore the CPU is the bottleneck" is a valid inference *in this model only*.

**2. The demand-vs-supply chart is not a roofline**, despite the shape. A real
[roofline](https://en.wikipedia.org/wiki/Roofline_model) plots attainable FLOP/s against
*arithmetic intensity*, where the **sloped** region is memory-bound and the **flat** region is
compute-bound — the opposite way round from this chart. Don't carry the region colors over.

**3. No caches and no cache lines.** Every load costs the same and reaches RAM. Real hardware moves
64-byte lines through a hierarchy, so (a) there are several ceilings, not one, and (b) sequential vs
random access can differ ~64× in effective bandwidth. This model implies the only optimization is
*issuing fewer loads*, when in real code the bigger lever is usually *improving locality*.

**4. Queue depth appears irrelevant.** Throughput here is identical at depth 1, 2, 4, 8 or 32 — an
artifact of zero latency. On real hardware the number of outstanding misses (MSHRs) is one of the
main things deciding whether a core can approach peak bandwidth. Little's Law: saturating a bus
needs `bandwidth × latency` bytes in flight.

**5. One in-order, single-issue core saturates the bus.** On a real server socket a single core
usually *cannot*, no matter what it does — you need many cores, precisely because one core cannot
sustain enough outstanding misses.

**6. No prefetcher**, so streaming saturates bandwidth for the wrong reason. Here it works because
latency is zero; on real hardware it works because the prefetcher keeps dozens of lines in flight.
Same outcome, different mechanism — and the real one breaks when the access pattern defeats it.

**Smaller:** achievable DRAM bandwidth is not a hard constant (STREAM typically lands 15–40% under
spec sheet, and varies with read/write mix and bank conflicts); 1-byte loads are unrealistically
small; instruction fetch is free here; `L` never writes the register, so there are no data
dependencies and no dependency stalls.

## Scope

This teaches you to **ask the right question** — "which resource am I actually saturating?" — not to
predict real performance. Treat the knee as a real phenomenon and the numbers as arithmetic, not as
a machine model.

Not modelled yet, in rough order of how much they would fix: DRAM latency with loads-in-flight
(addresses 1, 4 and 6), and 64-byte cache lines (addresses 3).

`../latency-bench` measures the effect this model cannot express: identical loads over identical
bytes run 921× apart depending only on whether they can overlap, and it finds the machine's real
outstanding-miss limit (~32) and load-to-use latency (~122 ns).
