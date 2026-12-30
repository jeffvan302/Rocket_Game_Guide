# Stage 07 · Orbit 1.0 verification report

**Decision** — Keep C++20, CPU LibTorch, Qt Quick and the 2D vector hull as the first build. Show both recent history and replay by default. The CPU trainer learned to land in the tested environment. The most important limitation is coverage. Good scores on these scenarios do not establish reliability under other gravity settings or on different machines.

## Training results

The development machine ran Windows 11 Pro x64 on a Ryzen 9 5900X with a Radeon RX 6700 XT. Tests used Release builds, the 8–40–8 actor and critic, one CPU tensor thread, and fresh models. No pretrained file was imported. Raw performance varies with background load. Some trials ran concurrently.

For the comparison below, each generation collected 32 games. Check the **current** controller on the same 64 reserved starts per seed just after the first generation boundary at or beyond 30 seconds. No evaluation flight contributed to training. These are timed observations, not a guarantee for other PCs.

| Seed | Reference seconds | Reference landings | Orbit seconds | Orbit landings |
| --- | ---: | ---: | ---: | ---: |
| 11 | 30.285 | 0 | 30.086 | 64 |
| 12 | 31.811 | 0 | 30.055 | 64 |
| 13 | 30.648 | 0 | 30.124 | 63 |
| 14 | 31.028 | 0 | 30.148 | 64 |
| 15 | 30.702 | 0 | 30.038 | 64 |

The 319/320 total reuses 64 starts across five models. It does not represent 320 distinct starting conditions. In separate runs of 150 generations the original current models landed 0, 64, 64, 64 and 64. Orbit's current models landed 64, 64, 60, 64 and 64. Orbit's stored winners each landed 64. Median elapsed times were 127.568 and 26.906 seconds respectively. Differences include physics execution, collection, normalization, seeds and optimization. Attributing the full difference to the programming language would be misleading.

**Independent follow-up** — Generate 256 new starts with `python experiments/holdout.py`. Run `build\Orbit.exe headless-train --generations 150 --evaluate build/holdout.csv --interval 25`. The default seed 7 uses 24 games per generation. These starts vary horizontal position and initial velocity independently, including outward motion.

| Generation | Training time | Current landings out of 256 |
| --- | ---: | ---: |
| 0 | 0 s | 0 |
| 50 | 8.507 s | 0 |
| 75 | 14.626 s | 254 |
| 100 | 18.544 s | 256 |
| 125 | 21.967 s | 256 |
| 150 | 25.017 s | 252 |

The final current controller gained about 3.94 percentage points of success per second averaged over that run. It finished below its earlier peak. The saved winner landed 256/256. This distinction is why the UI offers both controllers. The highlight selector favors landings, which makes it unsuitable for measuring typical behavior. Read the whole generation's results.

## Native and Python comparison

The optional [comparison harness](../../experiments/compare.py) shares compiled simulation and collection and uses the same minibatch indices. After one generation the first weight and step count agreed for all three seeds. This is a limited check, not proof that all parameters agree. At 100 generations all six current controllers landed 64/64.

| Seed | Native update time, whole run | Python update time, whole run |
| --- | ---: | ---: |
| 11 | 20.97 s | 35.12 s |
| 12 | 32.47 s | 43.55 s |
| 13 | 28.69 s | 27.09 s |

The native route won twice and avoids a Python runtime. Python was faster once. Keep the matched experiment available. A dedicated, repeated comparison with no competing processes would be needed for a precise speed claim. The alternative PySide6 interface and a standalone vectorized Python physics benchmark remain unmeasured.

## Display and packaging

The app uses Qt Quick with the D3D11 scene graph. A painted item draws the scenery and paths. The GPU composites the result. The 3D option projects a lit rocket mesh into the same planar world. It is not a separate 3D physics engine.

A fixed timer gave a 33.2 ms 95th-percentile interval in a combined-view trial. Switching to frame-swap pacing and interpolating between simulation states improved this. The following individual runs used a noninteractive 1380 × 880 window on the 120 Hz development desktop, 45 generations and 260,145 simulation steps each. The interval measures frame-swap notifications, not physical display latency.

| View | Traces | Run time | Frame interval p95 | p99 |
| --- | ---: | ---: | ---: | ---: |
| Off | 0 | 9.633 s | 11.6 ms | 29.1 ms |
| History | 10 | 9.619 s | 13.1 ms | 28.6 ms |
| Replay | 15 | 9.622 s | 12.6 ms | 28.6 ms |
| Both, mesh hull | 20 | 9.677 s | 18.0 ms | 30.4 ms |
| Both, vector hull | 15 | 9.817 s | 15.9 ms | 34.8 ms |

Reproduce with `Orbit.exe gui --profile 2 --traces 15`. Modes 0 through 3 select history, replay, both and off. Add `--mesh` for the lit hull. The combined 15-flight run took about 1.9% longer than Off. This single pair cannot establish a 5% overhead bound. The mesh run also had more traces. There is no isolated mesh cost measurement. The p99 intervals show occasional stalls. A 1080p guarantee, independent visual preference test, and end-to-end input latency are still open.

The portable folder is about 344 MiB and the ZIP about 112 MiB. The package contains Qt, CPU runtime libraries, Visual C++ runtime files, and notices. The first packaging attempt missed uv.dll. The final archive passed the release checks from a separate extraction with developer paths removed. This does not substitute for testing a fresh Windows installation or integrated graphics.

## Review and acceptance evidence

| Area | What was checked | What remains |
| --- | --- | --- |
| Setup and CLI, items 1–7, 49–50 | Native build, original 14 tests and smoke run, both Orbit CTest suites, packaged smoke test and 4-game save followed by 2-game resume. | Independent beginner walkthrough and clean Windows machine. |
| Physics, items 8–10, 30–35, 45 | [Four recorded cases](../../tests/traces.txt) compared position and all 13 inputs within 0.00001 and rewards within 0.0001. Gravity pool membership and invalid settings checked. | Exercise every reward control independently and verify extreme combinations. |
| Training and sessions, items 11–21, 46–48 | Pre-update winner identity, excluded partial results, two-step advantages, changed gravity groups, valid reload and six uninterrupted generations versus three plus three. Corrupt optimizer and unsupported files rejected. Legacy imports deliberately retired. | Repeat long-duration and forced disk-failure checks. Sessions are size-limited, validated JSON. Keep backups. |
| UI, items 22–29, 36–44, 51–53 | Actual worker, pause and save, model load, custom layers, flight history, charts, network, offscreen captures and D3D11 trials. Animation pause replaced by live history. | Manual coverage of every editor, accessibility, resizing, crash recovery, and independent hardware testing. |
| Memory and speed | Short 4-flight, 3-step runs at 10, 100 and 1,000 generations wrote 39,043, 51,422 and 176,865 bytes. Only metrics accumulate per generation. | This tests file growth, not a memory leak. Measure peak working set during long runs and repeated resets, especially with many task groups. |

**Review follow-up** — Preserve CPU-only training. No neural GPU experiment ran. Before a wider release, prioritize testing on a second machine and improving the longest frame intervals. Keep the current offline package as a development build until those checks and redistribution review are complete.
