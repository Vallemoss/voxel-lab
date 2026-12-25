# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

import json,struct
from pathlib import Path
root=Path(__file__).resolve().parents[2]
spec=json.loads((root/'assets/textures/quality.json').read_text())
atlas=json.loads((root/'assets/textures/atlas.json').read_text())
assert len(atlas['tiles'])==12 and atlas['active_layers']==4
assert [x['name'] for x in atlas['tiles'][:4]]==['grass_side','grass_top','dirt','stone']
for tier,size in spec['environment'].items():
    b=(root/f'assets/textures/{tier}/atlas.png').read_bytes()
    assert b[:8]==bytes.fromhex('89504e470d0a1a0a')
    assert struct.unpack('>II',b[16:24])==(4*(size+4),3*(size+4))
    assert not list((root/f'assets/textures/{tier}/blocks').glob('*.png'))
assert spec['environment']==dict(low=16,medium=32,high=64)
assert spec['characters_equipment_tools']==dict(low=32,medium=64,high=128)
