# AGENTS.md: Resolume OMT

Why the code is the way it is. `CLAUDE.md` is the command reference and the layout; the user's
view is `docs/USER-GUIDE.md`. Two FFGL plugins over one OBJECT core: **SW OMT In** (`OM01`, a
source) and **SW OMT Out** (`OM02`, an effect), Open Media Transport into and out of Resolume.

## What is verified, and what is not

Keep this honest. "Compiles" is not "works", and "Arena loaded it" is not "the picture is right".

- **Run in Resolume Arena 7.29 on macOS**, both plugins, end to end over real OMT, with
  `omttest --probe` reading a test card's frame counter back, so dropped, repeated and
  out-of-order frames show up as well as colour and orientation (CLAUDE.md has the recipe through
  Arena's REST API). Saving and reopening a composition were checked there too. That run was
  v0.1.0.
- **v0.1.1 in Arena 7.29 (macOS), presets only.** Arena loaded both v0.1.1 bundles and listed and
  recalled all four SW OMT In presets exactly over REST. No OMT sender was on the network during
  that check, so it proves nothing about the picture: straight alpha, the repeat guard and the GL
  state guard are proven in `omttest` only, not yet in Arena.
- **`omttest`: 57 checks, all passing** (v0.1.1, 2026-12-05, M4 Max; 43 in v0.1.0). It hosts both
  plugins in a headless CGL context the way Resolume does and checks them against libomt itself:
  Out's pass-through, geometry, colour, order and alpha flag; In's frames, colour (straight out,
  from a straight and a PreMultiplied sender), Fit's bars, Hold and Black; the discovery loop,
  latency, unique and reclaimed names, pacing, the render-thread cost and churn; and since
  v0.1.1 `scan.construct`, `repeat`, `glstate` and `stall`. The new checks were run against the
  v0.1.0 code: `repeat`, `glstate` and `in.720p.colour` failed there (so did the existing
  `in.720a.colour`, now that it expects straight); `stall.*` and the rest of the new `in.720p.*`
  case passed on both, pinning behaviour that was already right; no old-code run of
  `scan.construct` is on record. The commit message's "each new one failing on the old code"
  overstates it. `names.about` pushes every declared default back through the setters as a
  host's instantiateGL does, which nothing else here exercises.
- **Harness flags.** `--only NAME` takes a group from `--list` (`scan names out in loop unique
  pace bench churn repeat glstate stall`). `--repeat N` draws every frame N times at one host
  time and `--ms` sends SetTime in milliseconds, both as Resolume does; the harness otherwise
  sends seconds and draws once. `stall.teardown`'s first-load case only runs under
  `--only stall`, when nothing has loaded the runtime yet.
- **Not tried:** Avenue (the presets would go to `Resolume Avenue/Presets`; never seen there),
  any Arena other than 7.29, Intel hardware (the x86_64 slices are built and `lipo`-checked,
  never run), a receiver other than libomt's own and Arena.
- **Not written:** Windows (the CMake has a Windows branch; nothing has built it), tally, audio.

## Decisions

- **libomt is loaded at run time, never linked.** Arena constructs every installed plugin at its
  startup scan, so a linked libomt would start a .NET runtime inside Resolume for everyone who has
  the plugin installed. Loading on first use keeps the scan free, and a missing runtime becomes a
  status line instead of a plugin that fails to load. Nothing starts in a constructor: discovery,
  receivers and senders start on the first ProcessOpenGL (`scan.lazy` pins it). The one exception
  is the preset installer (below): OMT In's constructor calls it, once per process, and it
  returns at once outside Arena and Avenue (`scan.construct` times the first constructors and
  checks the log folder is untouched).
- **OMT In outputs straight alpha.** Resolume reads an FFGL source's output as straight (measured
  across the fleet in Arena 7.29). Straight senders pass through; a sender flagged
  `OMTVideoFlags_PreMultiplied` is divided out (`rgb / a`, clamped, 0 where a is 0). v0.1.0
  premultiplied straight senders instead, and soft edges were up to 127 levels too dark
  (`in.720a.colour` 126, `in.720p.colour` 127 on the old code; 2 and 3 now). Out is unchanged:
  it un-premultiplies Resolume's composited texture when Send Alpha is on.
