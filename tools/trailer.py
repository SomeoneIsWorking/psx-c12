#!/usr/bin/env python3
"""Films the takes of the C-12 trailer (plan 0011) with psxport's `tools/port/film.py`.

    python3 tools/trailer.py                    every take, to scratch/film/takes/<name>.mov
    python3 tools/trailer.py wide_43 ...        only these takes
    python3 tools/trailer.py --list
    python3 tools/trailer.py --size 960x540 --out scratch/film/trial touch      a trial

It needs a build in build/agent, the disc (PSXPORT_DISC), ffmpeg and a display; the workspace's `ally.py run` gives
all of them. A *moment* is a place reached by a warp and some presses, saved as a state; a *take* loads its moment, so
two takes of one moment differ only in their settings. Takes with the same `pair` are filmed again until Vaughan ends
where the first one's did. Moments are kept in scratch/film/moments and made again when the build refuses them.

The game's own Music and Speech volumes are 0, its effects are kept.
"""

from __future__ import annotations

import argparse
import os
import socket
import subprocess
import sys
import time
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "external/psxport/tools/port"))

import film as filming  # noqa: E402
from film import Film  # noqa: E402

FILMS = ROOT / "scratch/film"
SETTINGS = {"aspect": "1", "fps60": "1", "ires": "0"}  # 16:9, 60 fps, the highest resolution
AT_START = ("aspect", "fps60", "touch_controls")  # read when the game starts: a take that changes one gets a run of its own
QUIET = {"PSXPORT_C12_MUSIC": "0", "PSXPORT_C12_SPEECH": "0"}
# The game's words (c12-decomp config/symbols): 3 in a mission, 0 while it is played, and Vaughan's object.
SCENE_STATE, GAME_MODE, PLAYER = 0x800F1B40, 0x800F1B4C, 0x800F05CC
PORT = 6130
SETTLE = 4  # game frames between loading a moment and the first picture

Event = tuple[int, str]


@dataclass(frozen=True)
class Moment:
    mission: int
    prepare: tuple[Event, ...] = ()  # commands at a game frame after the arrival
    wait: int = 60  # game frames after the last of them


@dataclass(frozen=True)
class Take:
    moment: str
    pictures: int
    events: tuple[Event, ...] = ()
    settings: Mapping[str, str] = field(default_factory=dict)
    pair: str = ""
    alone: bool = False  # leaves a menu or the touch buttons up: a run of its own
    fast: bool = False  # at three times the speed, where the game shows 90 pictures a second


def hold(button: str, first: int, last: int) -> tuple[Event, ...]:
    return ((first, f"press {button}"), (last, f"release {button}"))


def taps(button: str, *at: int) -> tuple[Event, ...]:
    return tuple((when, f"tap {button} 6") for when in at)


def keys(*presses: tuple[int, str]) -> tuple[Event, ...]:
    return tuple((at, f"key {name} tap") for at, name in presses)


def look(first: int, last: int, x: int, y: int = 0) -> tuple[Event, ...]:
    """The right stick."""
    return ((first, f"gamepad axis rightx {x}"), (first, f"gamepad axis righty {y}"), (last, "gamepad axis rightx 0"), (last, "gamepad axis righty 0"))


def controls(action: int) -> tuple[Event, ...]:
    """Options, its fourth row Controls, and T for the action `action` rows down."""
    events = [(20, "escape"), (80, "down"), (96, "down"), (112, "down"), (136, "return")]
    now = 180
    events += [(now + 12 * row, "down") for row in range(action)]
    now += 12 * action
    return keys(*events, (now + 20, "return"), (now + 70, "t"))


def thumb(place: str, *at: int) -> tuple[Event, ...]:
    return tuple((when, f"touch 1 tap {place} 8") for when in at)


NARROW, FIELDS_30, NATIVE, TOUCH = {"aspect": "0"}, {"fps60": "0"}, {"ires": "1"}, {"touch_controls": "1"}
VANILLA = {"PSXPORT_C12_VIEW_DISTANCE": "0"}

SKIP = tuple((at, "tap x 6") for at in (10, 60, 110))  # a mission's opening scene
HERE = (*SKIP, (260, "stop"))
MOMENTS = {
    "street": Moment(0, HERE),
    "tunnel": Moment(2, HERE),
    "court": Moment(6, HERE),
    "tank": Moment(10, HERE),
    "road": Moment(11, HERE),
    "gate": Moment(15, HERE),
    "core": Moment(18, HERE),
}

