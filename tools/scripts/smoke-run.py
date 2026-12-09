#!/usr/bin/env python3
#
# -----------------------------------------------------------------
#
# Smoke test of the game in a pseudo-terminal, as a player would start it:
# it reaches the table screen, a roll is asked for, and the game quits
# through its confirmation dialog with exit status 0.
#
# usage: smoke-run.py [options] -- COMMAND [ARGS ...]
#
#   --term TERM        TERM for the game          (default xterm-256color)
#   --lang LANG        LANG for the game          (default C.UTF-8)
#   --home DIR         HOME for the game          (default: not set)
#   --rows N, --cols N terminal size              (default 50 x 160)
#   --timeout SECS     wait for each step         (default 20)
#   --inherit-env      start from this program's environment, plus the
#                      options above. Used when COMMAND is "podman run".
#                      Without it the game gets only PATH, TERM, LANG
#                      and HOME, which keeps the build's environment out.
#
# Exit status 0 only when every step passed. On failure the last text seen
# on the screen is printed.
#
# -----------------------------------------------------------------

import argparse
import errno
import fcntl
import os
import pty
import re
import select
import signal
import struct
import subprocess
import sys
import termios
import time

ANSI = re.compile(rb"\x1b(\[[0-?]*[ -/]*[@-~]|\][^\x07\x1b]*(\x07|\x1b\\)|[()][0-9A-Za-z]|[=>78MDEHc])")


class Screen:
    """Collects the program's output and searches it ignoring terminal
    control codes and spacing, since curses moves the cursor instead of
    printing runs of blanks."""

    def __init__(self, fd):
        self.fd = fd
        self.raw = b""
        self.eof = False

    def pump(self, wait):
        if self.eof:
            return False
        r, _, _ = select.select([self.fd], [], [], wait)
        if not r:
            return False
        try:
            data = os.read(self.fd, 65536)
        except OSError as e:
            if e.errno == errno.EIO:        # child closed its side
                self.eof = True
                return False
            raise
        if not data:
            self.eof = True
            return False
        self.raw += data
        return True

    def text(self):
        t = ANSI.sub(b"", self.raw).decode("utf-8", "replace")
        return t

    def squashed(self):
        return re.sub(r"\s+", "", self.text())

    def has(self, word):
        return re.sub(r"\s+", "", word) in self.squashed()


def wait_for(screen, word, timeout, proc):
    end = time.time() + timeout
    while time.time() < end:
        if screen.has(word):
            return True
        screen.pump(0.2)
        if proc.poll() is not None and not screen.pump(0.1):
            return screen.has(word)
    return screen.has(word)


def main():
    ap = argparse.ArgumentParser(add_help=True)
    ap.add_argument("--term", default="xterm-256color")
    ap.add_argument("--lang", default="C.UTF-8")
    ap.add_argument("--home")
    ap.add_argument("--rows", type=int, default=50)
    ap.add_argument("--cols", type=int, default=160)
    ap.add_argument("--timeout", type=float, default=20.0)
    ap.add_argument("--inherit-env", action="store_true")
    ap.add_argument("command", nargs=argparse.REMAINDER)
    a = ap.parse_args()
    cmd = a.command[1:] if a.command and a.command[0] == "--" else a.command
    if not cmd:
        ap.error("no COMMAND given")

    if a.inherit_env:
        env = dict(os.environ)
    else:
        env = {"PATH": "/usr/local/bin:/usr/bin:/bin"}
    env["TERM"] = a.term
    env["LANG"] = a.lang
    if a.home:
        env["HOME"] = a.home

    master, slave = pty.openpty()
    fcntl.ioctl(slave, termios.TIOCSWINSZ,
                struct.pack("HHHH", a.rows, a.cols, 0, 0))

    def child_setup():
        os.setsid()
        fcntl.ioctl(0, termios.TIOCSCTTY, 0)

    proc = subprocess.Popen(cmd, stdin=slave, stdout=slave, stderr=slave,
                            env=env, preexec_fn=child_setup, close_fds=True)
    os.close(slave)
    scr = Screen(master)
    ok = False
    step = "starting"

    def fail(msg):
        print("FAIL  %s (%s)" % (msg, step))
        tail = [l for l in scr.text().replace("\r", "").split("\n") if l.strip()]
        print("---- last screen text ----")
        print("\n".join(tail[-25:]))
        print("--------------------------")
        try:
            proc.kill()
        except OSError:
            pass
        proc.wait()
        sys.exit(1)

    try:
        step = "waiting for the table screen"
        if not wait_for(scr, "Quit", a.timeout, proc):
            fail("the table screen did not appear")
        print("PASS  table screen reached  (TERM=%s)" % a.term)

        step = "rolling"
        time.sleep(1.0)
        while scr.pump(0.2):
            pass
        before = len(scr.raw)
        os.write(master, b"r")
        end = time.time() + 5
        while time.time() < end and len(scr.raw) == before:
            scr.pump(0.2)
        if len(scr.raw) == before:
            fail("the screen did not change after asking for a roll")
        print("PASS  roll accepted, screen updated")

        step = "quitting"
        time.sleep(0.5)
        os.write(master, b"Q")
        if not wait_for(scr, "ConfirmQuit", a.timeout, proc):
            fail("the quit confirmation did not appear")
        os.write(master, b"y")
        end = time.time() + a.timeout
        while proc.poll() is None and time.time() < end:
            scr.pump(0.2)
        if proc.poll() is None:
            fail("the game did not exit after confirming quit")
        if proc.returncode != 0:
            fail("the game exited with status %d" % proc.returncode)
        print("PASS  quit confirmed, exit status 0")
        ok = True
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        os.close(master)
    sys.exit(0 if ok else 1)


main()
