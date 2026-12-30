# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

from pathlib import Path
import hashlib
import struct
import zlib
import json
import unittest

ROOT = Path(__file__).resolve().parents[2]

def decode_rgba(path):
    data = path.read_bytes()
    if data[:8] != bytes.fromhex("89504e470d0a1a0a"):
        raise ValueError("Expected PNG signature")
    at, compressed = 8, bytearray()
    while at < len(data):
        size = struct.unpack_from(">I", data, at)[0]
        kind, payload = data[at + 4:at + 8], data[at + 8:at + 8 + size]
        crc = struct.unpack_from(">I", data, at + 8 + size)[0]
        if zlib.crc32(kind + payload) & 0xffffffff != crc:
            raise ValueError("PNG checksum mismatch")
        if kind == b"IHDR":
            width, height, bits, color, compression, filter_method, interlace = struct.unpack(">IIBBBBB", payload)
            if (bits, color, compression, filter_method, interlace) != (8, 6, 0, 0, 0):
                raise ValueError("Expected noninterlaced RGBA8")
        if kind == b"IDAT":
            compressed.extend(payload)
        at += size + 12
    rows = zlib.decompress(compressed)
    stride = width * 4
    if len(rows) != height * (stride + 1):
        raise ValueError("Unexpected decoded PNG size")
    result, previous = bytearray(), bytearray(stride)
    for y in range(height):
        pos = y * (stride + 1)
        mode, row = rows[pos], bytearray(rows[pos + 1:pos + 1 + stride])
        if mode > 4:
            raise ValueError("Unknown PNG filter")
        for x in range(stride):
            a = row[x - 4] if x >= 4 else 0
            b = previous[x]
            c = previous[x - 4] if x >= 4 else 0
            predictor = 0
            if mode == 1:
                predictor = a
            elif mode == 2:
                predictor = b
            elif mode == 3:
                predictor = (a + b) // 2
            elif mode == 4:
                p = a + b - c
                distances = (abs(p - a), abs(p - b), abs(p - c))
                predictor = (a, b, c)[distances.index(min(distances))]
            row[x] = (row[x] + predictor) & 255
        result.extend(row)
        previous = row
    return width, height, result

class NativeAssets(unittest.TestCase):
    def test_exports(self):
        sizes = {
            "hotbar_frame": (1328, 208),
            "hotbar_selection": (120, 176),
            "hotbar_names": (384, 720),
            "hotbar_concept_isolated": (1328, 208),
            "torch_low": (32, 32),
            "flame_low": (256, 32),
            "smoke_low": (32, 32),
        }
        for name, size in sizes.items():
            width, height, _ = decode_rgba(ROOT / "assets/ui" / f"{name}.png")
            self.assertEqual((width, height), size)
        manifest = json.loads((ROOT / "assets/ui/manifest.json").read_text())
        self.assertEqual(manifest["flame_low"]["frames"], 8)

    def test_approved_torch_body_export(self):
        manifest = json.loads((ROOT / "assets/ui/manifest.json").read_text())
        provenance = manifest["torch_provenance"]
        self.assertEqual(hashlib.sha256((ROOT / "assets/ui/torch_low.png").read_bytes()).hexdigest(), provenance["body_png_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "src/render/torch/TorchModel.inc").read_bytes()).hexdigest(), provenance["mesh_sha256"])
        self.assertEqual((provenance["floor_quads"], provenance["wall_quads"]), (67, 85))
        for name, key in [("flame_low", "flame_png_sha256"), ("smoke_low", "smoke_png_sha256")]:
            self.assertEqual(hashlib.sha256((ROOT / "assets/ui" / f"{name}.png").read_bytes()).hexdigest(), provenance[key])
        _, _, smoke = decode_rgba(ROOT / "assets/ui/smoke_low.png")
        self.assertGreater(max(smoke[3::4]), 0)
        self.assertLess(max(smoke[3::4]), 128)

    def test_concept_pixels_and_transparency(self):
        manifest = json.loads((ROOT / "assets/ui/manifest.json").read_text())
        for name, key in [("hotbar_concept_isolated", "isolated"), ("hotbar_frame", "frame"),
                          ("hotbar_selection", "selection"), ("hotbar_names", "names")]:
            w, h, pixels = decode_rgba(ROOT / "assets/ui" / f"{name}.png")
            self.assertEqual(hashlib.sha256(pixels).hexdigest(),
                             manifest["hotbar_provenance"][f"{key}_rgba_sha256"])
            for x, y in [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)]:
                self.assertEqual(pixels[(y * w + x) * 4 + 3], 0)
        nw, nh, names = decode_rgba(ROOT / "assets/ui/hotbar_names.png")
        for cell in range(9):
            for y in range(60, 80):
                self.assertFalse(any(names[((cell * 80 + y) * nw) * 4 + 3:((cell * 80 + y + 1) * nw) * 4:4]))
        w, h, pixels = decode_rgba(ROOT / "assets/ui/hotbar_frame.png")
        for slot in range(9):
            # Dark cell interiors must remain opaque after exterior-background removal.
            x, y = 166 + slot * 124, 135
            self.assertEqual(pixels[(y * w + x) * 4 + 3], 255)
        self.assertEqual(manifest["hotbar_layout"]["slot_stride_x"], 124)

if __name__ == "__main__":
    unittest.main()