RUN = (*hold("up", 6, 330), *taps("x", 120, 140, 160, 250, 270))
TURN = (*hold("up", 6, 330), *look(60, 130, 16000), *look(190, 290, -16000), *taps("x", 140, 160, 300))
ROUND = look(10, 330, 18000)
DETOUR = ((10, "key f5 tap"), *hold("up", 40, 290), *taps("x", 100, 124, 200, 220), (300, "key f9 tap"), *hold("up", 340, 460))
# Three of its pictures are one of the take.
FAR = (*hold("up", 6, 720), *look(200, 300, 12000), *look(420, 520, -12000), *taps("x", *range(130, 700, 90)))
FAST = ((2, "key 53 down"), *((round(at / 3) + 4, line) for at, line in FAR), (238, "key 53 up"))
# The buttons in a 1920x1080 picture (game/runtime/controls.cpp).
FIRE, SWORD, SHIELD = "1665 743", "1470 510", "1368 715"
FINGERS = ((2, "touch 0 tap 330 780"), (30, "touch 0 down 330 780"), (34, "touch 0 move 330 730"), (38, "touch 0 move 330 670"),
           *thumb(FIRE, 90, 112), (150, "touch 2 down 1150 420"),
           *((152 + 2 * step, f"touch 2 move {1150 - 12 * step} 420") for step in range(1, 26)), (205, "touch 2 up 850 420"),
           *thumb(SWORD, 225), *thumb(SHIELD, 270), (322, "touch 0 up 330 670"))

TAKES = {
    # Widescreen, the gauges at the sides
    "wide_43": Take("street", 340, RUN, NARROW, "wide"),
    "wide_169": Take("street", 340, RUN, pair="wide"),
    "wide2_43": Take("court", 340, RUN, NARROW, "wide2"),
    "wide2_169": Take("court", 340, RUN, pair="wide2"),
    "fps_30": Take("tank", 340, TURN, FIELDS_30, "tank"),
    "fps_60": Take("tank", 340, TURN, pair="tank"),
    # The original's resolution and the highest
    "sharp_native": Take("gate", 340, RUN, NATIVE, "sharp"),
    "sharp": Take("gate", 340, RUN, pair="sharp"),
    # Draw distance: the original's and Far, the default
    "distance_vanilla": Take("street", 340, ROUND, VANILLA, "distance"),
    "distance_far": Take("street", 340, ROUND, pair="distance"),
    "distance2_vanilla": Take("road", 340, ROUND, VANILLA, "distance2"),
    "distance2_far": Take("road", 340, ROUND, pair="distance2"),
    # The right-stick camera
    "camera": Take("court", 420, look(10, 400, 15000)),
    # Options, then a key changed
    "options": Take("street", 520, controls(8), alone=True),
    "touch": Take("street", 330, FINGERS, TOUCH, alone=True),
    "quick": Take("tank", 470, DETOUR),
    "speed": Take("tank", 240, FAST, fast=True),
    # End cards
    "end_street": Take("street", 420),
    "end_road": Take("road", 420),
    "end_core": Take("core", 420),
    "end_tunnel": Take("tunnel", 420),
}


def run_of(name: str) -> tuple[str, tuple[tuple[str, str], ...]]:
    """What two takes must share to be filmed in one run."""
    take = TAKES[name]
    return (name if take.alone else "",
            tuple((key, take.settings[key]) for key in AT_START if key in take.settings))


