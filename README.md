# mainly ai generated visualizations

## allocator
to understand how modern allocators work and what they try to address over "older" allocators

## bandwidth
a toy computer — one register, two instructions (`L`oad a byte from RAM, `A`dd a constant) — wired to
memory by a bus you pick the width of. shows when the CPU is the bottleneck, when memory is, and why
once you hit the knee neither more GHz nor more cores buys you anything.
open `bandwidth/toy-cpu-viz/viz.html` directly; no build step. `?selftest=1` checks the simulator
against the arithmetic.
