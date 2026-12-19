import argparse
import fcntl
import json
import os
import subprocess
import time
import sys
from pathlib import Path

from hhd.controller.lib.hid import Device, enumerate as hid_enumerate
from hhd.device.rog_ally.hid import RgbCallback


MODE_MAP = {
    "off": "disable",
    "solid": "solid",
    "pulse": "blinking",
    "cycle": "rainbow",
    "rainbow": "spiral",
}
SIDE_MAP = {"all": "main", "left": "left", "right": "right"}
LED_BRIGHTNESS = Path("/sys/class/leds/asus::kbd_backlight/brightness")
DESIRED_BRIGHTNESS = Path.home() / ".config/rog-ally-rgb/desired-brightness"


def parse_color(value: str) -> tuple[int, int, int]:
    value = value.strip().lstrip("#")
    if len(value) != 6:
        raise argparse.ArgumentTypeError("color must be a 6-digit RGB hex value")
    try:
        return tuple(int(value[i : i + 2], 16) for i in (0, 2, 4))
    except ValueError as exc:
        raise argparse.ArgumentTypeError("color must contain only hex digits") from exc


def find_ally_rgb_path() -> bytes:
    devices = hid_enumerate(0x0B05, 0x1ABE)
    matches = [
        dev
        for dev in devices
        if dev.get("usage_page") == 0xFF31 and dev.get("usage") == 0x0080
    ]
    if not matches:
        raise RuntimeError("ROG Ally RGB HID interface 0b05:1abe was not found")
    return matches[0]["path"]


CONFIG = DESIRED_BRIGHTNESS.parent
PROFILE = CONFIG / "profile.json"
DISABLED = CONFIG / "screen-sync-disabled"
RUNTIME = Path(os.environ.get("XDG_RUNTIME_DIR", f"/run/user/{os.getuid()}"))
MUTED = RUNTIME / "rog-ally-rgb-screen-muted"
LEVELS = {"off": 0, "low": 1, "medium": 2, "high": 3}
SIDES = ("left", "right")


def save(path, text):
    tmp = path.with_suffix(path.suffix + ".new")
    tmp.write_text(text, encoding="ascii")
    tmp.replace(path)


def profile():
    try:
        data = json.loads(PROFILE.read_text())
        if data["brightness"] not in LEVELS:
            raise ValueError("brightness")
        for side, entry in data["sides"].items():
            if (side not in SIDES or entry["mode"] not in MODE_MAP
                    or len(entry["color"]) != 3
                    or not all(type(c) is int and 0 <= c <= 255 for c in entry["color"])):
                raise ValueError("invalid RGB profile")
        return data
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        return {"brightness": "off", "sides": {}}


def event(side, mode, color):
    red, green, blue = (0, 0, 0) if mode == "off" else color
    return dict(type="led", code=SIDE_MAP[side], mode=MODE_MAP[mode],
                red=red, green=green, blue=blue, brightness=1.0, speed=0.5)


def program(brightness, events):
    with Device(path=find_ally_rgb_path()) as device:
        callback = RgbCallback(brightness)
        callback.prev_mode = "force-apply-off"
        callback(device, events)
    LED_BRIGHTNESS.write_text(f"{LEVELS[brightness]}\n", encoding="ascii")


def restore(p):
    left, right = (p["sides"][side] for side in SIDES)
    if left == right:
        commands = [event("all", left["mode"], left["color"])]
    else:
        commands = [event(side, p["sides"][side]["mode"], p["sides"][side]["color"])
                    for side in SIDES]
    program(p["brightness"], commands)


def display_power():
    try:
        out = subprocess.run(["xset", "q"], check=True, capture_output=True,
                             text=True, timeout=2, env={**os.environ, "LC_ALL": "C"}).stdout
        return next((line.split()[-1] for line in out.splitlines()
                     if line.strip().startswith("Monitor is ")), None)
    except (OSError, subprocess.SubprocessError):
        return None


def lock():
    f = (RUNTIME / "rog-ally-rgb-hardware.lock").open("a")
    fcntl.flock(f, fcntl.LOCK_EX)
    return f


def sync(power):
    with lock():
        p = profile()
        if set(p["sides"]) != set(SIDES):
            return
        if DISABLED.exists() or power == "On":
            if MUTED.exists():
                restore(p)
                MUTED.unlink()
                print("screen sync: profile restored", flush=True)
        elif power in {"Off", "Suspend", "Standby"} and p["brightness"] != "off":
            if not MUTED.exists() or MUTED.read_text().strip() != "muted" or LED_BRIGHTNESS.read_text().strip() != "0":
                # Leave a restore marker even if the HID or sysfs write fails.
                save(MUTED, "pending\n")
                program("off", [event("all", "off", (0, 0, 0))])
                save(MUTED, "muted\n")
                print(f"screen sync: {power}, rings muted", flush=True)


def watch():
    with (RUNTIME / "rog-ally-rgb-watcher.lock").open("a") as watcher:
        try:
            fcntl.flock(watcher, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            return 0
        failures = 0
        while True:
            power = display_power()
            if power is None:
                failures += 1
                if failures >= 5:
                    return 0
            else:
                failures = 0
                try:
                    sync(power)
                except Exception as exc:
                    print(f"screen sync: {exc}", file=sys.stderr, flush=True)
                    time.sleep(4)
            time.sleep(1)


def main() -> int:
    if sys.argv[1:] == ["--watch-screen"]:
        return watch()
    parser = argparse.ArgumentParser(description="Control ROG Ally joystick RGB rings")
    parser.add_argument("mode", choices=MODE_MAP, help="lighting effect")
    parser.add_argument("color", nargs="?", default="ffffff", type=parse_color)
    parser.add_argument("--side", choices=SIDE_MAP, default="all")
    parser.add_argument("--brightness", choices=("low", "medium", "high"), default="high")
    args = parser.parse_args()

    red, green, blue = args.color
    command = event(args.side, args.mode, args.color)
    effective_brightness = "off" if args.mode == "off" else args.brightness
    CONFIG.mkdir(parents=True, exist_ok=True)
    with lock():
        p = profile()
        if MUTED.exists() and set(p["sides"]) == set(SIDES):
            restore(p)
            MUTED.unlink()
        program(effective_brightness, [command])
        entry = {"mode": args.mode, "color": list(args.color)}
        for side in SIDES if args.side == "all" else (args.side,):
            p["sides"][side] = entry
        p["brightness"] = effective_brightness
        save(PROFILE, json.dumps(p))
        save(DESIRED_BRIGHTNESS, f"{LEVELS[effective_brightness]}\n")

    print(
        f"ROG Ally RGB: mode={args.mode} side={args.side} "
        f"color=#{red:02x}{green:02x}{blue:02x} brightness={effective_brightness}"
    )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"rog-ally-rgb: {exc}", file=sys.stderr)
        raise SystemExit(1)
