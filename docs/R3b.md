# R3b: making the Vulkan presenter ready to become the default (plan 1.4, 9.2, phase 3)

Branch `native-r1` of W' (on 8d68e27): `5e1ba77` stall fix, `d812656` packaging, `14b7e9c` per-layer upscaling on the RHI + statistics + test aids,
`cd6e51a` + `ad6cc8f` the RHI vertex-binding fix (the native map's sky), `59a0504` test aids. paraLLEl-GS: **not changed** (no `native-r3b` branch).
Scripts: `research/native-decomp/run/r3b*.{sh,py}` (`r3bgs.py` wrapper with the stall watchdog, `r3brun.sh`, `r3bcase.sh`, `r3bsoak.sh`, `r3bperf.sh`,
`r3bcmp.py`, `r3bmask.py`, `r3bsum.py`, `r3bsoakreport.py`); raw runs `run/work/r3b/`; library snapshots `builds/r3b-snap/lib-*` (every run logs the
sha256 of its library and engine in `binaries.sha`).

All runs: headless gamescope (no window on the desktop), null-sink audio, scratch card and data dir, `WAYLAND_DISPLAY`/`DISPLAY` unset, RTX 4090 (NVIDIA
615.x, Vulkan 1.4), machine shared with other agents (1-minute load average 16 to 65; recorded per run).

## 1. The unexplained stall: found, pre-existing, fixed

**Not a presenter problem.** `GA2_FREERUN_UNTIL=<game s>` together with `GA2_FPS` (the frame clock) stood the game still when the free-run stretch ended, with the
GL presenter and the Vulkan presenter alike.
- Reproduced on GL in the R3 battle configuration (Zettai prebattle, 2560x1440, SSAA 16, `GA2_FPS=175`, `GA2_FREERUN_UNTIL=336`): vsync stuck at the end of the free
  run; the watchdog (`gdb -p` on the exact PID of the run's session, `GA2_PTRACE_ANY=1` makes Yama allow it) shows every thread in a futex wait: the main loop in
  `waitFreshFrame`, the GS idle, the `GameThread` in `EeScheduler::processDueDeadlines` -> `condition_variable::wait_until(pacingDeadline)`, i.e. a host deadline in
  the future. The Vulkan run of the same configuration (old library) paused for ~50 s (5.6 vsyncs/s) at the same point; this is also what the R3 "Vulkan battle run
  that stopped at game time ~200 s" was (killed at its time limit while it waited).
- Cause: `scheduleFrameTick` computes the host deadline as `m_frameHost0 + ticks * period` and only rebases the anchor when the tick is *late*. While free-running the
  guest is far ahead of the host clock (`scheduleEvent` ignores the host deadline then), so the anchor was never moved; the first frame tick after the free run
  waited for the host to catch up with the whole lead (the title: 3.7 ticks/s for ~15 s after 30 s of free run; the 336 s battle scene: a minute or more).
- Fix (`5e1ba77`): while `freeRun()`, keep the anchor at now. Title, GA2_FPS=175, `GA2_FREERUN_UNTIL=30`, GL: old library `ticks 285/s -> 3.7/s (2%) -> 172/s`,
  fixed library `332/s -> 224/s -> 174.8/s` (no dip). Zettai prebattle `GA2_FREERUN_UNTIL=336`, Vulkan, fixed library: `77.9 -> 49.6 -> 59.96 vsyncs/s (100 %)`
  through the transition. Test-aid path only (the shipped game never free-runs).
- GL battle stall "at vsync 358 with GA2_FREERUN_UNTIL + GA2_FPS" (R3 report): the same cause (a pre-existing scheduler/test-aid issue, not the presenter).

### Soak result: 24 / 24 runs passed

Every run lasted its whole time limit (ended by the wrapper's SIGTERM, not by an exit or crash), the vsync counter advanced to the end, no stall marker (watchdog: vsync
stuck for 60 s -> `gdb -p` dump of every thread of the exact PID), no crash text. Two rounds of the six scene kinds on both presenters, 1600x900 SSAA 4, `GA2_FPS=175`
(the stall configuration 2560x1440 SSAA 16): title 400 s, Zettai story + opening movie + battle (free-run to 250 s, then real time) 560 s, Eigou 1 battle (free-run) 300 s,
Zettai ship map 300 s, Eigou 2 narration 300 s, Zettai prebattle at 4x with free-run to 336 s 480 s. Round 1 on `lib-k` (12 runs), round 2 on `lib-m` = lib-k + the merge of
native b5738f4 (A8 host sound), the last six scenes run one at a time under a memory-capped scope. Game time reached 275 to 1109 s per run. `r3bsoakreport.py k1` / `k2`.
The stall of the R3 soak does not reproduce on the fixed library; with the old library it reproduces (section above).

## 2. Real frames, GL against Vulkan

Method: the same scripted run (pad script by game time) on both presenters, `GA2_DITHER_SEED=1`, deband off unless said, 1600x900 headless window; shots of the
final picture (`GA2_FINAL_SHOTS`) and of the raw GS picture (`GA2_PRESENT_SHOTS`). The GS frames of two runs are not deterministic (animation phase), so
`r3bmask.py` counts a final-picture difference only where the two GS frames agree. The difference left everywhere is the same: **button-prompt and text edges,
max 67 to 70 of 255, 0.1 to 0.4 % of the pixels above 8** (sub-pixel placement of the re-rendered prompt icons: centroids differ by up to 0.4 pixel).

| feature | what was run | result |
|---|---|---|
| text pieces and button prompts at window resolution (L5) | Zettai story, 2x, GL and Vulkan: both draw 12 text pieces + 2 prompts per frame on the dialogue scenes (counters of both presenters, `[present] per frame` / `[vkpresent] per present`), "100 % with text erased"; the English pack's textures supply the button words (the pack's story scripts did not take effect in the scratch data dir, so the dialogue text is Japanese) | GS frames identical where compared; final pictures: dialogue text unchanged within 8/255, prompts differ at their edges only (max 67, 0.27 to 0.43 % of the pixels > 8) |
| native battle map (L2) | Zettai stage 1-1 (`GA2_BATTLE_MAP=fast`): the map layer is on for only ~6 frames in the scripted run (game time varies 349 to 405 s between runs), so `GA2_MAP_SHOTS=<dir>@<n>[x<step>]` takes the final picture of the first map frames in both presenters. **Found a Vulkan-presenter bug:** the stage sky (the first draw of the map layer's pass) was black; frame of GL vs Vulkan 69 % of the pixels differed. Cause: the Granite backend took a vertex buffer's stride from the pipeline bound at that moment, a pass starts with none, and the layer binds buffers before its pipeline (`cd6e51a`, test `GrVulkanMapLayer` on a real device). After the fix: first map frame GL vs Vulkan max 110, mean 0.09, 0.34 % of the pixels > 1, 0.23 % > 8 (thin-line rasterisation) | pass after the fix |
| Anime4K chain on the composed picture | `GA2_FILTER=anime4k-hq GA2_LAYER_UPSCALE=0 GA2_FILTER_FULL=1` (the whole HQ chain: Clamp_Highlights, Restore_CNN_VL, Upscale_CNN_x2_VL, AutoDownscale x2/x4, Upscale_CNN_x2_M), Zettai story, 2x | GS frames identical; final: where the GS frames agree max 67 to 71, 0.08 to 0.45 % > 8 (the prompt edges above); HQ against bilinear differs on 10 % of the pixels > 8, so the chain was active |
| per-layer upscaling, Anime4K (M), 2x | `GA2_FILTER=anime4k`, 4 shots | GS present shots: max 1 of 255, none above 1. The 85 cached upscaled art textures of the scene: max 1, **0 of 9.0 M pixels above 1**, same texture set as GL |
| per-layer upscaling, Anime4K HQ (VL), 2x | `GA2_FILTER=anime4k-hq`, 4 shots | present shots max 1; 85 / 87 textures, max 1, 0 pixels above 1 |
| per-layer upscaling, 4x (SSAA 16, two steps) | `GA2_FILTER=anime4k`, 2560x1792 frames | present shots max 2 (0.0002 % above 1); 85 textures, max 3, 51 of 35.9 M pixels above 1 |

Known gap: the hi-res "detail mix" of the 2D filter (box-down + mix, GL `kBoxDown`/`kDetailMix`) is **not ported**. It only runs with `GA2_LAYER_UPSCALE=0` and a
frame above native size (diagnostic setting; per-layer upscaling is on by default for Anime4K at 2x and 4x, and the GL presenter skips the chain entirely then).
Vulkan runs the chain on the full picture there, like `GA2_FILTER_FULL=1` (diffed above).

## 3. Per-present CPU cost

Measured with thread CPU time (`CLOCK_THREAD_CPUTIME_ID`) instead of wall time (the R3 number "record+submit 1.0 to 1.6 ms" was *wall* time and included
`vkQueuePresent`; the queue-lock wait is 0.000 ms per present). Vulkan per present at 175/s (title, 4x, 2560x1440; ms of thread CPU): take 0.05, acquire 0.07,
**record 0.024, submit 0.023**, present 0.125, total 0.29. GL per loop (same machine, same minute): `draw` 0.11 + `end+swap` 0.12 wall, thread CPU 0.22 to 0.27 per loop
in all. Vulkan loop thread CPU 0.27 to 0.32 per loop: **record+submit is ~0.05 ms, below GL's draw; the whole loop is +0.05 ms (+20 %, <1 % of a core at 175/s)** because
`vkAcquireNextImage` + `vkQueuePresent` cost ~0.19 ms against GL's swap. Caching recorded command lists was **not done**: recording is 0.024 ms, Granite command
buffers are one-shot and the backbuffer changes every present, so there is nothing worth caching. (An image-keyed cache of pass outputs would only save the
deband/area passes' GPU time, not CPU.)

## Performance, 4x 2560x1440 (SSAA 16), GA2_FPS=175, vsync off, deband low (default), GL and Vulkan alternating (ABAB)

Headless gamescope `-W 2560 -H 1440 -r 175`, scratch card, `lib-j` (= HEAD without the pointer-to-copy RHI robustness commit), title 100 s, ship map 160 s,
machine **not quiet**: load average 16 to 21 at the start of each run (other agents' games; my own runs were alone except `q2-map-vk`, see below).
Presented frames per second (5 s reports, first two dropped): median / min / max, and the presenter loop's thread CPU per loop.

| scene | round | GL | Vulkan | loop thread CPU GL / Vulkan (ms) | load1 at start GL / VK |
|---|---|---|---|---|---|
| title | 1 | 174.7 / 167.2 / 174.8 | 174.6 / 168.8 / 174.8 | 0.265 / 0.315 | 16.0 / 21.0 |
| title | 2 | 174.8 / 170.2 / 174.8 | 174.8 / 174.0 / 174.8 | 0.220 / 0.270 | 19.3 / 20.8 |
| ship map | 1 | 174.8 / 82.8 / 175.1 | 174.8 / 82.3 / 174.9 | 0.230 / 0.290 | 19.1 / 17.2 |
| ship map | 2 | 174.8 / 83.3 / 175.4 | 174.8 / 63.0 / 175.0 (*) | 0.230 / 0.290 | 19.9 / 17.2 |

(*) round 2's Vulkan map run overlapped with two comparison runs of mine that I started by mistake (4x per-layer Anime4K); its minimum is not a presenter number.
In all eight runs both presenters hold the 175 cap with the median at 174.6 to 174.8 (the min of 82 to 83 on the map is the same scene change in all four map
runs: the game/GS, not the presenter), so **Vulkan equals GL on the title and the ship map; the cap, not the presenter, is the limit here** (the game runs at
100 % speed, GS and presenter loops are not the bottleneck at this load). The difference that exists is CPU: Vulkan's loop costs +0.05 ms of thread CPU
(+20 %, 0.9 % of a core at 175/s). Machine-load caveat: these are not quiet-machine numbers (baseline.md's gate was not met).


## 4. Per-layer upscaling on the RHI

`vk_present.cpp`: `serviceLayerJobs` runs the jobs of `ga2_layers` as RHI passes (the three-pack chains Clamp_Highlights + Restore_CNN_M|VL + Upscale_CNN_x2_M|VL, two
steps at 4x; `MpvChain::setTargetUsage(CopySrc)`), reads the RGBA16F result back with a fence, and finishes it with the same CPU code as the GL runner
(`ga2_present::bleedForUpscale` / `assembleUpscaled`, shared). `ga2_present::updateLayers` is the enable decision without the GL jobs. The hidden GL window no
longer runs any presenter work under the Vulkan presenter. Results are identical to GL's to 1 of 255 (2x) and 3 of 255 on 51 pixels of 36 M (4x), see section 2.
A job costs ~15 ms (2x) to ~85-105 ms (4x, wall incl. GPU and read-back) on the presenter thread, as the GL runner's blocking `glGetTexImage` did; the 6 ms budget
is checked between jobs only. Async read-back with fences is the obvious follow-up (R4).

## 5. Packaging

`ps2xRuntime/CMakeLists.txt` (`d812656`): after linking `ps2_runtime` with paraLLEl-GS the `.vkmpv` packs of `src/lib/host/present/mpv/` are copied (copy_if_different) to
`<build>/ga2/bin/shaders/anime4k-vk/` and `install(FILES ...)` puts them in `shaders/anime4k-vk`. `tools/package.py` in the port repo (untracked there, another
agent's file: **edited, not committed**) copies `<build>/ga2/bin/shaders/anime4k-vk` into the release folder next to `shaders/anime4k`; tested with a stub build in scratch: the
folder holds the 7 packs, and the presenter looks in `<app>/shaders/anime4k-vk` with `GA2_VK_MPV_DIR` unset. A missing pack logs
`[vkpresent] Anime4K: cannot load ... the filter stays bilinear` (and `per-layer upscaling: cannot load ...`); no CI file was touched.

## 6. Default switch: recommendation (not applied)

Evidence for 1 to 5: the stall is explained and fixed (pre-existing, scheduler test aid, not the presenter) and 24 / 24 soak runs pass; the text, prompts, map layer (one real
bug found and fixed), Anime4K HQ chain and per-layer upscaling match GL on real frames; per-present CPU is within +0.05 ms of GL; per-layer upscaling is on the RHI; the packs
are placed by the build and by `package.py`.

**Recommendation: make Vulkan the default presenter on Linux x86-64 with an NVIDIA GPU, keep GL as the automatic fallback (it already is: no loader, GS off, no present-capable
GPU, jitter mode, VR), and keep `GA2_PRESENTER=gl` as the escape hatch.** Conditions / what the evidence does not cover:
1. Only NVIDIA (RTX 4090, 615.x) on X11 / Xwayland (headless gamescope) was run. No RADV, no Windows, no ARM, no native Wayland: gate the default per platform (Linux NVIDIA first) and
   run the soak script once on each before widening it.
2. 8x jitter and VR stay on GL (automatic fallback). The hi-res "detail mix" is not ported (only reachable with `GA2_LAYER_UPSCALE=0`).
3. The final-picture difference to GL is prompt/text edge sub-pixel placement (max 67 of 255 on 0.1 to 0.4 % of the pixels), accepted.
4. Machine was never quiet; performance equals GL at the 175 cap, so a quiet-machine run of the baseline set (GA2_FPS above 175 or uncapped) is still the way to show headroom.
5. Per-layer upscaling jobs block the presenter thread for ~15 ms (2x) to ~100 ms (4x) per art texture, as GL did; async read-back is the follow-up (R4).
6. Package `tools/package.py` change (untracked file in the port repo) must be committed by its owner with the release work.

