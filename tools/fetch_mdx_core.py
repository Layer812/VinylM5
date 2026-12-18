#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Fetch the MDX/PDX driver from the SAME pinned vgmM5 revision as the FM engine.
# No flash, no partition access; only source files under src/mdx_core.
from pathlib import Path
import sys, urllib.request, tempfile, shutil
ROOT=Path(__file__).resolve().parent.parent
OUT=ROOT/'src'/'mdx_core'
REV='a0a0f974dec0a6f673646512f2eafa2b5e51e602'
FILES=['mdx.c','mdx.h','mdx_driver.c','mdx_driver.h','mdx_adpcm.c','mdx_adpcm.h',
       'mdx_fm.c','mdx_fm.h','mdx_timer.c','mdx_timer.h','adpcm.c','adpcm.h','pdx.h','tools.h']
MARKER=OUT/'.vinyl_mdx_commit'
def run():
    if MARKER.is_file() and MARKER.read_text().strip()==REV and all((OUT/f).is_file() for f in FILES):
        print('vgmM5 MDX/PDX core: pinned files reused')
        return
    url='https://raw.githubusercontent.com/Layer812/vgmM5/'+REV+'/src/'
    with tempfile.TemporaryDirectory(prefix='vinyl_mdx_') as tmp:
        for name in FILES:
            req=urllib.request.Request(url+name,headers={'User-Agent':'VinylM5-R22-pinned-MDX'})
            with urllib.request.urlopen(req,timeout=35) as rsp:
                blob=rsp.read(300001)
            if not blob or len(blob)>300000:
                raise ValueError('invalid upstream MDX source: '+name)
            (Path(tmp)/name).write_bytes(blob)
        OUT.mkdir(parents=True,exist_ok=True)
        for name in FILES:shutil.copy2(Path(tmp)/name,OUT/name)
        MARKER.write_text(REV+'\n',encoding='ascii')
    print('vgmM5 MDX/PDX core: pinned source ready')
if __name__=='__main__':
    try:run()
    except Exception as ex:
        print('STOP: MDX source unavailable: '+str(ex),file=sys.stderr)
        sys.exit(1)
