# mainly ai generated visualizations

## allocator
to understand how modern allocators work and what they try to address over "older" allocators

## bandwidth
a toy computer — one register, two instructions (`L`oad a byte from RAM, `A`dd a constant) — wired to
memory by a bus whose rate you pick, from 1 MB/s to 8 GB/s. shows when the CPU is the bottleneck,
when memory is, and why once you hit the knee neither more GHz nor more cores buys you anything.
open `bandwidth/toy-cpu-viz/viz.html` directly; no build step. `?selftest=1` checks the simulator
against the arithmetic. the model is deliberately idealized — `bandwidth/toy-cpu-viz/README.md` says
what it gets right and where it would mislead you about real hardware.