class Set:
    """One run."""

    ends: dict[str, str] = {}  # by pair

    def __init__(self, start: Mapping[str, str], out: Path, size: tuple[int, int]) -> None:
        self.takes = out
        self.scale = size[0] / 1920
        self.half = start.get("fps60") == "0"  # the game shows 30 pictures a second
        with socket.socket() as probe:  # another game would take the commands
            if probe.connect_ex(("127.0.0.1", PORT)) == 0:
                raise RuntimeError(f"port {PORT} is in use")
        name = "-".join(["c12", *(f"{key}{value}" for key, value in start.items())])
        self.film = Film(ROOT / "build/agent/bin/c12_port", FILMS / "runs" / name, disc=os.environ["PSXPORT_DISC"],
                         settings={**SETTINGS, **start}, size=size, port=PORT, environment=QUIET)

    def _step(self, frames: int) -> None:
        """So many game frames of a paused game."""
        end = self.film.client.frame() + frames
        if frames > 0:
            self.film.send(f"step {frames}")
        limit = time.monotonic() + 60 + frames / 10
        while self.film.client.frame() < end:
            if time.monotonic() > limit:
                raise RuntimeError(f"{frames} game frames do not end")
            time.sleep(0.005)

    def _release(self) -> None:
        for button in ("left", "right", "up", "down", "x", "o", "sq", "t", "r1", "r2", "l1", "l2"):
            self.film.send(f"release {button}")

    def playing(self) -> bool:
        word = self.film.client.word
        return word(SCENE_STATE) == 3 and word(GAME_MODE) == 0 and word(PLAYER) != 0

    def _play(self) -> None:
        """Through menus, story text and films (Cross and Start) until the game has been played for a while."""
        played = 0
        for turn in range(900):
            played = played + 1 if self.playing() else 0
            if played == 25:
                return
            if not played:
                self.film.send("tap x" if turn % 4 else "tap start")
            self.film.wait(20)
        raise RuntimeError("the mission did not begin")

    def _arrive(self, mission: int) -> None:
        self.film.send("play")
        self._play()  # a warp starts from a mission: a new game's first
        if "ok" not in (reply := self.film.send(f"warp {mission}")):
            raise RuntimeError(reply)
        self.film.wait(60)
        self._play()

    def reach(self, name: str) -> Path:
        moment, path = MOMENTS[name], FILMS / "moments" / f"{name}.state"
        path.parent.mkdir(parents=True, exist_ok=True)
        self.film.send("pause")
        if path.exists() and "loaded" in self.film.send(f"state load {path}"):
            return path
        self._arrive(moment.mission)
        self.film.send("pause")
        now = 0
        for at, command in moment.prepare:
            self._step(at - now)
            now = at
            self._release() if command == "stop" else self.film.send(command)
        self._release()
        self._step(moment.wait)
        print(f"[trailer] {name}: {self.film.send(f'state save {path}')}", flush=True)
        return path

    def _placed(self, command: str) -> str:
        """A touch given for 1920x1080, at this film's size."""
        words = command.split()
        if words[0] == "touch":
            words[3:5] = [str(round(int(word) * self.scale)) for word in words[3:5]]
        return " ".join(words)

    def _film(self, name: str, take: Take) -> Path:
        rate = 90 if take.fast else 30 if self.half else 60
        filming.FPS = rate
        events = ((0, "play"), *take.events, (take.pictures, "pause"))
        path = self.film.take(name, take.pictures * rate // 60, [(at * rate // 60, self._placed(command)) for at, command in events])
        if rate != 60:  # so that every take has 60 a second
            single = path.rename(path.with_suffix(".single.mov"))
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(single), "-vf", "fps=60", "-c:v", "libx264", "-preset",
                            "veryfast", "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(path)], check=True)
            single.unlink()
        return path

    def take(self, name: str) -> None:
        take = TAKES[name]
        state = self.reach(take.moment)
        options = {option: value for option, value in take.settings.items() if option not in (*AT_START, "ires")}
        for _ in range(6):
            self.film.send(f"setires {take.settings.get('ires', SETTINGS['ires'])}")
            self.film.send("pause")
            for option, value in options.items():
                self.film.send(f"cvar {option} {value}")
            self.film.send(f"state load {state}")
            self._step(SETTLE)  # the picture that stood before the load is gone
            path = self._film(name, take)
            end = self.film.send(f"r {self.film.client.word(PLAYER):08X} 64")
            self._release()
            print(f"[trailer] {name}: ends at {end}", flush=True)
            if not take.pair or self.ends.setdefault(take.pair, end) == end:
                break
        else:
            print(f"[trailer] {name}: never ended where the first of its pair did", flush=True)
        for option in options:
            self.film.send(f"cvar {option}")
        path.replace(self.takes / path.name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--out", type=Path, default=FILMS / "takes")
    parser.add_argument("--size", default="1920x1080", help="a smaller one for a trial")
    options = parser.parse_args()
    wanted = options.takes or list(TAKES)
    if unknown := [name for name in wanted if name not in TAKES]:
        parser.error(f"no such take: {', '.join(unknown)}")
    if options.list:
        for name in wanted:
            print(f"{name:20} {TAKES[name].pictures / 60:4.1f} s  {TAKES[name].moment}")
        return 0
    width, height = map(int, options.size.split("x"))
    options.out.mkdir(parents=True, exist_ok=True)
    for run in sorted({run_of(name) for name in wanted}):
        _, start = run
        with (stage := Set(dict(start), options.out.resolve(), (width, height))).film:
            stage.film.wait(400)
            for name in wanted:
                if run_of(name) == run:
                    stage.take(name)
    return 0


if __name__ == "__main__":
    sys.exit(main())
