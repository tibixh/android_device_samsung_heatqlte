#!/usr/bin/env python3
"""Check kernel-only outputs or both finished Android images. No device writes."""
import argparse
from pathlib import Path
import struct

def require(ok, message):
    if not ok:
        raise SystemExit(message)

def words(data, offset, count):
    return struct.unpack_from('<%dI' % count, data, offset)

def check_dt(data):
    require(data[:4] == b'QCDT', 'Bad Qualcomm DT magic')
    version, count = words(data, 4, 2)
    require((version, count) == (2, 8), 'Unexpected QCDT table')
    seen = set()
    for i in range(count):
        chip, platform, rev, socrev, offset, size = words(data, 12 + i*24, 6)
        require(platform == 0xce08ff01 and socrev == 0, 'Wrong platform or SoC revision')
        require(offset % 2048 == 0 and size % 2048 == 0 and offset + size <= len(data),
                'Invalid DTB range')
        dt = data[offset:offset+size]
        require(dt[:4] == b'\xd0\x0d\xfe\xed', 'Missing FDT magic')
        require(struct.pack('>II', platform, rev) in dt, 'DTB does not contain board ID')
        seen.add((chip, rev))
    require(seen == {(c,r) for c in (206,248,249,250) for r in (0,2)}, 'Unexpected board list')
    print('QCDT v2, board 0xce08ff01, revisions 0 and 2, eight entries')

def check_kernel(data):
    require(words(data, 36, 1)[0] == 0x016f2818, 'Missing ARM zImage magic')
    print('ARM zImage, %d bytes' % len(data))

def aligned(length):
    return (length+2047)//2048*2048

def check_image(path, limit):
    data = path.read_bytes()
    require(len(data) <= limit, 'Image exceeds partition')
    require(data[:8] == b'ANDROID!', 'Bad Android boot magic')
    k, ka, rd, ra, second, _, tags, page, dt = words(data, 8, 9)
    require((ka, ra, tags, page) == (0x80008000, 0x82000000, 0x80000100, 2048),
            'Wrong load addresses or page size')
    require(rd and not second and dt, 'Unexpected ramdisk, second stage or DT size')
    require(b'androidboot.hardware=qcom' in data[64:576], 'Missing qcom hardware selection')
    require(b'androidboot.bootdevice=7824900.sdhci' in data[64:576], 'Missing bootdevice')
    start = page + aligned(k) + aligned(rd)
    require(start + dt <= len(data), 'Truncated DT')
    check_kernel(data[page:page+k])
    check_dt(data[start:start+dt])
    require(data.endswith(b'SEANDROIDENFORCE'), 'Missing Samsung trailer')
    print('%s, %d bytes free in partition' % (path.name, limit-len(data)))

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('directory',type=Path)
    parser.add_argument('--images',action='store_true',help='check boot.img and recovery.img')
    args = parser.parse_args()
    if args.images:
        for name, limit in [('boot.img',13631488), ('recovery.img',15728640)]:
            check_image(args.directory/name,limit)
    else:
        check_kernel((args.directory/'zImage').read_bytes())
        check_dt((args.directory/'dt.img').read_bytes())