- **Repeat guard** (`source/RepeatGuard.h`, both plugins). Resolume draws each instant several
  times (preview, output, thumbnails) with SetTime repeating. A draw whose host time moved by
  less than 0.0005 (and not backwards) is a repeat; more than 8 in a row is a stopped clock and
  counts again; a host that never calls SetTime gets every draw counted. The threshold works in
  seconds or milliseconds. On a repeat Out passes the picture through and sends nothing, and In
  shows the frame the first draw took. Old vs new (`--repeat 3`): Out went out at 140.0 frames/s
  with 238 sent twice and Auto labelled 165/1, now 60.0 frames/s, 0 twice, 60/1; In showed two
  frames across one host time in 20 of 20 instants, now 0.
- **GL state guard** (`source/GLState.h`, `HostGLState`). InitGL, ProcessOpenGL and DeInitGL save
  and restore program, active unit and textures, sampler, VAO, array buffer, framebuffers,
  renderbuffer, viewport, clear colour, blend, depth/scissor/cull and colour mask. v0.1.0 leaked
  the VAO and array buffer from InitGL and the program, active texture and bound textures from
  ProcessOpenGL, and with a host that left blending on Out's pass-through was off by 196 levels
  and In's picture by 48; now nothing leaks and both are 0.
- **One runtime per process.** An image already loaded by anyone (the other bundle, another
  plugin) is reused through an `RTLD_NOLOAD` scan. Two copies do work, but opening a composition
  with an In and an Out made both bundles load libomt in the same instant, each found nothing
  loaded, and Arena ran two .NET runtimes. Loading is serialised across images with a pid-keyed
  named semaphore (a named mutex on Windows). The library is never unloaded: a Native AOT runtime
  cannot be torn down.
- **Each bundle carries its own runtime** in `Contents/Frameworks` (libomt 1.0.0.16 and libvmx,
  from the Open Media Transport binaries release, ~18 MB). Either bundle works alone.
- **Address is OMT In's source of truth; the Source menu follows it.** The menu's values are
  `sourceKey()`: an FNV-1a hash of the name folded to 23 bits, exact in a float, so a saved
  composition finds a source by name whatever order discovery lists it in. Never reorder the fixed
  entries (None = 0, Typed address = 1) or change the hash: saved compositions store it.
- **Out reads back through three PBOs** and encodes on a worker thread: the render thread pays a
  copy, not a stall, and the picture is one frame late. A fixed Frame Rate is paced on an ideal
  timeline that never runs backwards; Auto sends every rendered instant (not each repeat draw).
- **A sender that settled for "Name 2" takes its own name back** as soon as it is free.
- **The About block is last** in both plugins (`P_ABOUT_FIRST`), from `stoatworks-backend`'s
  `sync-about.py`. `source/StoatworksAbout*.h` are generated: never edit them here.

## Traps already hit

- **Arena builds a reopened composition's effects before it destroys the old ones.** Without the
  name reclaim, a composition reopened in place sent as "Name 2" from then on, and every receiver
  pointed at "Name" lost it. `out.reclaim-name` pins it.
