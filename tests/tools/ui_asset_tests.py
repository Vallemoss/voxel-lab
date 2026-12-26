# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

from pathlib import Path
import struct,zlib,json,unittest
ROOT=Path(__file__).resolve().parents[2]
class NativeAssets(unittest.TestCase):
 def test_exports(self):
  for name,size in [('hotbar_frame',(344,56)),('torch_low',(32,32)),('flame_low',(256,32))]:
   raw=(ROOT/'assets/ui'/f'{name}.png').read_bytes()
   self.assertEqual(raw[:8],b'\x89PNG\r\n\x1a\n')
   self.assertEqual(struct.unpack('>II',raw[16:24]),size)
   self.assertEqual(raw[25],6)
  manifest=json.loads((ROOT/'assets/ui/manifest.json').read_text())
  self.assertEqual(manifest['flame_low']['frames'],8)
if __name__=='__main__':unittest.main()
