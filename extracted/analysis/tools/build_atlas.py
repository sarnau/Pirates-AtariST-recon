"""Collect the assets of the Pirates! atlas page (atlas/index.html) from the extracted files.

Copies maps, scenes (GIF when animated, else the composite PNG), colour-variant sheets,
sprites, fencing animations and the title screen; converts sound/*.wav to MP3 with ffmpeg;
writes atlas/data/*.json (towns, setups, routes, sounds, scenes, hall of fame).

usage: python3 -I build_atlas.py <extracted dir>     (needs ffmpeg on the PATH for the audio)
"""
import csv, json, os, shutil, subprocess, sys

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
A = os.path.join(ROOT, 'atlas')
j = lambda *p: os.path.join(ROOT, *p)
NICE = {'MERCHMAN': 'Merchantman', 'TAV': 'Tavern', 'GOVERNOR': 'Governor', 'QUESTION': 'Question', 'BODY': 'Body',
        'HEAD': 'Head', 'DECK': 'Deck', 'AWARD': 'Award', 'BOARDING': 'Boarding', 'DAUGHT1': "Governor's daughter 1",
        'DAUGHT2': "Governor's daughter 2", 'DAUGHT3': "Governor's daughter 3", 'DAUGHT4': "Governor's daughter 4",
        'CREW': 'Crew', 'HAPPY': 'Happy crew', 'MAP': 'Treasure map', 'MERCH': 'Merchant', 'PLUNDER': 'Plunder',
        'PRISON': 'Prison', 'REUNIONF': 'Reunion (female)', 'REUNIONM': 'Reunion (male)', 'PINNACE2': 'Pinnace',
        'SLOOP': 'Sloop', 'BARQUE': 'Barque', 'FLUYT': 'Fluyt', 'FRIGATE': 'Frigate', 'WAR': 'War galleon',
        'GALLEON': 'Galleon', 'FAST': 'Fast galleon', 'SINKING': 'Sinking ship', 'SPANIARD': 'Evil Spaniard',
        'SUNSIGHT': 'Sun sight', 'INFORMAN': 'Informant', 'CHEST': 'Treasure chest', 'WEDDING': 'Wedding',
        'CAST': 'Castaway', 'ADVISOR': "King's advisor", 'GOV': 'Governor (retired)', 'LTGOV': 'Lt. governor',
        'ADMIRAL': 'Fleet admiral', 'BANKER': 'Rich banker', 'PLANTN': 'Plantation owner', 'WMERCH': 'Wealthy merchant',
        'GENERAL': 'General', 'SUGER': 'Sugar planter', 'CAPTAIN': 'Merchant captain', 'COUNCIL': 'Council member',
        'COLONEL': 'Colonel', 'SHOP': 'Shop owner', 'MAJOR': 'Major', 'TAVKEEP': 'Tavernkeeper', 'SAILING': 'Sailing master',
        'SERGEANT': 'Sergeant', 'BARTEND': 'Bartender', 'SEAMAN': 'Sailor', 'FARMHAND': 'Farmhand', 'ROGUE': 'Rogue',
        'SCOUNDRL': 'Scoundrel', 'PAUPER': 'Pauper', 'BEGGER': 'Beggar', 'TOWN2': 'Town 2', 'TOWN1': 'Town 1',
        'TOWN3': 'Town 3', 'ALLEY': 'Alley', 'FORT': 'Fort'}


def cp(src, dst_dir):
    os.makedirs(dst_dir, exist_ok=True)
    shutil.copy2(src, dst_dir)


def main():
    for sub in ('img/scenes', 'img/map', 'img/sprites', 'img/fencing', 'audio', 'data'):
        os.makedirs(os.path.join(A, sub), exist_ok=True)
    m = j('images', 'map')
    for f in os.listdir(m):
        if f.startswith('cities_') or f.startswith('caribbean_tiles'):
            cp(os.path.join(m, f), os.path.join(A, 'img', 'map'))
    for f in os.listdir(j('images', 'fencing')):
        cp(j('images', 'fencing', f), os.path.join(A, 'img', 'fencing'))
    for f in os.listdir(j('images', 'land_battle')):
        cp(j('images', 'land_battle', f), os.path.join(A, 'img', 'land_battle'))
    for f in os.listdir(j('images', 'sea_battle')):
        if f.endswith(('.svg', '.gif')):
            cp(j('images', 'sea_battle', f), os.path.join(A, 'img', 'sea_battle'))
    for f in ('MSpr_APIRATES_sheet.png', 'MSpr_BPIRATES_sheet.png', 'Font_mapfont_8x8_tiles.png'):
        cp(j('images', f), os.path.join(A, 'img', 'sprites'))
    for f in ('XPIRATES_screen_with_patch.png', 'XPIRATES_title_192x192.png'):
        cp(j('images', 'XPIRATES', f), os.path.join(A, 'img'))
    scenes = []
    for disk in 'AB':
        src = j('images', f'Anim_{disk}PIRATES')
        for f in sorted(os.listdir(j('resources', f'{disk}PIRATES', 'Anim'))):
            k = f[:-4]; code = k[5:]
            if os.path.exists(os.path.join(src, k + '.gif')):
                cp(os.path.join(src, k + '.gif'), os.path.join(A, 'img', 'scenes')); img = k + '.gif'
            else:
                shutil.copy2(os.path.join(src, k + '_composite.png'), os.path.join(A, 'img', 'scenes', k + '.png')); img = k + '.png'
            var = k + '_colour_variants.png'
            has_var = os.path.exists(os.path.join(src, var))
            if has_var:
                cp(os.path.join(src, var), os.path.join(A, 'img', 'scenes'))
            scenes.append(dict(id=int(k[:4]), code=code, name=NICE.get(code, code.title()), disk=disk, file=img,
                               animated=img.endswith('.gif'), variants=var if has_var else None))
    dump = lambda name, obj: json.dump(obj, open(os.path.join(A, 'data', name), 'w', encoding='utf-8'), ensure_ascii=False)
    dump('scenes.json', scenes)
    towns = list(csv.DictReader(open(j('data', 'cities.csv'), encoding='utf-8')))
    for t in towns:
        for k in ('x', 'y', 'forts', 'soldiers', 'citizens', 'gold', 'prosperity', 'known', 'overland', 'waypoint', 'index', 'era'):
            t[k] = int(t[k])
    dump('towns.json', [t for t in towns if not t['waypoint']])
    dump('setups.json', list(csv.DictReader(open(j('data', 'starting_setups.csv'), encoding='utf-8'))))
    dump('routes.json', json.load(open(j('data', 'routes.json'), encoding='utf-8')))
    shutil.copy2(j('sound', 'sounds.json'), os.path.join(A, 'data', 'sounds.json'))
    hof = []
    for line in open(j('data', 'hall_of_fame.txt'), encoding='utf-8'):
        if line.startswith('#'):
            continue
        name, rest = line[4:16].strip(), line[16:].rstrip('\n')
        pts = int(rest.split()[-2])
        hof.append(dict(name=name, title=rest[:rest.rfind(str(pts))].strip(), points=pts))
    dump('hall_of_fame.json', hof)
    for f in sorted(os.listdir(j('sound'))):
        if f.endswith('.wav'):
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', j('sound', f), '-codec:a', 'libmp3lame', '-q:a', '4',
                            os.path.join(A, 'audio', f[:-4] + '.mp3')], check=True)
    print('atlas assets:', sum(len(fs) for _, _, fs in os.walk(A)), 'files')


if __name__ == '__main__':
    main()
