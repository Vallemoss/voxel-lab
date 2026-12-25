# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

import json,struct
from pathlib import Path
root=Path(__file__).resolve().parents[1]
spec=json.loads((root/'assets/textures/quality.json').read_text())
for tier,size in spec['environment'].items():
    for name in spec['tiles']:
        b=(root/f'assets/textures/{tier}/blocks/{name}.png').read_bytes()
        assert b[:8]==bytes.fromhex('89504e470d0a1a0a')
        assert struct.unpack('>II',b[16:24])==(size,size)
assert spec['environment']==dict(low=16,medium=32,high=64)
assert spec['characters_equipment_tools']==dict(low=32,medium=64,high=128)
