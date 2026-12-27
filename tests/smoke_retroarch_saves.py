#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Runs inside the shared build environment (tests/run_smoke_retroarch_saves.sh): the real, patched RetroArch of one
chip (CHIP=rk3326 or h700) with null video and audio, the chip's real settings, and a core whose save RAM is as large
as the game has used (ra_saves/saves_core.c). A save file longer than the core's save RAM keeps its rest
(0015-save-file-never-cut-short.patch) at the exit, by the SAVE_FILES command, by the autosave and in the two exit saves
of the menu, compressed or not; any other save is the core's bytes alone."""
import os
import signal
import socket
import struct
import subprocess
import sys
import time
import zlib

CHIP = os.environ.get("CHIP", "rk3326")
BUILT, FILES = ("h700-retroarch", "h700") if CHIP == "h700" else ("retroarch", "rk3326")
RA = f"/repo/out/{BUILT}/retroarch"
CONF = f"/repo/out/frontend-files/{FILES}/overlay/frontend/paperplane"
W = "/tmp/rasaves"
SRM, RTC = "/mnt/games/Saves/test.srm", "/mnt/games/Saves/test.rtc"
STATE = "/mnt/games/PaperPlane/resume/game.state"
FRAME = W + "/frame"
KB = 1024
PACKED, PLAIN = 'save_file_compression = "true"\n', 'save_file_compression = "false"\n'
failed = 0


def check(what, good, why=""):
    global failed
    failed += not good
    print(f"{'OK  ' if good else 'FAIL'} {what}{'' if good else ': ' + why}", flush=True)


def put(path, data):
    with open(path, "wb") as f:
        f.write(data)


def get(path):
    try:
        with open(path, "rb") as f:
            return f.read()
    except FileNotFoundError:
        return None


def rzip(data):
    """RetroArch's RZIP file of one chunk."""
    z = zlib.compress(data)
    return b"#RZIPv\x01#" + struct.pack("<IQI", 131072, len(data), len(z)) + z


def unrzip(data):
    if not data or len(data) < 20 or data[:8] != b"#RZIPv\x01#":
        return None
    size, out, at = struct.unpack("<Q", data[12:20])[0], b"", 20
    try:
        while at < len(data):
            n = struct.unpack("<I", data[at:at + 4])[0]
            out += zlib.decompress(data[at + 4:at + 4 + n])
            at += 4 + n
    except (struct.error, zlib.error):
        return None
    return out if len(out) == size else None


def content(data):
    return unrzip(data) or data


def wait_for(ra, seen):
    """Until seen() is true: false when RetroArch ends first."""
    end = time.monotonic() + 60  # hang guard
    while not seen():
        if ra.poll() is not None or time.monotonic() > end:
            return bool(seen())
        time.sleep(0.02)
    return True


def command(text):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.settimeout(30)  # hang guard
        s.sendto(text.encode(), ("127.0.0.1", 55355))
        return s.recv(64)


def play(sizes, write, how="exit", settings="", clock=0):
    """One session of the test core, ended the way how says. Returns RetroArch's log."""
    put(W + "/append", ('video_driver = "null"\nvideo_context_driver = ""\naudio_driver = "null"\n'
                        'network_cmd_enable = "true"\nautosave_interval = "%d"\n' % (how == "autosave")
                        + settings).encode())
    env = dict(os.environ, SAVES_SIZE="%d %d" % sizes, SAVES_WRITE=str(write), SAVES_BYTE="n", SAVES_CLOCK=str(clock),
               PAPERPLANE_RUN=W + "/run")
    if how == "game switcher":
        env["PP_SWITCHER_FRAME"] = FRAME
    log = W + "/log"
    before = get(SRM)
    with open(log, "wb") as f:
        ra = subprocess.Popen([RA, "--verbose", "--config", W + "/retroarch.cfg", "--appendconfig",
                               f"{CONF}/retroarch-protected.cfg|{W}/append", "-L", W + "/saves_libretro.so",
                               W + "/test.sav"], stdout=f, stderr=f, env=env)
    try:
        if not wait_for(ra, lambda: b"SAVES played" in get(log)):
            print(get(log)[-2000:].decode("latin-1"))
            sys.exit(f"RA-SAVES-SMOKE-FAILED {CHIP}: the game did not start")
        if how == "command":
            check("SAVE_FILES answered", command("SAVE_FILES").startswith(b"OK"))
            ra.kill()
        elif how == "autosave":
            # The file is emptied, then written: whole once it holds as much as the old one or the core.
            wait_for(ra, lambda: get(SRM) != before and len(content(get(SRM))) in (len(content(before)), sizes[0]))
            ra.kill()
        else:
            if how == "resume request":
                put(W + "/run/resume-request", (STATE + "\n").encode())
            ra.send_signal(signal.SIGTERM)
        ra.wait(60)  # hang guard
    finally:
        if ra.poll() is None:
            ra.kill()
            ra.wait()
    return get(log).decode("latin-1")


