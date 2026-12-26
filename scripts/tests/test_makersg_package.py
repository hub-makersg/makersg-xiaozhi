import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import makersg_package  # noqa: E402


class MakersgPackageTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.idf = self.root / "idf"
        self.idf.mkdir()
        (self.idf / "LICENSE").write_text("Apache body", encoding="utf-8")
        self.components = self.root / "managed_components"
        self.source = self.root / "in.zip"
        with zipfile.ZipFile(self.source, "w") as archive:
            archive.writestr("merged-binary.bin", b"firmware")

    def add_component(self, name, manifest="version: 1.0.0\n", license_text=None):
        folder = self.components / name
        folder.mkdir(parents=True)
        (folder / "idf_component.yml").write_text(manifest, encoding="utf-8")
        if license_text is not None:
            (folder / "license.txt").write_text(license_text, encoding="utf-8")

    def package(self):
        target = self.root / "out" / "out.zip"
        makersg_package.package(self.source, target, self.components, self.idf)
        with zipfile.ZipFile(target) as archive:
            return {name: archive.read(name) for name in archive.namelist()}

    def test_licenses_are_added_and_firmware_is_unchanged(self):
        self.add_component("a__apache", license_text="Apache body")
        self.add_component("b__mit", license_text="MIT body")
        self.add_component("c__declared", manifest="version: 2.0.0\nlicense: Apache-2.0\n")

        files = self.package()

        self.assertEqual(
            {"merged-binary.bin", "LICENSE", "NOTICE.md", "THIRD-PARTY-LICENSES.txt"}, set(files)
        )
        self.assertEqual(b"firmware", files["merged-binary.bin"])
        text = files["THIRD-PARTY-LICENSES.txt"].decode("utf-8")
        self.assertEqual(1, text.count("Apache body"))
        self.assertIn("Dùng cho: ESP-IDF, a/apache 1.0.0", text)
        self.assertIn("MIT body", text)
        self.assertIn("c/declared 2.0.0: Apache-2.0", text)
        for name in ("HankenGrotesk", "Lucide"):
            self.assertIn(f"- {name} (phông, biểu tượng", text)
        self.assertIn("SIL OPEN FONT LICENSE", text.upper())

    def test_component_without_any_license_is_rejected(self):
        self.add_component("x__unknown")
        with self.assertRaisesRegex(ValueError, "x/unknown"):
            self.package()


if __name__ == "__main__":
    unittest.main()
