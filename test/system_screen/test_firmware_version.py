import os
from pathlib import Path
import runpy
import subprocess
import tempfile
import unittest


SCRIPT = Path(__file__).resolve().parents[2] / "scripts" / "firmware_version.py"


class BuildEnvironment:
    def __init__(self, project):
        self.project = project
        self.build = project / "build"
        self.include_paths = []

    def subst(self, value):
        return str(self.project if value == "$PROJECT_DIR" else self.build)

    def Append(self, CPPPATH):
        self.include_paths.extend(CPPPATH)


def generate(project):
    env = BuildEnvironment(project)
    runpy.run_path(str(SCRIPT), init_globals={"Import": lambda _: None, "env": env})
    return env


class FirmwareVersionTest(unittest.TestCase):
    def test_commits_change_version_but_repeat_builds_do_not(self):
        with tempfile.TemporaryDirectory() as folder:
            project = Path(folder)
            subprocess.run(["git", "init", "-q", str(project)], check=True)
            source = project / "source.txt"
            source.write_text("first", encoding="utf-8")

            def commit(date):
                subprocess.run(["git", "add", "source.txt"], cwd=project, check=True)
                environment = dict(os.environ, GIT_AUTHOR_DATE=date, GIT_COMMITTER_DATE=date)
                subprocess.run(
                    ["git", "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                     "commit", "-q", "-m", "test"],
                    cwd=project, env=environment, check=True,
                )

            commit("2026-12-10T12:00:00+00:00")
            env = generate(project)
            header = env.build / "firmware_version.h"
            self.assertIn('"2026.12.10.1"', header.read_text(encoding="utf-8"))
            self.assertEqual(env.include_paths, [str(env.build)])
            original_mtime = header.stat().st_mtime_ns
            source.write_text("uncommitted", encoding="utf-8")
            generate(project)
            self.assertEqual(header.stat().st_mtime_ns, original_mtime)
            self.assertIn('"2026.12.10.1"', header.read_text(encoding="utf-8"))

            commit("2026-12-11T12:00:00+00:00")
            generate(project)
            self.assertIn('"2026.12.11.2"', header.read_text(encoding="utf-8"))

    def test_missing_git_repository_fails(self):
        with tempfile.TemporaryDirectory() as folder:
            with self.assertRaisesRegex(RuntimeError, "Cannot determine firmware version from Git"):
                generate(Path(folder))


if __name__ == "__main__":
    unittest.main()
