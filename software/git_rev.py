# SPDX-License-Identifier: GPL-3.0-or-later
# Inject GIT_REV and GIT_DIRTY so the firmware can report the short git hash
# of the commit that was built. Runs from software/, inside the repository.
import subprocess
from pathlib import Path

Import("env")

root = Path(env.subst("$PROJECT_DIR"))


def git(*args):
    return subprocess.check_output(
        ["git", *args],
        cwd=root,
        text=True,
        stderr=subprocess.STDOUT,
    ).strip()


try:
    rev = git("rev-parse", "--short", "HEAD")
except (subprocess.CalledProcessError, FileNotFoundError, OSError) as exc:
    output = getattr(exc, "output", str(exc))
    raise SystemExit(
        "git_rev.py: could not read git revision from %s: %s" % (root, output)
    )

dirty = bool(git("status", "--porcelain"))

env.Append(
    CPPDEFINES=[
        ("GIT_REV", env.StringifyMacro(rev)),
        ("GIT_DIRTY", "1" if dirty else "0"),
    ]
)
