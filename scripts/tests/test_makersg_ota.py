import hashlib
import json
import struct
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import makersg_ota  # noqa: E402

VARIANT = "s3-lcd-2.8-touch"


def esp_image(payload: bytes, chip: int = 9) -> bytes:
    header = bytearray(24)
    header[0], header[1], header[23] = 0xE9, 1, 1
    struct.pack_into("<H", header, 12, chip)
    body = bytes(header) + struct.pack("<II", 0x3C000020, len(payload)) + payload
    body += b"\0" * (15 - len(body) % 16) + b"\xef"
    return body + hashlib.sha256(body).digest()


def flash(version: str = "2.6.0.1", chip: int = 9) -> bytes:
    image = bytearray(b"\xff" * 0x800100)

    def put(at: int, data: bytes) -> None:
        image[at:at + len(data)] = data

    put(0, esp_image(b"boot" * 8))
    for i, (kind, sub, offset, size, label) in enumerate([
        (1, 2, 0x9000, 0x4000, b"nvs"), (1, 0, 0xD000, 0x2000, b"otadata"), (0, 16, 0x20000, 0x3F0000, b"ota_0"), (1, 0x82, 0x800000, 0x800000, b"assets"),
    ]):
        put(0x8000 + i * 32, struct.pack("<HBBII16sI", 0x50AA, kind, sub, offset, size, label, 0))
    put(0x20000, esp_image(struct.pack("<II8s32s", 0xABCD5432, 0, b"", version.encode()) + b"code" * 100, chip))
    put(0x800000, b"assets-data")
    return bytes(image)


class MakersgOtaTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.releases = Path(self.dir.name) / "releases"
        self.releases.mkdir()

    def run_build(self, image: bytes, version: str = "2.6.0.1") -> Path:
        with zipfile.ZipFile(self.releases / f"v{version}_makersg-{VARIANT}.zip", "w") as z:
            z.writestr("merged-binary.bin", image)
        return makersg_ota.build(self.releases, Path(self.dir.name) / "out", version, {"vi": "Mới", "en": "New"}, "2026-12-26", [VARIANT])

    def test_parts_rebuild_the_flash_and_match_their_hashes(self):
        image = flash()
        root = self.run_build(image)
        latest = json.loads((root / "latest.json").read_text(encoding="utf-8"))
        parts = latest["boards"][0]["parts"]
        self.assertEqual([p["address"] for p in parts], [0, 0x8000, 0xD000, 0x20000, 0x800000])
        for part in parts:
            data = (root / part["path"]).read_bytes()
            self.assertEqual((len(data), hashlib.sha256(data).hexdigest()), (part["size"], part["sha256"]))
            self.assertEqual(data, image[part["address"]:part["address"] + len(data)])

    def test_box_file_points_at_the_app(self):
        root = self.run_build(flash())
        update = json.loads((root / "ota" / f"{VARIANT}.json").read_text(encoding="utf-8"))
        self.assertEqual(update["version"], "2.6.0.1")
        path = update["url"].removeprefix(makersg_ota.BASE_URL + "/")
        app = (root / path).read_bytes()
        self.assertEqual(update["size"], len(app))
        self.assertEqual(hashlib.sha256(app[:-32]).digest(), app[-32:])

    def test_refuses_bad_firmware(self):
        damaged = bytearray(flash())
        damaged[0x20100] ^= 1
        for image, reason in ((bytes(damaged), "SHA-256"), (flash(chip=0), "ESP32-S3"), (flash("2.6.0"), "bản 2.6.0")):
            with self.assertRaisesRegex(ValueError, reason):
                self.run_build(image)

    def test_never_overwrites_a_release(self):
        self.run_build(flash())
        with self.assertRaisesRegex(ValueError, "không ghi đè"):
            self.run_build(flash())


if __name__ == "__main__":
    unittest.main()
