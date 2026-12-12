"""Offline regression tests for scheduled draft version and pin updates."""
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]


class VersionTest(unittest.TestCase):
    def setUp(self):
        self.work = ROOT / f".version-test-work-{os.getpid()}"
        self.work.mkdir()
        self.addCleanup(shutil.rmtree, self.work)
        (self.work / "ci").mkdir()
        (self.work / "app").mkdir()
        (self.work / "bin").mkdir()
        for name in ("resolve-version.sh", "apply-version.sh"):
            shutil.copy(ROOT / "ci" / name, self.work / "ci" / name)
        for name in (".acap.json", "Dockerfile"):
            shutil.copy(ROOT / name, self.work / name)
        dockerfile = self.work / "Dockerfile"
        dockerfile.write_text(re.sub(r"(?m)^ARG BACNET_STACK_VERSION=.*$",
                                    "ARG BACNET_STACK_VERSION=1.7.0",
                                    dockerfile.read_text()))
        (self.work / "app/package.conf").write_text("VERSION=0.1.3\n")
        self.tool("gh", """if [ "$1" = api ]; then
printf '%s\\n' "$TEST_TAGS"
elif [ -n "$TEST_PUBLISHED" ] && [ "$3" = "$TEST_PUBLISHED" ]; then
echo false
else
exit 1
fi
""")
        self.tool("curl", """case "$*" in
*"/bacnet-stack-1.8.0.tar.gz") printf 'upstream archive' ;;
*) exit 1 ;;
esac
""")
        self.env = dict(os.environ, PATH=f"{self.work / 'bin'}:{os.environ['PATH']}",
                        TEST_TAGS="start\nbacnet-stack-1.7.1\nbacnet-stack-1.8.0\n"
                                  "bacnet-stack-1.9.0-rc1\nbacnet-stack-1.10.0-dev",
                        TEST_PUBLISHED="", EVENT_NAME="schedule",
                        INPUT_VERSION="", INPUT_FORCE="false", GITHUB_OUTPUT="")

    def tool(self, name, body):
        path = self.work / "bin" / name
        path.write_text("#!/bin/sh\nset -eu\n" + body)
        path.chmod(0o755)

    def resolve(self, **env):
        result = subprocess.run(["bash", "ci/resolve-version.sh"], cwd=self.work,
                                env=dict(self.env, **env), check=True,
                                text=True, capture_output=True)
        return dict(line.split(" : ", 1) for line in result.stdout.splitlines()
                    if " : " in line)

    def assert_decision(self, version, build, release, **env):
        result = {key.strip(): value for key, value in self.resolve(**env).items()}
        self.assertEqual((result["target"], result["build"], result["release"]),
                         (version, build, release))

    def test_new_stable_tag_bumps_patch(self):
        self.assert_decision("0.1.4", "true", "true")
        output = self.work / "outputs"
        result = self.resolve(GITHUB_OUTPUT=str(output))
        self.assertEqual(result["upstream"], "1.8.0")
        self.assertIn("version=0.1.4\n", output.read_text())
        self.assertIn("upstream=1.8.0\n", output.read_text())

    def test_unchanged_pin_skips_schedule(self):
        self.assert_decision("0.1.3", "false", "false",
                             TEST_TAGS="bacnet-stack-1.7.0")

    def test_manual_force_and_pull_request(self):
        self.assert_decision("0.2.0", "true", "true", INPUT_VERSION="v0.2.0")
        self.assert_decision("0.1.3", "true", "true", INPUT_FORCE="true",
                             TEST_TAGS="bacnet-stack-1.7.0")
        self.assert_decision("0.1.4", "true", "false", EVENT_NAME="pull_request")

    def test_published_target_steps_patch(self):
        self.assert_decision("0.1.5", "true", "true", TEST_PUBLISHED="v0.1.4")

    def test_apply_refreshes_version_and_checksum_together(self):
        subprocess.run(["bash", "ci/apply-version.sh", "0.1.4", "1.8.0"],
                       cwd=self.work, env=self.env, check=True, capture_output=True)
        dockerfile = (self.work / "Dockerfile").read_text()
        self.assertIn("ARG BACNET_STACK_VERSION=1.8.0\n", dockerfile)
        digest = hashlib.sha256(b"upstream archive").hexdigest()
        self.assertIn(f"ARG BACNET_STACK_SHA256={digest}\n", dockerfile)
        self.assertIn("VERSION=0.1.4\n", (self.work / "app/package.conf").read_text())


if __name__ == "__main__":
    unittest.main()
