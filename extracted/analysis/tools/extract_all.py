"""Rebuild the whole extraction from the two Pasti images.

usage: python3 -I extract_all.py <DiskA.stx> <DiskB.stx> <out dir>

Creates in <out dir>:
  disk_images/DiskA.st, DiskB.st          (stx2st.py)
  files_DiskA/, files_DiskB/              (fat12.py)
  resources/APIRATES/, BPIRATES/          (rez.py)
  resources/APIRATES.r, BPIRATES.r        (derez.py)
  ghidra_input/PIRATES_{DAT,PRG}_base10000.bin   (prg2bin.py)
  images/Anim_*, images/XPIRATES/         (anim.py, anim_play.py, xpirates.py)
  images/MSpr_*, Font, palettes            (render_sprites.py)
  text/, data/                            (dump_text.py)
  images/map/                             (render_map.py)
  sound/                                  (sound.py)
  images/fencing/                         (fencing.py)
  images/sea_battle/                      (sea_battle.py)
  (atlas assets: run build_atlas.py afterwards; it needs ffmpeg)
"""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import stx2st, fat12, rez, derez, prg2bin, anim, anim_play, xpirates


def main(stx_a, stx_b, out):
    j = lambda *p: os.path.join(out, *p)
    os.makedirs(j('disk_images'), exist_ok=True)
    for disk, src in (('A', stx_a), ('B', stx_b)):
        info = stx2st.convert(src, j('disk_images', f'Disk{disk}.st'))
        print(f"Disk{disk}.st: {info['size']} bytes" + ''.join('\n  ' + n for n in info['notes']))
        _, files = fat12.extract(j('disk_images', f'Disk{disk}.st'), j(f'files_Disk{disk}'))
        print('  files: ' + ', '.join(f'{p} ({n})' for p, n in files))
    for disk in 'AB':
        c = rez.split(j(f'files_Disk{disk}', f'{disk}PIRATES.REZ'), j('resources', f'{disk}PIRATES'))
        print(f'{disk}PIRATES.REZ: ' + ', '.join(f'{t} {n}' for t, n in sorted(c.items())))
        open(j('resources', f'{disk}PIRATES.r'), 'w', encoding='utf-8').write(
            derez.derez(j(f'files_Disk{disk}', f'{disk}PIRATES.REZ')))
    os.makedirs(j('ghidra_input'), exist_ok=True)
    for name, src in (('DAT', j('files_DiskA', 'PIRATES.DAT')), ('PRG', j('files_DiskA', 'AUTO', 'PIRATES.PRG'))):
        img, info = prg2bin.relocate(open(src, 'rb').read())
        open(j('ghidra_input', f'PIRATES_{name}_base10000.bin'), 'wb').write(img)
        print(f"PIRATES.{name}: {info['relocs']} relocations")
    for disk in 'AB':
        idx = anim.export(j('resources', f'{disk}PIRATES', 'Anim'), j('images', f'Anim_{disk}PIRATES'))
        made = anim_play.export(j('resources', f'{disk}PIRATES', 'Anim'), j('images', f'Anim_{disk}PIRATES'))
        print(f'Anim {disk}PIRATES: {len(idx)} pictures, {len(made)} animated')
    xpirates.export(j('files_DiskA', 'XPIRATES.REZ'), j('images', 'XPIRATES'))
    print('XPIRATES: logo, title screen, credits patch')
    for tool in ('render_sprites.py', 'dump_text.py', 'render_map.py', 'sound.py', 'fencing.py', 'sea_battle.py', 'land_battle.py'):
        subprocess.run([sys.executable, '-I', os.path.join(HERE, tool), out], check=True)


if __name__ == '__main__':
    main(*sys.argv[1:4])