def same(what, want, got=None):
    got = get(SRM) if got is None else got
    check(what, got == want, f"{len(got) if got is not None else 'no'} bytes for {len(want)}" if got is None or
          len(got) != len(want) else "other bytes")


def fresh(srm=None, rtc=None):
    for path, data in ((SRM, srm), (RTC, rtc), (STATE, None), (FRAME, None)):
        if os.path.exists(path):
            os.remove(path)
        if data is not None:
            put(path, data)


def main():
    for d in (W + "/run", "/mnt/games/Saves", "/mnt/games/States", os.path.dirname(STATE), "/mnt/games/Bios"):
        os.makedirs(d, exist_ok=True)
    put(W + "/retroarch.cfg", get(CONF + "/retroarch.cfg"))
    put(W + "/test.sav", b"game")
    subprocess.run(["gcc", "-O1", "-shared", "-fPIC", "-o", W + "/saves_libretro.so", "/repo/tests/ra_saves/saves_core.c"],
                   check=True)

    small, eeprom, flash = 512, 8 * KB, 128 * KB
    old = b"o" * eeprom
    kept = b"n" * 16 + old[16:]

    fresh()
    log = play((eeprom, small), 16)
    same("a first save is the core's bytes", b"n" * 16 + b"\xff" * (small - 16))
    check("a first save looks for no rest", "its rest is kept" not in log)
    fresh(old)
    log = play((eeprom, eeprom), 16)
    same("an equal save is the core's bytes", kept)
    check("an equal save looks for no rest", "its rest is kept" not in log)
    fresh(old[:small])
    play((eeprom, eeprom), 1024)
    same("a longer save is the core's bytes", b"n" * 1024 + b"\xff" * (eeprom - 1024))

    for how in ("exit", "command", "autosave", "game switcher", "resume request"):
        fresh(old)
        play((small if how == "autosave" else eeprom, small), 16, how)
        same(f"{how}: 8 KB stay when the core reports 512 bytes", kept)
        if how in ("game switcher", "resume request"):
            check(f"{how}: the exit save was made",
                  os.path.exists(STATE if how == "resume request" else "/mnt/games/States/test.state.auto"))
    fresh(b"o" * flash)
    play((flash, flash // 2), 16)
    same("128 KB stay when the core reports 64 KB", b"n" * 16 + b"o" * (flash - 16))

    for how in ("exit", "autosave"):
        fresh(rzip(old))
        play((small if how == "autosave" else eeprom, small), 16, how, PACKED)
        same(f"{how}: a compressed save keeps its rest", kept, unrzip(get(SRM)) or b"")
    fresh(rzip(old))
    play((eeprom, small), 16, settings=PLAIN)
    same("a compressed file, saved plain, keeps its rest", kept)
    fresh(old)
    play((eeprom, small), 16, settings=PACKED)
    same("a plain file, saved compressed, keeps its rest", kept, unrzip(get(SRM)) or b"")

    fresh(rzip(os.urandom(eeprom))[:4 * KB])
    play((eeprom, small), 16)
    same("a damaged old file is written over", b"n" * 16 + b"\xff" * (small - 16))

    fresh(old, b"o" * 20)
    play((eeprom, small), 16, clock=16)
    same("the clock file is the core's bytes", b"o" * 16, get(RTC))
    print(f"RA-SAVES-SMOKE-{'FAILED' if failed else 'OK'} {CHIP}")
    return failed != 0


if __name__ == "__main__":
    sys.exit(main())
