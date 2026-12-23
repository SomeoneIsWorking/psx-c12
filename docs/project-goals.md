# Project goals

## G001 — A faithful native/dynarec C-12 port

C-12 should run from the user's authenticated USA game image as one native/dynarec product. C-12
owns title identity, title policy, and any deliberately native overrides; psxport dynamically
translates every remaining guest instruction through its maintained, pinned Lightrec integration.

Success conditions:

- The zero-argument launcher authenticates the user-supplied game, builds, and launches without an
  offline guest translator, generated guest corpus, or maintainer-only RE dependency.
- The gameplay target offers every executable block to the JIT first and exposes no interpreter
  selector. Only the shared backend's bounded, reason-coded compilation/fetch refusal fallback is
  permitted; translated and fallback instruction/block counts remain measurable. Interpreter-only
  execution belongs to separately built diagnostics.
- Native overrides, when added, are keyed by complete runtime image identity and address and can call
  the original authenticated guest body through psxport's scoped Lightrec original-call boundary.
- The offline translator, generated corpus, static dispatcher, and static-only configuration are
  absent before dynarec implementation begins and cannot be restored as a bridge.
- The first dynamic discriminator executes `SCUS_946.66` through its first VSync return and continues
  beyond guest PC `0x800A7F90`, the first former static-dispatch miss.
- The hybrid product reaches representative interactive gameplay with correct input, timing,
  interrupts, devices, audio, rendering, and measured frame time.
- An independent emulator, binary analysis, or a separately built test target, including diagnostics,
  remains available for
  first-divergence diagnosis without retaining the static product as an oracle.

Constraints and non-goals: boot or first VSync alone is not gameplay conformance; no compatibility
static product or interpreter-first gameplay mode ships; copyrighted game bytes remain untracked.

Contributing state items: S001-S006.

## G002 — Native presentation and responsive play

The port should render an authentic C-12 scene natively while adding true widescreen and smooth
60 fps presentation without changing the authored gameplay rate.

Success conditions:

- Native picture construction derives geometry, materials, camera, and authored draw order from
  recovered title state. A guest-picture path does not substitute for the native product.
- Widescreen projects the same source geometry into a wider viewport and resolves proven culling
  boundaries; it never stretches a completed frame or selects coverage from adjacent frames.
- Temporal interpolation produces 60 fps presentation from explicitly matched source geometry,
  preserving authored simulation timing and rejecting discontinuities.
- Increased draw distance: the title's own far-clip, visibility and level-of-detail owners are found and
  extended so more authored geometry is drawn, with fog/fade moved to match; never by changing what the
  simulation sees.
- Loading work is asynchronous. Loading-only screens are absent, while logos and retained authored
  sequences support complete Start/Cross cancellation transitions.
- Physical controls, rendering, timing, audio, and progression pass representative interactive
  gameplay observations against an independent emulator/oracle.

Constraints and non-goals: faster simulation, fabricated cancellation state, and image-space
interpolation are not implementations of these outcomes.

Contributing state items: S005, S008-S011, S014, S021, S022.

## G003 — Accessible, asset-free releases

Players should launch an installable C-12 application on each intended host, select their own game
files without a terminal, and retain saves and settings in their platform's application data.

Success conditions:

- Publish asset-free Windows, macOS `.app`, Linux AppImage, Android APK, and WebAssembly/GitHub Pages
  releases with a qualified native/dynarec execution path on every claimed host architecture.
- First-run setup uses a native file picker, authenticates supported game inputs (including one
  bounded nested ZIP), and preserves the previous valid installation on every rejected selection.
- Persist saves/settings in OS user data; document reset/reselection and supply licensed assets only.
- Android uses the shared Lucent and `android-port` owners. Authored SVG touch controls drive the
  same action policy as physical input and handle multitouch, cancellation, safe areas, and a
  connected controller. Qualify rendering/audio/performance on named devices.
- Hosted CI exercises redistributable synthetic runtime and package boundaries on each applicable
  platform. Real-title gameplay/oracle qualification remains local and never uploads game bytes.

Constraints and non-goals: fallback-dominated runs, cross-compilation alone, and boot-only evidence
do not qualify platform support or a release.

Contributing state items: S007, S012-S021.

## G004 — Right-stick camera

The right analog stick turns the camera freely around Vaughan.

Why it matters: a modern pad expects the right stick to move the camera, and the original gives it
no such role.

Success conditions:

- Right stick left/right orbits the camera around the player at a rate proportional to the
  deflection; up/down raises and lowers it within the bounds the game's own camera keeps, stick up
  looking up as in modern games.
- Release leaves the camera where the player put it until the game's own follow logic takes it back.
  R3 puts it back behind the player. The original controls keep working.
- It drives the game's own camera inputs, found by RE, so collision, aiming, cuts and 60 fps
  interpolation follow on their own, and it works the same at 16:9 and 21:9.
- It is a saved setting, on by default, off under oracle comparison.

Constraints and non-goals:

- The stick is read through the port's pad owner; nothing writes host input into guest pad words.
- No detached debug free-fly camera; cutscenes and scripted shots stay as authored.

Related state: S023.

## G005 — Autosave and Continue

C-12 asks to save before each chapter's first mission and otherwise saves only at terminals in the
missions. The chapter prompt becomes an autosave, and the title menu leads with Continue.

Why it matters: a player should not lose a chapter to a skipped prompt or a missing card, and
should be one press from where they stopped.

Success conditions:

- At a chapter save point the game saves through its own save routine with no prompt, the autosave
  icon shows, and the save is kept as a host copy; the newest copy plus three backups rotate through
  psxport's one owner, and the menu can restore a backup.
- Walking up to a save terminal inside a mission autosaves the same way, once a visit, and play carries on; its action
  button still opens the screen to save by hand. Continue puts the player back at the terminal.
- A save the player makes on the card is never overwritten or touched by the autosave, and is kept as
  a copy too, so Continue loads whichever is newest.
- With a save held, the title menu leads with CONTINUE, selected, and it loads that save the way the
  game's own LOAD GAME does.
- It is a saved setting (default on), off under oracle comparison; off shows the retail prompt.

Related state: S024.

## G006 — Minimap

A small map in a corner while playing, centred on the player.

Why it matters: the game's map is a page of the inventory, so finding the way means stopping play.

Success conditions:

- It shows the game's own plan of the player's floor, his place and facing, and the save points, in the game's HUD style
  at the output's resolution, clear of the HUD at 4:3 and wider.
- It is hidden in cutscenes and menus and where the game itself has no map signal, and it moves without judder at 60 fps.
- It is a setting in the game's options, and takes no button the game uses.

Constraints and non-goals:

- Drawn from the player's disc data; no hand-drawn maps, no game art in the repository.
- It shows nothing the game keeps from the player, so no enemies.

Related state: S025.

## G007 — Third-person shooter mode

An optional mode that gives C-12 the camera and controls of a modern third-person shooter.

Why it matters: the original turns and aims as games did before two sticks were usual.

Success conditions:

- The camera sits over Vaughan's shoulder and goes where the right stick or the mouse points it; he runs relative to the view
  and faces it.
- Every weapon fires at what is under the crosshair; a button held aims closer, the triggers aim and fire.
- The visor, turrets, climbing, cutscenes and scripted shots still work, and a mission can be played through in it.
- It is a saved setting, off by default; off is the present game.

Constraints and non-goals:

- No cover system, no new levels, and no change to damage or enemies.

Related state: S026.
