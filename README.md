# ExBlend

Repairs **blend-deinterlaced telecined video** for **VapourSynth** and **AviSynth+**: material where 3:2 pulldown
was deinterlaced by blending (or vertically halved, e.g. NTSC DVD → VCD), so that every cycle of five frames holds
three good frames and two blends (`GGGBB`; PAL origin `GGGGBB`). ExBlend finds the blend pairs, recovers the
missing film frame from them and, by default, decimates back to the film rate.

This is a port of StainlessS' AviSynth plugin ExBlend v1.04 (2018,
[doom9 thread](https://forum.doom9.org/showthread.php?t=175948)). One file serves both hosts: 64-bit AviSynth+ 3.7.5
or newer and VapourSynth R55 or newer (API 4). 8–16 bit integer planar YUV and Gray.

The VapourSynth side also has `AnimDeblend` for animation blended without a fixed pattern (see below).

## How it works

For every pair of neighbouring frames *(n, n+1)* ExBlend tries to unblend the middle film frame twice
(`2·n − (n−1)` and `2·(n+1) − (n+2)`) and measures how well both candidates agree (merge delta, MD) against the
plain frame difference (FD). A blend pair shows up as an MD that is smaller than FD and smaller than the MD of the
neighbouring pairs. A sequential decision pass turns these measurements into blend indexes, with hints (no further
blend for three or four frames on either side), locking for near-static scenes and an ignore threshold.
The output frame of a blend pair is the average of both candidates; decimation drops one frame per cycle.

The decision pass needs the measurements of the whole clip, so ExBlend scans the clip once before the first frame
is delivered and keeps the measurements in a **stats file**. The stats file holds measurements, not decisions:
`pal`, `lockthresh`, `ithresh`, `fullscan`, `compat` and the override file can be changed without a new scan. A
changed clip (other frame count, size, depth or content of three sample frames) is rescanned automatically.

Dotted lines show which parameter controls which step:

```mermaid
flowchart TD
    IN["Clip or dclip"] --> SCAN["Scan: measure every<br/>pair of frames"]
    SCAN --> STATS["Measurements of<br/>the whole clip"]
    STATS --> DECIDE["Decision pass:<br/>find the blend pairs"]
    DECIDE --> DROP["Choose the frame to<br/>drop in each cycle"]
    DROP --> OUT["Copy good frames,<br/>replace blend frames"]

    P1(["dclip"]) -.-> SCAN
    P1 -.-> OUT
    P2(["statsfile"]) -.-> STATS
    P3(["pal, lockthresh, ithresh,<br/>fullscan, compat, override"]) -.-> DECIDE
    P4(["decimate"]) -.-> DROP
    P5(["disp, compub, decompix"]) -.-> OUT
```

## Usage

VapourSynth:

```python
clip = core.exblend.ExBlend(clip, statsfile="movie.exbstats")                 # repair and decimate
clip = core.exblend.ExBlend(clip, statsfile="movie.exbstats",
                            dclip=core.std.BoxBlur(clip, hradius=0, vradius=1))  # detection on a blurred clip
```

AviSynth+:

```
ExBlend(statsfile="movie.exbstats")
ExBlend(statsfile="movie.exbstats", dclip=Blur(0, 1.0))
```

Without `statsfile` the scan runs every time the script is loaded. To scan with a progress display (e.g. vspipe),
render `Scan` once, then load the script with `ExBlend`:

```python
core.exblend.Scan(clip, statsfile="movie.exbstats")   # vspipe -p scan.vpy -- ; writes the file after the last frame
```

```
ExBlendScan(statsfile="movie.exbstats")               # AviSynth+: render all frames once
```

## Functions

```
exblend.ExBlend(vnode clip[, data statsfile, vnode dclip, int pal=0, float lockthresh=1.0, float ithresh=3.0,
                int fullscan=1, int compat=0, data override, int disp=1, int compub=2, int decimate=1,
                int decompix=1, int show=0, data decfile, int decclpix=1, data logfile, int opt=-1])
exblend.Scan(vnode clip[, data statsfile, vnode dclip, int opt=-1])

ExBlend(clip clip, string "statsfile", clip "dclip", int "pal", float "lockthresh", float "ithresh",
        bool "fullscan", bool "compat", string "override", int "disp", int "compub", bool "decimate",
        int "decompix", bool "show", string "decfile", int "decclpix", string "logfile", int "opt")
ExBlendScan(clip clip, string "statsfile", clip "dclip", int "opt")
```

| Parameter | Default | Meaning |
|---|---|---|
| `statsfile` | none | File for the scan measurements; read when it belongs to the clip, otherwise (re)written. |
| `dclip` | none | Detection clip (same format, size, length and rate), e.g. denoised or vertically blurred. Detection always uses it; `compub` decides whether unblending does. |
| `pal` | 0 | 0: film origin, cycle of 5 (3 good + 2 blends). 1: PAL origin, cycle of 6. -1: automatic, see below. |
| `lockthresh` | 1.0 | 0.0–100.0. Locks onto the sequence in near-static scenes when the lock metric is at or below this value; 0 switches locking off. |
| `ithresh` | 3.0 | 0.0–100.0. A detected pair whose merge delta is above this value is ignored (protects against wrong unblends at scene changes; raise it for poor clips with many ignored pairs). |
| `fullscan` | 1 | 1: the detector evaluates every frame. 0: frames already decided by a neighbouring blend pair are skipped, as v1.04 did with `show=0`/`1`; gives slightly different decisions. |
| `compat` | 0 | 1: reproduce v1.04 exactly, including its defects (float sums, frame 0 decimation). 8-bit only. For comparisons. |
| `override` | none | Manual override file, see below. |
| `disp` | 1 | What replaces a blend frame. 0: the blend itself (from `dclip` if `compub` ≥ 1). 1: the recovered frame. 2: SRestore style, recovered frame at index 1 and the frame after the pair at index 2 (`decimate=0` only). 3: the component frame of the index (`decompix` selects it when decimating). 4: the frame next to the blend selected by `decompix` (`decimate=1` only). Non-blend frames always come from `clip`. |
| `compub` | 2 | With `dclip`: 0 unblends from `clip` only, 1 takes the blends from `dclip` and their neighbours from `clip`, 2 takes both from `dclip`. |
| `decimate` | 1 | Drops one frame per cycle (rate × 4/5 or × 5/6); frame durations are adjusted. |
| `decompix` | 1 | With `decimate=1` and `disp` 0, 3 or 4: 1 or 2 selects the first or second blend of the pair. |
| `show` | 0 | 1: marks frames from a blend pair with a block in the top left corner (blue for index 1, red for index 2). |
| `decfile` | none | Writes the output frame numbers of the recovered frames in the decimated clip, as ClipClop command file (`decclpix` = clip index, < 0 for none). |
| `logfile` | none | Writes events (new/lost sequence, locked, ignored, overrides), the blend pair ratio and one line per frame. |
| `opt` | -1 | Instruction set: -1 fastest available, 0 C++, 1 SSE2, 2 AVX2, 3 NEON. All give the same output. |

### Frame properties

`ExBlend` sets on every output frame: `ExBlendIndex` (0 none, 1/2 blend index, 3 hinted), `ExBlendFlags` (raw
decision byte, as in v1.04 XBD files), `ExBlendSource` (input frame number), `ExBlendPal` (0 film, 1 PAL; the variant used, also with `pal=-1`), `ExBlendScore` (share of cycles whose blend
pair continues one cycle later, for the variant used; below 0.5 the clip shows no clear pattern), `ExBlendMD`, `ExBlendFD` (metrics of the
pair starting at that input frame). `Scan` sets `ExBlendMD`, `ExBlendFD`, `ExBlendLD`.

### Automatic film/PAL choice

With `pal=-1` the decision pass runs for both variants. For each, the share of cycles whose blend pair continues
exactly one cycle later is measured. A variant is used when it reaches at least 0.5 and twice the value of the
other; otherwise the clip counts as undecided and film is used. On real clips the right variant scores 0.5–0.98
and the wrong one at most 0.2; clips without a clean blend pattern give 0.4 or less for both. The scores and the
choice are the first line of the log file (`AUTO: film=… PAL=… -> …`) and, in VapourSynth, an information message.
The choice holds for the whole clip; process clips that mix both in parts (`Trim`) with a fixed `pal` each.

A clip without a clear pattern (undecided with `pal=-1`, or a score below 0.5 with a fixed `pal`) gets a warning in
the log file and, in VapourSynth, a warning message. ExBlend still unblends and decimates such a clip, which damages
material that has no blend pattern (e.g. clean 25p becomes 20 fps).

### Checking a clip

The log file ends with `BlendPairs=… Ratio=… (…%)`. A clean film-origin clip gives a ratio of about 3 (4 for PAL)
with 95 % or more of the possible pairs found; below about 90 % the clip is probably not suitable (triple blends,
field blends, combing, wrong `pal`). The input must be progressive: combing looks like blends.

### Override file

One command per line, in ascending frame order; `#` starts a comment line.

```
444=h2      # frames 444 and 445: hinted (no blend)
555         # short blend pair: 554 hinted, 555 index 1, 556 index 2, 557 hinted
666=*4      # four long blend pairs from 666 on: (H12HHH) repeated, (H12HHHH) with pal=1
```

`2=*1000000` forces a clip that is known to stay in sequence, with its first pair at frame 2.

## AnimDeblend (VapourSynth)

For **animation** (cartoons, anime) blended without a fixed telecine pattern: drawings with irregular timing blended
into their neighbours, recurring blends of any period from 2 to 8 frames (with phase changes anywhere), single blends,
and fast pans in which every frame carries a faint copy of the previous one. No frame rate is needed and the frame
count stays the same: a blend frame is replaced by the drawing it mostly shows, a faint copy is subtracted.

```python
clip = core.exblend.AnimDeblend(clip, mode="both", unghost=1)
```

```
exblend.AnimDeblend(vnode clip[, float strength=1.0, data mode="anchor", int unghost=0, int fill=1, float rho=0.1,
                    float minweight=0.1, float switch=1.5, int maxgap=4, float kappa=3.0, int width=160,
                    int block=512, int overlap=128])
```

| Parameter | Default | Meaning |
|---|---|---|
| `strength` | 1.0 | 0.0–1.0. 1 replaces a blend by its dominant drawing; smaller values mix towards it. With `unghost` it scales how much of the faint copy is removed. |
| `mode` | `"anchor"` | `"anchor"`: every frame is a drawing or a blend of the drawings around it (up to `maxgap`-1 blends in a row, irregular timing). `"cadence"`: blends that recur with a period of 2–8 frames (one or two per period), plus single clear blends. `"both"`: both. |
| `unghost` | 0 | 1: a frame that shows a new drawing plus a faint copy of a neighbour at the neighbour's own position (fast pans, every frame blended) gets the copy subtracted. Frames the blend modes treat are replaced instead. |
| `fill` | 1 | Fills gaps (up to 3 frames) in a regular run of blends and extends a run by one frame, when the frame is a mix of its neighbours. |
| `rho` | 0.1 | `anchor`: how much better the blend explanation must be than copying a drawing; larger finds more (VHS sources: 0.2). |
| `minweight` | 0.1 | 0.01–0.49. Smallest share of the weaker drawing that counts as a blend. |
| `switch` | 1.5 | `cadence`: cost of starting, ending or changing a cadence; smaller accepts shorter stretches. |
| `maxgap`, `kappa` | 4, 3.0 | `anchor`: longest distance between two drawings; cost of a drawing in noise units. |
| `width` | 160 | Width of the blend analysis (luma, resized). The ghost analysis runs at 720. |
| `block`, `overlap` | 512, 128 | The analysis runs per block of frames (with `overlap` frames of context on each side) when a frame of the block is first requested; 0 analyses the whole clip at once. |

Frame properties: `AnimBlend` (0/1), `AnimBlendFrom`, `AnimBlendTo` (the two drawings), `AnimBlendWeight` (share of
`AnimBlendTo`), `AnimGhost` (0/1), `AnimGhostFrom`, `AnimGhostWeight`. Show them with `text.FrameProps`.

Limits: meant for animation only; flowing live-action motion lies between its neighbours and is easily taken for a
blend, and there is no automatic switch-off. The noise level is estimated from the quietest frame differences of the
clip, so a clip without held frames (or a short excerpt of one) detects too much. Blends of a part of the frame only
are not found. 8–16 bit integer and 32 bit float YUV and Gray. `prototype/anim_deblend.py` is the Python reference
the plugin was ported from (same decisions).

## Differences from ExBlend v1.04

- No modes. The scan replaces mode 1, the output replaces mode 2; the stats file replaces the XBD file and stores
  measurements, so parameter changes need no new scan. The scan no longer depends on the clip being freed after a
  complete pass.
- Fixed:
  - The detector summed every pixel into a 32-bit float; above 2^24 the sums lose precision, which can move decisions
    on large or high-motion frames. Sums are exact 64-bit integers now.
  - Decimation compared frame 0 with itself (difference 0) and so dropped frame 0 from the first cycle whenever the
    first cycle held no second blend index; frame 0 is never preferred now.
  - Decisions depended on `show` (with `show` ≤ 1 some frames skipped the detector). They do not depend on display
    settings now; `fullscan=0` keeps the old variant.
  - Invalid combinations (`disp=2` with decimation, `disp=4` without) are errors instead of silently using `disp=1`.
  - In a static stretch the sequence can lock onto the wrong phase (both phases look alike); a blend pair at the next
    scene cut then lies inside the hints and stays blended (a ghost of the next scene). A hinted pair with a clear blend
    signature (frame difference at least 1.0 and 20 times the merge delta) now takes over, unless the pair it replaces
    is exactly one cycle after the pair before it. Logged as `RE-PHASED`.
- `compat=1` brings back the first two behaviours and the phase lock for 8-bit comparisons with the original.
- Changed: `pal=-1` decides once for the whole clip after the scan instead of switching while frames are delivered
  (v1.04 mode 0 only); it works with decimation and does not depend on the frame order.
- Removed: mode 0 (free running), the text overlay (`show` 2–5; use the frame properties, e.g.
  `text.FrameProps`), `ver`, `revip`, log levels (`lv`, `dv`, `debug`, DebugView), YUY2.
- New: 9–16 bit (thresholds keep their 8-bit units), Gray, all chroma subsamplings, VapourSynth, frame properties,
  `#` comments in override files.

## Building

`meson setup build && ninja -C build` (Windows with MSVC: `meson setup build --vsenv -Db_vscrt=mt`), or `build.bat`
for a local MSVC build. Wheel: `pip install .`.

Tests: `test/test_exblend.py` (VapourSynth, synthetic clips with known film frames; runs in CI),
`test/test_animdeblend.py` (AnimDeblend on synthetic cartoon-like drawings with known blends and ghosts; runs in CI),
`test/core_test.cpp` (pair metrics against the v1.04 detector code, every instruction set against C++), and on Windows `test/compare_original.py`
(AviSynth+, port with `compat=true` against the original DLL: decisions, decimated frames file and every output frame)
and `test/compare_hosts.py` (VapourSynth against AviSynth+ output of the same build).

## License

GPL-2.0-or-later. Original ExBlend © 2009–2018 Stephen Jones (StainlessS), GPL.
