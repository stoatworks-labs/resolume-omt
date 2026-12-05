# Resolume OMT

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. Both plugins have run in Resolume Arena
> 7.29 on macOS, checked end to end over real OMT by a receiver that reads a test card's frame
> counter. Windows is not built yet.

Two FFGL plugins that put [Open Media Transport](https://github.com/openmediatransport)
(OMT) into Resolume Arena and Avenue:

- **SW OMT In** — a source. Any OMT source on the network becomes a clip.
- **SW OMT Out** — an effect. Whatever it sits on (a clip, a layer, a group, the whole
  composition) goes out as an OMT source and passes through unchanged.

OMT is the open, MIT-licensed video-over-IP protocol from the vMix team. Resolume has NDI
and Syphon built in but not OMT, and its Advanced Output device list is compiled into the
app, so no plugin can add OMT there. To send Advanced Output over OMT, give a screen a
[Frame Ferret](https://github.com/stoatworks-labs/frame-ferret) virtual display as its
device (Arena lists it as an ordinary display, "Display 2" and so on) and route that to a
Frame Ferret OMT sender, or put OMT Out on the composition. Frame Ferret's virtual display is
experimental and macOS only, and arrived in
[Frame Ferret v0.3.0](https://github.com/stoatworks-labs/frame-ferret/releases/tag/v0.3.0).

The [user guide](docs/USER-GUIDE.md) covers both plugins in more detail, and what to check when a
source won't connect.

<!-- downloads:start -->

## Download

**[v0.1.0](https://github.com/stoatworks-labs/resolume-omt/releases/tag/v0.1.0)** — prebuilt for macOS. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`resolume-omt-0.1.0-macos-universal.dmg`](https://github.com/stoatworks-labs/resolume-omt/releases/download/v0.1.0/resolume-omt-0.1.0-macos-universal.dmg) | 17 MB |
| Universal (Apple Silicon + Intel) · .zip archive | [`resolume-omt-macos-universal.zip`](https://github.com/stoatworks-labs/resolume-omt/releases/latest/download/resolume-omt-macos-universal.zip) | 16 MB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/resolume-omt/releases](https://github.com/stoatworks-labs/resolume-omt/releases).

macOS builds are signed and notarised by Apple, so they open normally — no Gatekeeper warning and no quarantine step.

<!-- downloads:end -->

## Using them

Copy both bundles into `~/Documents/Resolume Arena/Extra Effects` (or Avenue's) and
restart Resolume. The macOS builds are Developer ID-signed and notarised.

### SW OMT In

| Parameter | What it does |
|---|---|
| Source | The OMT sources Resolume can see, found by DNS-SD. Picking one fills in Address. A saved source that has gone offline stays listed as "(offline)". |
| Address | The source to receive, `HOST (Name)`, or a `host:port` that discovery can't see. This is what the composition saves. |
| Fit | Fit, Fill, Stretch, or Native 1:1, when the source isn't the clip's size. |
| No Signal | Hold last frame, Transparent, or Black, after a second without frames. |
| Keep Alpha | Use the source's alpha, if it sends one. Off makes it opaque. |
| Status | What it's receiving, read-only. |

OMT In outputs straight alpha, because that is how Resolume reads a source. A sender's straight
alpha passes through as it came; a sender that flags its frames PreMultiplied has its colour
divided back out. Before v0.1.1 soft edges from an alpha source came out up to 127 levels too
dark; opaque sources are unchanged.

#### Presets in Resolume's preset menu

SW OMT In comes with four presets for Resolume's own preset menu. They set Fit, No Signal and
Keep Alpha and leave Source and the Address text alone, so applying one never changes what the
clip receives.

| Preset | Fit | No Signal | Keep Alpha |
|---|---|---|---|
| Fill Frame | Fill | Black | off |
| Keyed Overlay | Fit | Transparent | on |
| Pixel Exact | Native 1:1 | Hold last frame | on |
| Stretch Black on Loss | Stretch | Black | off |

The plugin writes them into Resolume's preset folder (`~/Documents/Resolume Arena/Presets/Sources/SW OMT In/`,
or Avenue's) the first time it is loaded in Resolume, and Resolume reads that folder at startup,
so they show from the next restart. It never overwrites or deletes a file it didn't write: a
preset you edit keeps your edit and one you delete stays deleted. It keeps a small ledger of what
it wrote in `~/Library/Application Support/Stoatworks/arena-presets/`. Outside Resolume (any
other FFGL host, `omttest`) it writes nothing. `STOATWORKS_ARENA_PRESETS=off` in Resolume's
environment turns it off.

SW OMT Out has no presets: its controls are routing (Name, Send) or properties of the job or the
content (Quality, Frame Rate, Send Alpha), so there is no look to recall.

### SW OMT Out

| Parameter | What it does |
|---|---|
| Name | The source name receivers see after the host name, `HOST (Name)`. Two OMT Outs with the same name become "Name" and "Name 2"; when the first goes, the second takes the name back, so reopening a composition keeps its OMT name. |
| Send | Off takes the source off the network. |
| Quality | Receiver decides, Low, Medium or High (VMX encoder quality). |
| Send Alpha | Send the alpha channel, un-premultiplied. |
| Frame Rate | Auto (Resolume's render rate, snapped to the nearest broadcast rate), or a fixed rate. A fixed rate paces sending: Arena renders at the display's rate, often 100 or 120 Hz, and a 60 fps source should carry 60 frames a second, not relabel 100. |
| Status | The name receivers see, size, rate, and receiver count. |

OMT Out reads the frame back asynchronously, so it costs Resolume's render thread a copy
(0.75 ms at 1080p, 1.4 ms at 4K on an M-series Mac) and adds one frame of latency. The VMX
encode (3–4 ms at 1080p) runs on its own thread.

Resolume draws each instant more than once (preview, output, thumbnails) at the same host time.
Since v0.1.1 both plugins treat a draw at the same instant as a repeat: OMT Out sends one frame
per instant and OMT In takes one frame per instant, so preview and output agree. Before, a 60 Hz
composition drawn three times went out at 140 frames a second with 238 frames sent twice, and
Auto labelled it 165 fps; now it goes out at 60.0 with none sent twice. Both plugins also put
back the OpenGL state they change (program, textures, buffers, framebuffers, viewport, blend
and the rest), so a host that leaves blending on no longer tints either plugin.

## The OMT runtime

The plugins load `libomt.dylib` and `libvmx.dylib` at run time; each bundle carries a copy
in `Contents/Frameworks`. Two plugins in one Resolume share whichever copy loaded first.
`RESOLUME_OMT_LIBRARY` points them at another build. libomt is a Native AOT .NET library,
about 18 MB, which is why the bundles are large.

Logs go to `~/Library/Logs/resolume-omt/`. `RESOLUME_OMT_VERBOSE=1` adds libomt's own log.

## Building

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DOMT_RUNTIME_DIR=$HOME/.local/lib/omt
cmake --build build
cmake --install build   # into ~/Documents/Resolume Arena/Extra Effects
```

`OMT_RUNTIME_DIR` must hold a universal `libomt.dylib` and `libvmx.dylib` (from the
[libomt releases](https://github.com/openmediatransport/libomt/releases)). The bundles are
universal (arm64 and x86_64), signed ad hoc unless `SOMT_SIGN_IDENTITY` names a
certificate.

### Testing without Resolume

`omttest` hosts both plugins in a headless OpenGL context, the way Resolume does, and
checks them against each other and a test card over real OMT:

```bash
./build/omttest            # all checks
./build/omttest --list     # their names
./build/omttest --only repeat   # one group: repeat, glstate, stall, and the rest from --list
./build/omttest --repeat 3 --ms # draw every frame 3 times, SetTime in milliseconds, as Resolume does
./build/omttest --serve "Test Card" 600        # a live 1080p60 test card
./build/omttest --probe "MAC (Arena Test)" 10  # receive one and check it
```

The probe reads the test card's frame counter, so it reports dropped, repeated and
out-of-order frames as well as colour and orientation.

### Releasing

`scripts/release.sh` builds, checks and packages a release on this Mac; AGENTS.md has the whole
recipe, including how the bundled runtime gets signed.

## Status

v0.1.1, macOS only. Both plugins have run in Resolume Arena 7.29 on macOS, and `omttest`'s 57
checks pass (43 in v0.1.0; the new repeat, GL-state and premultiplied-sender colour checks fail
on the v0.1.0 code). Arena 7.29 loaded the v0.1.1 bundles and listed and recalled In's four
presets exactly over its REST API, but no OMT sender was on the network during that check, so it
says nothing about the picture: the straight-alpha, repeat and GL-state fixes are proven in
`omttest`, not yet in Arena. Not tried in Avenue yet. Windows isn't built yet, and there's no
tally or audio.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT. libomt and libvmx are MIT, © Open Media Transport Contributors; the FFGL SDK is
BSD-3-Clause.
