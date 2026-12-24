<img src="packaging/arsandbox.svg" width="120" alt="AR sandbox" />

# ARSandbox

Augmented Reality Sandbox — a Kinect depth camera watches a box of sand, and a
projector paints a live topographic map, contour lines and a water-flow
simulation back onto it. Built on Oliver Kreylos's
[SARndbox](https://web.cs.ucdavis.edu/~okreylos/ResDev/SARndbox/) 2.8 and the
Vrui VR toolkit.

![The sandbox rendering contour lines and water](docs/images/sandbox-view.png)

*An early capture, taken without the elevation colour map (`-uhm`), which
`run-sandbox.sh` now turns on. The red corner is Vrui's tool kill zone, since
disabled.*

This repository holds the sandbox sources with local modifications, a Qt Quick
control panel, the calibration measured from this rig, and the documentation.

## Layout

| Path | Contents |
|------|----------|
| `sarndbox/` | SARndbox 2.8 sources with the changes described below |
| `control-panel/` | Qt Quick panel that drives a running sandbox |
| `config/` | Calibration and configuration for this rig |
| `docs/` | [Configuration reference](docs/configuration.md), [macOS notes](docs/macos.md), [full write-up in Croatian](docs/dokumentacija-instalacija-vrui.md), images |
| `scripts/` | Launch helper |
| `install.sh` | One-shot installer for Debian/Ubuntu |
| `packaging/` | Builds the `.deb`/`.rpm` releases (see below) |
| `website/` | SvelteKit install site, published to GitHub Pages (`npm ci && npm run dev` to work on it) |

## Installing

```bash
./install.sh
```

It installs the build dependencies, builds and installs Vrui and its Kinect
package if they are not already present, then builds the sandbox and the control
panel. Vrui is built from the author's release rather than vendored here — it is
a large toolkit with its own release cadence, and carrying a copy would mean
maintaining a fork that silently drifts.

Useful overrides: `PREFIX` (default `/usr/local`), `SRCDIR` (default `~/src`),
`JOBS`, `QT_PREFIX` if Qt lives somewhere CMake will not find. The Vrui and
Kinect downloads are checked against pinned SHA-256 digests, so only the pinned
versions (Vrui 8.0-002, Kinect 3.10) can be built.

Prefer not to build locally? Each [release](../../releases) also has packages
with the whole app — Vrui, the Kinect package, the sandbox and the control
panel — prebuilt under `/opt/arsandbox`, with `arsandbox` and `sandbox-control`
on your PATH:

| System | Install |
|--------|---------|
| Ubuntu 24.04 and newer | `sudo apt install ./arsandbox_<version>_amd64.deb` |
| Ubuntu 18.04 / 20.04, Mint 19 / 20 | `sudo apt install ./arsandbox_<version>+qt5_amd64.deb` |
| Fedora 40 and newer | `sudo dnf install ./arsandbox-<version>.x86_64.rpm` |
| Ubuntu 22.04, anything else | from source, with `./install.sh` |

Ubuntu 22.04 falls between the two `.deb`s: its library names match neither.
The packages are built by `packaging/build.sh` in CI and are not tested on
hardware.

A package hands its calibration directories to the account that installed it
through `sudo` or a graphical installer. Installed from a root shell they stay
root-owned, and the installer prints the `chown` that lets the sandbox save its
calibration.

`sandbox-control --version` prints the tag (or `git describe`) a build came
from. Worth checking on a machine that once ran `install.sh`: that leaves a
`sandbox-control` and `KinectUtil` in `/usr/local/bin`, ahead of the package's
`/usr/bin` on PATH. The `arsandbox` launcher and the sandbox's right-click
prefer the copies beside the sandbox binary, so they are not fooled, but a
panel started by hand from a terminal may be the old one.

Requirements: **Linux**, a Kinect v1 (Xbox 360), a projector above the box, and
Qt 6.4+ for the panel — or Qt 5.9+, which the panel falls back to where Qt 6 is
not packaged (Ubuntu 20.04 and older). See [macOS](#macos).

---

# Step by step

## 1. Start it

```bash
scripts/run-sandbox.sh
```

From a package, run `arsandbox` instead. Either one creates the two control
FIFOs, starts the control panel in the background with its window hidden,
applies the sandbox's Vrui tool bindings and starts the sandbox. If no Kinect is
connected, a dialog says so and nothing starts.

The sandbox opens fullscreen on the output named in `SARndboxTools.cfg`, which is
`HDMI-0` on this rig. If your projector is on another output, change
`outputName` there (`xrandr` lists the names).

On first run it will say:

```
No projector calibration yet; using the default projection.
```

That is expected — the projection is not aligned to the sand until step 5. On
every later run, once step 5 has been done once, the saved calibration is
applied automatically — no need to remember `-fpv`.

## 2. Open the control panel

**Right click** anywhere on the sandbox view. The panel's window comes up on the
**Topography** tab; its three tabs, Topography, Water and Calibration, replace
the original in-application menu. A menu drawn into the projection lands on the
sand and is painted over by the topography.

If the panel was not running, the right click starts it first. Only one panel
runs per control pipe: a second one exits straight away.

Everything else is disabled. Vrui's stock bindings put navigation on left-drag,
the scroll wheel and `q/a/d/s/w/Space`, any of which would move the projection
off the sand — a visitor leaning on the keyboard could wreck a calibrated setup.
`config/SARndboxTools.cfg` unbinds all of it.

## 3. Camera intrinsics

Open the **Calibration** tab and press **Run** next to **Depth camera
intrinsics**. It downloads the factory
calibration from the camera itself. It is specific to one camera — the file is
named after the serial number and does not transfer to another Kinect.

## 4. Base plane and sand extents

![Calibration tab with the depth image](docs/images/panel-calibration.png)

If the box has been measured before, the panel starts from that layout, ready to
re-pick single corners; press **Start over** to measure from scratch.

Press **Grab depth image** to pull the current depth frame into the panel, then:

1. Lay a **flat plate** on the sand and **drag a rectangle** over it, staying
   clear of the box walls. The plane is fitted to that region only. This is the
   part that matters: loose sand is never flat enough to be its own reference,
   and a fit to the whole depth image cannot tell the sand from the rest of the
   room.
2. Take the plate out, grab the depth image again, and **drag over the bare
   sand** to set its extents. The four corners of that rectangle become the
   box corners. To correct one by hand, **click** where it should be: the click
   replaces whichever corner it lands nearest to.
3. Press **Write BoxLayout.txt**.

Nothing is written until that last press, so a misclick costs you a retry rather
than your calibration. The previous file is kept as `.bak`. The sandbox restarts
itself right afterward — the water simulation's grid is sized from this file
once at startup and cannot be resized while running, so re-measuring the box
needs a fresh process to take effect. The panel reconnects on its own once it
comes back up.

The panel then checks the result and says so plainly:

| Check | Means |
|---|---|
| Tilt off camera axis | The camera looks nearly straight down, so a good fit is a few degrees. 15° or more is flagged: the fit probably caught a wall. |
| Corner fit residual | How far the corners lie from the fitted plane. Flagged from 3 cm. |
| Opposite side mismatch | The box is rectangular, so opposite sides should match. 5 % or more is flagged: a corner was misplaced. |

Each is a way a measurement comes out wrong while still producing a file that
loads — without them the sandbox just looks subtly off with nothing to point at.

## 5. Projector alignment

Still in the Calibration tab. Pick the projector from the dropdown — check it
against the projector's own specification, because a wrong pixel size can
produce a defective calibration that still solves: a poor fit is reported only
when the residual exceeds the threshold, so silence here is not confirmation
that the size was right. A screen rotated with `xrandr` reports its rotated
dimensions.

Press **Start**. For the first two seconds the sandbox records the bare sand
as its background — keep hands and the target out of view until the panel
says so; anything in view meanwhile becomes part of the background and can no
longer be detected there. It then switches to a straight-down view of the box
for the duration: the current 3D scan as a yellow facade, a white cross marking
where to hold the target, and — whenever the extractor is currently tracking
one — the detected disk itself drawn in blue at its measured position, tilt and
radius. The cross itself never changes colour; the blue disk is the cue.

Hold a flat circular target with a marked centre — a CD with a paper disk glued
on works — **above** the sand, facing the camera, with its centre on the cross.
It must not rest on the sand: the sand is background and is removed from the
image, and the disk with it. Hold it still, and press **Capture this point**
once the blue disk appears; each capture collects 60 readings, about two seconds.
The disk must be about the size of a CD (5 to 7.2 cm in radius) and roughly
level. If the target is lost, or more than one object looks like it, the capture
stops, says which, and can be retried without losing the earlier points.
Repeat for every point (12 by default; the **Calibration points** dropdown
offers 6 to 24), varying the height between them. A set of points
that vary in height by less than 10cm is rejected outright rather than accepted
with a good-looking residual — a projective camera cannot be recovered from
points that are all roughly in one plane, even though the fit still passes
through every one of them.

The RMS residual in projector pixels is reported at the end; that is the honest
measure of whether the capture was any good. The previous matrix is kept as
`ProjectorMatrix.dat.bak`. A poor fit is reported as such but still applied. If
the sand disappears from view, turn off **Render from the projector** and
calibrate again. Every failure reason is listed in
[docs/configuration.md](docs/configuration.md#quick-answers).

## 6. Run it

![Topography tab](docs/images/panel-topography.png)

Contour spacing and width, relief shading, and the sun direction are all live —
no restart. Relief shading only shows with `-uhs`, which `run-sandbox.sh` passes.

![Water tab](docs/images/panel-water.png)

Water speed, step budget and attenuation are live too, along with a **Drain
water** button that empties the simulated water table on demand. If the
simulation cannot keep up it says so once every few seconds and tells you which
knob to turn:

```
Water simulation is behind by 0.018 s per frame; raise waterMaxSteps
(currently 50) or lower waterTableSize in SARndbox.cfg
```

Every slider on these two tabs, and the sea level offset in the Calibration
tab, survives both closing the panel and restarting the sandbox itself — the
panel remembers its own slider positions and resends them once it reconnects,
and the sandbox separately saves the same values to `LiveSettings.cfg` so a
kiosk-style launch that never opens the panel keeps whatever was last tuned.

---

## How the two programs talk

The panel writes command lines to the FIFO the sandbox already parses, and the
sandbox reports state back on a second FIFO at the same path with `.status`
appended. `run-sandbox.sh` creates both; the sandbox creates them itself if
missing.

So the panel shows the sandbox's real state, not merely what it last sent — the
frame rate and pause toggle follow changes made anywhere. Status is pushed twice
a second, so a panel started late is correct as soon as it connects, and one that
goes quiet for a few seconds is reported as disconnected.

Either program can be restarted independently. The sandbox ignores `SIGPIPE` and
treats a missing panel as normal, so closing the panel cannot disturb a running
sandbox.

Every calibration file the sandbox writes is also copied to `config/`
(`calibrationMirrorDir` in `SARndbox.cfg`), so the tracked copy cannot fall
behind the one the running binary reads.

Every configuration and calibration file either program touches, where it lives
and which of them get written back: [docs/configuration.md](docs/configuration.md).

---

## Changes to SARndbox

**Anti-aliased contour lines.** The stock shader made a binary decision and wrote
opaque black, producing hard one-pixel aliased lines, and used a checkerboard
parity term that stippled shallow-slope contours into dashes. It now measures the
screen-space distance to the nearest contour and converts it to coverage, using
an elevation gradient computed analytically from the four corner samples it
already fetched. Adds index contours and fades lines where they crowd together,
which also removes a black smear on steep walls and a spurious ring at the edge
of the sand.

**Calibration moved into the application.** RawKinectViewer's two tools — fitting
a plane to a selected region, and extracting 3D positions by clicking — are now
in the sandbox and driven from the panel, along with the projector calibration
ported from `CalibrateProjector`. The external tools are still there if you want
them.

**Relief shading works.** The fixed light source upstream left disabled is now
created when hill shading is on, aimed from a configurable azimuth and elevation
(default 315°/45°, the cartographic convention). Shading is a partial blend
toward the lit colour rather than full Lambertian, so the elevation colour map
keeps its saturation. Surface normals use a ±2 pixel central difference instead
of ±1, which was a high-pass filter on residual depth noise and the main cause of
shading speckle.

**Fixed a buffer overflow.** `SurfaceRenderer::DataItem::heightMapShaderUniforms`
was sized 16 but received 17 uniform locations when the colour map, contour
lines, dipping bed, hill shading and water table were all enabled, overwriting
the adjacent shader-rebuild counter.

**Water grid fitted to the box.** The box first measured 69.64 × 87.43 cm, where
the stock 640×480 grid gave cells 1.67× longer along one axis. `waterTableSize`
is now 512×414, which gives square cells for the box as currently measured,
132.64 × 107.32 cm, at 0.69× the work of the stock grid. It does not follow the
box by itself: recompute it in `SARndbox.cfg` after re-measuring, as height =
width × box height / box width.

**Depth filter retuned** — 15 averaging slots instead of 30, halving latency from
about 1.0 s to 0.5 s.

**Live control** of contour width, relief strength, sun direction, pause and the
whole calibration flow, over the control pipe.

**Calibration shows what it sees.** Projector alignment switches the display to
a straight-down scan of the sand — the live 3D point cloud as a yellow facade,
the target cross in white, and the disk the extractor is currently tracking in
blue at its measured position, tilt and radius. The background is removed for
the duration, and a capture whose points are too close to coplanar is
rejected rather than silently producing a matrix that fits every tie point but
is wrong everywhere else.

**Calibration survives a restart.** A saved `ProjectorMatrix.dat` is applied
automatically on startup — no more remembering `-fpv`. Re-measuring the base
plane restarts the process automatically too, since the water simulation's grid
is sized from it once at startup and cannot be resized in place.

**Live settings persist**, both in the panel (a restart resends whatever the
sliders were last set to) and in the sandbox itself (a new `LiveSettings.cfg`,
so a kiosk launch that never opens the panel keeps its tuning too). The sea
level offset persists the same way, and a **Drain water** button was added.

**Projector capture hardened.** The background is recorded before the target is
accepted, each point is 60 readings instead of one, objects outside the measured
box are ignored, and a frame with two candidate disks is discarded rather than
guessed at. Failures now reach the panel with a reason, and pressing **Start** in
a panel restarted mid-calibration resumes at the current point.

Full detail, in Croatian, in [docs/dokumentacija-instalacija-vrui.md](docs/dokumentacija-instalacija-vrui.md).

---

## Tuning

Three shader files are watched at runtime — `SurfaceAddContourLines.fs`,
`SurfaceIlluminate.fs` and `SurfaceAddWaterColor.fs`. Editing one takes effect in
the running sandbox with no rebuild and no restart, and a syntax error leaves the
previous shader in place rather than crashing.

---

## macOS

**The sandbox requires Linux. The control panel builds and runs on both.**

Vrui's macOS path exists but is X11-only and unmaintained since about 2017, with
several hard build errors in the 8.0 Darwin path; fullscreen onto a projector
through XQuartz is unreliable, and the Kinect's isochronous transfers are
libusb's least dependable macOS route. The OpenGL requirements would actually be
met by the legacy 2.1 profile, but that only gets to the starting line.

The release workflow no longer builds `sandbox-control` for macOS; build it
yourself from `control-panel/` with CMake and Qt 6 if you need it there.
Reasoning and evidence: [docs/macos.md](docs/macos.md).

---

## Licence

SARndbox, including the changes made to it here, and Vrui are GPL v2; see
`sarndbox/COPYING`. The rest of this repository, including the control panel, is
MIT; see [LICENSE](LICENSE).
