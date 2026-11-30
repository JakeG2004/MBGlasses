"""Regression tests for release build inputs and workflow defaults."""

import re
import shlex
import unittest

import release


class BuildInputTests(unittest.TestCase):
    def test_rpm_archive_inputs_exist_and_cover_build_and_package_files(self):
        match = re.search(r"(?m)^\s*tar -czf .*? --transform=.*? (.+)$", release.BOOTSTRAP)
        self.assertIsNotNone(match, "RPM source archive command was not found")
        inputs = shlex.split(match.group(1))

        missing = [path for path in inputs if not (release.ROOT / path).exists()]
        self.assertEqual([], missing, f"RPM archive inputs do not exist: {missing}")
        self.assertTrue({"Cargo.toml", "Cargo.lock", "README.md", "src", "data", "packaging"}.issubset(inputs))

    def test_windows_job_keeps_project_directory_and_powershell_shell(self):
        workflow = release.ROOT.parent / ".github/workflows/glasses-broadcaster-release.yml"
        text = workflow.read_text(encoding="utf-8")
        match = re.search(r"(?ms)^  windows:\n(?P<body>.*?)(?=^  [A-Za-z0-9_-]+:\n|\Z)", text)
        self.assertIsNotNone(match, "Windows release job was not found")
        run_defaults = re.search(
            r"(?m)^    defaults:\n      run:\n(?P<run>(?:        [^\n]*\n)+)", match.group("body")
        )
        self.assertIsNotNone(run_defaults, "Windows run defaults were not found")
        run_defaults = run_defaults.group("run")
        self.assertIn("working-directory: glasses-broadcaster", run_defaults)
        self.assertIn("shell: pwsh", run_defaults)


    def test_wix_stays_on_the_eula_free_5x_line(self):
        # WiX 7 requires accepting the OSMF EULA (error WIX7015); the maintainers declined it.
        wix = release.load_config()["tools"]["wix"]
        self.assertRegex(wix, r"^5\.\d+\.\d+$")
        script = (release.ROOT / "packaging/windows/build.ps1").read_text(encoding="utf-8")
        self.assertIn("'^' + [regex]::Escape($WixVersion) + '(\\+.*)?$'", script)
        self.assertRegex(wix + "+aa65968c", "^" + re.escape(wix) + r"(\+.*)?$")  # wix --version prints VERSION+commit.
        self.assertIn('"WixToolset.UI.wixext/$WixVersion"', script)
        source = (release.ROOT / "wix/main.wxs").read_text(encoding="utf-8")
        self.assertIn("xmlns='http://wixtoolset.org/schemas/v4/wxs'", source)
        self.assertNotRegex(source, r"schemas/v[5-9]")

    def test_com_helpers_unwrap_powershell_objects(self):
        # v0.1.1 failed Verify with DISP_E_TYPEMISMATCH: Join-Path output reached COM as a PSObject.
        script = (release.ROOT / "packaging/windows/build.ps1").read_text(encoding="utf-8")
        self.assertIn("$value.psobject.BaseObject", script)
        calls = re.findall(r"\.InvokeMember\(([^\n]*)\)\)", script)
        self.assertEqual(2, len(calls))
        for call in calls:
            self.assertTrue(call.endswith("$plain"), call)
        for helper in ("Get-ComValue", "Invoke-ComCall"):
            body = re.search(r"(?ms)^function %s\b.*?^}" % helper, script).group(0)
            self.assertIn("$plain = ConvertTo-ComArguments $Arguments", body)

    def test_branch_ci_runs_the_windows_install_check(self):
        workflow = (release.ROOT.parent / ".github/workflows/glasses-broadcaster.yml").read_text(encoding="utf-8")
        job = re.search(r"(?ms)^  windows-installer:\n.*?(?=^  [A-Za-z0-9_-]+:\n|\Z)", workflow)
        self.assertIsNotNone(job, "branch CI must build and verify the MSI before a tag")
        body = job.group(0)
        self.assertIn("refs/tags/", body)
        for stage in ("Build", "Package", "Verify"):
            self.assertIn("-Stage %s " % stage, body)
        self.assertIn("tools.wix", body)
        self.assertIn("tools.dotnet", body)

if __name__ == "__main__":
    unittest.main()