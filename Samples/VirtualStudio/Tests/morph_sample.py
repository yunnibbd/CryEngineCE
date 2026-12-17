"""Write a local DX11 morph fixture from the RC output. No game scripts or textures are loaded."""
import math
from pathlib import Path
import struct
import sys


def read_targets(path):
    data = path.read_bytes()
    if data[:4] != b'CrCh':
        raise ValueError("Expected compiled CryEngine skin")
    count, table = struct.unpack_from('<II', data, 8)
    entries = struct.iter_unpack('<HHIII', data[table:table + 16 * count])
    block = next(data[o:o + s] for t, v, i, s, o in entries if t == 0x2002)
    pos = 4
    targets = {}
    for _ in range(struct.unpack_from('<I', block)[0]):
        _, length, internal, external = struct.unpack_from('<4I', block, pos)
        pos += 16
        name = block[pos:pos + length].rstrip(b'\0').decode().lstrip('#')
        pos += length + 16 * internal
        entries = struct.iter_unpack('<Ifff', block[pos:pos + external * 16])
        targets[name] = {idx: (x, y, z) for idx, x, y, z in entries}
        if len(targets[name]) != external:
            raise ValueError(f'Duplicate external vertex in {name}')
        pos += 16 * external
    if pos != len(block):
        raise ValueError('Unexpected RC morph block size')
    return targets


def main(asset_dir, output):
    weights = dict(PHMMouthSmile=.9, PHMEyesClosedL=1, PHMEyesClosedR=1,
                   PHMFaceSquareL=.75, PHMFaceSquareR=.75, FBMHeavy=.5, PBMWaistWidth=-.95)
    full = (asset_dir / 'vs_body.skin').exists()
    with output.open('wb') as f:
        for name in ('body', 'shirt', 'jeans', 'jumper'):
            targets = read_targets(asset_dir / (('vs_' if full else '') + name + '.skin'))
            expected = set(weights) if name == 'body' else {'FBMHeavy', 'PBMWaistWidth'}
            if not expected.issubset(targets):
                raise ValueError(f'{name} missing targets: {expected - targets.keys()}')
            if full and name=='body' and len(targets) not in (170,247):
                raise ValueError('incomplete full-body sample')
            print(name, 'channels', len(targets))
            rows = [(idx, key, *delta) for key, target in enumerate(targets.values())
                    for idx, delta in target.items()]
            if not all(math.isfinite(v) for row in rows for v in row):
                raise ValueError('Invalid delta')
            f.write(struct.pack('<II', len(targets), len(rows)))
            for index,target in enumerate(targets):
                # Exercise every authored bitfield page with non-zero signed weights.
                f.write(struct.pack('<f', weights.get(target, (-1 if index % 2 else 1)*.23)))
            for row in rows:
                f.write(struct.pack('<IIfff', *row))


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
