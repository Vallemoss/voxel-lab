# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

import json,struct
from pathlib import Path
root=Path(__file__).resolve().parents[2]
spec=json.loads((root/'assets/textures/quality.json').read_text())
atlas=json.loads((root/'assets/textures/atlas.json').read_text())
assert len(atlas['tiles'])==atlas['active_layers']==83
assert atlas['rows']==21
assert atlas['tiles'][8]['alpha']=='cutout'
assert [tile['name'] for tile in atlas['tiles'][77:]]==[
    'spruce_leaves','basalt','sandstone','granite','gneiss','red_sandstone']
for index,tile in enumerate(atlas['tiles']):
    assert tile['id']==index
    assert (tile['row'],tile['column'])==divmod(index,atlas['columns'])
assert len({t['name'] for t in atlas['tiles']})==atlas['active_layers']
assert [x['name'] for x in atlas['tiles'][:4]]==['grass_side','grass_top','dirt','stone']
for tier,size in spec['environment'].items():
    b=(root/f'assets/textures/{tier}/atlas.png').read_bytes()
    assert b[:8]==bytes.fromhex('89504e470d0a1a0a')
    assert struct.unpack('>II',b[16:24])==(atlas['columns']*(size+4),atlas['rows']*(size+4))
    assert not list((root/f'assets/textures/{tier}/blocks').glob('*.png'))
assert spec['environment']==dict(low=16,medium=32,high=64)
assert spec['characters_equipment_tools']==dict(low=32,medium=64,high=128)

assert len(atlas['animations'])==6
for name,animation in atlas['animations'].items():
 assert len(animation['frames'])==8 and len(set(animation['frames']))==8 and animation['fps']>0
 assert all(0<=i<atlas['active_layers'] for i in animation['frames'])