- **Two first loads at once start two .NET runtimes.** See the semaphore above.
- **The About text line must accept its own default.** instantiateGL pushes every declared default
  through the setters and deletes the instance on the first FF_FAIL, and CFFGLPlugin's stub
  returns FF_FAIL. Every hand-driven check would still pass. `names.about` catches it (proved by
  removing the guard: it fails on Out's index 6).
- **Resolume reads a source's output as straight; In un-premultiplies a premultiplied sender.**
  v0.1.0 assumed the opposite and premultiplied straight senders, darkening soft edges by up to 127
  levels. Out still un-premultiplies Resolume's texture when Send Alpha is on. OMT's rows are top
  first: both directions flip rows in the shader.
- **Repeat draws: one send and one take per host instant.** Without the guard Out sent every
  repeat draw (140 frames/s and a 165 fps label from a 60 Hz composition drawn 3 times) and In
  showed different frames in preview and output. Resolume sends SetTime in milliseconds; the
  harness sends seconds unless `--ms`. `out.repeat` and `in.repeat` pin it.
- **Arena's Advanced Output device list is compiled in.** No plugin can add OMT to it. The README
  points at a Frame Ferret virtual display (experimental, released in Frame Ferret v0.3.0) or
  OMT Out on the composition.

## Arena presets

SW OMT In carries four Arena-native presets (Fill Frame, Keyed Overlay, Pixel Exact, Stretch Black
on Loss); OMT Out has none, because its controls are routing (Name, Send) and properties of the
job or the content (Quality, Frame Rate, Send Alpha).

- **`presets/arena.json` is the source.** The XML under `presets/arena/Sources/SW OMT In/` is
  built from it by the fleet kit, `stoatworks-backend/resolume-presets/arena_presets.py build`;
  don't hand-edit the XML. `cmake/ArenaPresets.cmake` compiles the XML into the bundle, and
  `source/ArenaPresets.*` is vendored from `stoatworks-backend/resolume-presets/cpp` (fix the
  master and re-run its `sync.sh`, never the copy here).
- **The harvest needs Source in `keep`.** Source's option list is the live discovery list, so a
  preset that stored it would pin whatever sources the harvesting machine saw. With Source in
  `keep` the presets leave Source and the Address text alone.
- **Install.** OMT In's constructor calls `installBundled`, once per process. Only in Arena or
  Avenue (by executable name) does it write to `~/Documents/Resolume <Edition>/Presets/`, which
  Resolume reads at startup, with a ledger at
  `~/Library/Application Support/Stoatworks/arena-presets/OM01-<edition>.txt`
  (`%APPDATA%\Stoatworks\arena-presets` on Windows). It never deletes and never overwrites a file it
  didn't write, keeps the user's edits and deletions, updates its own untouched files when a
  release changes them, and logs and swallows every failure. `STOATWORKS_ARENA_PRESETS=off`
  turns it off. Outside Resolume it writes nothing and logs nothing.
- **Verified:** Arena 7.29 on macOS listed and recalled all four exactly over REST (v0.1.1).

## Open issues

- **`RESOLUME_OMT_VERBOSE` hands libomt a callback into the bundle.** If Arena unloads the bundle
  while libomt (which is never unloaded) still holds that callback, its next log line calls into
  unmapped code. It is opt-in only, for chasing a fault; the user guide says not to leave it set
  in a show. Not fixed.

## Releasing

Built and packaged on this Mac, not by CI: libomt is a Native AOT library from outside the repo
(`OMT_RUNTIME_DIR`, default `~/.local/lib/omt`), and nothing here builds it.

1. Bump `project(... VERSION x.y.z` in CMakeLists.txt, and run `sync-about.py --only resolume-omt
   --apply` from `stoatworks-backend` (the About block's version fallback). Grep for the old
   version before tagging.
2. `scripts/release.sh` from the tagged commit: a universal Release build, `omttest`, `lipo` on
   both binaries AND both dylibs in each bundle, `_plugMain`, the plist version, then
   `out/release/resolume-omt-macos-universal.zip` and `resolume-omt-<x.y.z>-macos-universal.dmg`,
   each with both bundles, ATTRIBUTIONS.md and libomt's licence. Both are ad hoc on purpose.
3. `gh release create v<x.y.z>` with both files. Check the screen is unlocked and
   `xcrun notarytool history --keychain-profile notary` answers first, then kick the autosign agent
   (`launchctl kickstart gui/$(id -u)/com.stoatworks.autosign`). It signs inside out with the
   Developer ID: `rl_mac_sign` signs every `*.dylib` under `Contents/` with hardened runtime and a
   timestamp before it seals the bundle, then notarises, staples and re-uploads. Never sign the
   bundle before the dylibs.
4. `check-notarised.py --repo resolume-omt`, `gen-downloads.py --repo resolume-omt` and
   `gen-catalog-data.py --repo resolume-omt` from `stoatworks-backend`, then the website.
