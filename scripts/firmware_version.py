import os
import subprocess

Import("env")

project_dir = env.subst("$PROJECT_DIR")
build_dir = env.subst("$BUILD_DIR")


def git(*args):
    try:
        return subprocess.check_output(
            ["git", *args], cwd=project_dir, stderr=subprocess.STDOUT, text=True
        ).strip()
    except (OSError, subprocess.CalledProcessError) as error:
        raise RuntimeError("Cannot determine firmware version from Git: {}".format(error)) from error


if git("rev-parse", "--is-shallow-repository") != "false":
    raise RuntimeError("Cannot determine firmware version from a shallow Git clone")

commit = git("rev-parse", "--verify", "HEAD")
date = git("show", "-s", "--format=%cs", commit).replace("-", ".")
count = git("rev-list", "--count", commit)
version = "{}.{}".format(date, count)
header = '#pragma once\n#define FIRMWARE_VERSION "{}"\n'.format(version)
header_path = os.path.join(build_dir, "firmware_version.h")
os.makedirs(build_dir, exist_ok=True)
existing = None
if os.path.exists(header_path):
    with open(header_path, encoding="utf-8") as source:
        existing = source.read()
if existing != header:
    with open(header_path, "w", encoding="utf-8", newline="\n") as output:
        output.write(header)
env.Append(CPPPATH=[build_dir])
