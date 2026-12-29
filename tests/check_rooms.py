"""Room exporter (etapa 6.2): committed sources match rooms/*.tmj, and edits regenerate correctly."""
from pathlib import Path
import contextlib
import io
import json
import re
import shutil
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import export_rooms as ex  # noqa: E402

# 1. The generated files in the repository are exactly what the maps produce.
assert ex.main(['--check']) == 0  # also run by hand: python scripts/export_rooms.py --check

rooms = ex.load_all()
assert [r['id'] for r in rooms] == [f'crateria_{i}' for i in range(1, 19)] + [f'brinstar_{i}' for i in range(1, 4)]
assert [r['node'] for r in rooms[11:]] == ['93D5', '9A44', '9879', '9804', '990D', '975C', '97B5', '9E9F', '9F11', 'A107']
assert [(r['id'], r['elevator']) for r in rooms if r['elevator']] == [
    ('crateria_18', {'x': 128, 'y': 160, 'away': 318, 'link': 1, 'target': 'brinstar_1'}),
    ('brinstar_1', {'x': 1408, 'y': 704, 'away': 22, 'link': 2, 'target': 'crateria_18'})]
assert rooms[18]['items'] == [('morph_ball', 15, 1104, 656)] and rooms[20]['items'] == [('missile_tank', 16, 64, 112)]
assert len(rooms[18]['blocks']) == 3 and len(rooms[19]['blocks']) == 20 and not any(r['enemies'] for r in rooms[17:])
assert [e[0] for e in rooms[13]['enemies']] == [7] * 12 and sorted(e[0] for e in rooms[15]['enemies']) == [1] * 6 + [5] * 3
assert rooms[9]['node'] == '965B' and len(rooms[9]['spikes']) == 9 and len(rooms[9]['blocks']) == 14
assert rooms[9]['items'] == [('energy_tank', 11, 1328, 128)]
assert (6, 120, 40, 0) in rooms[9]['enemies']  # Ceiling Maw at (136,56), A1:89F2.
assert rooms[10]['node'] == '96BA' and (rooms[10]['cols'], rooms[10]['rows']) == (96, 288) and not rooms[10]['enemies']
assert len(rooms[10]['doors']) == 5 and len(rooms[10]['blocks']) == 5 and rooms[10]['zones'][-1][1] == [256, 0, 512, 2272]
assert rooms[8]['node'] == '9994' and rooms[8]['zones'][0][1] == [0, 0, 256, 224]
assert (rooms[0]['cols'], rooms[0]['rows'], rooms[1]['cols'], rooms[1]['rows'],
        rooms[2]['cols'], rooms[2]['rows'], rooms[3]['cols'], rooms[3]['rows'],
        rooms[4]['cols'], rooms[4]['rows'], rooms[5]['cols'], rooms[5]['rows'],
        rooms[6]['cols'], rooms[6]['rows'], rooms[7]['cols'], rooms[7]['rows']) == (288, 156, 64, 32, 160, 32, 160, 162, 32, 32, 96, 32, 96, 96, 64, 64)
assert rooms[0]['scroll'] == 1 and rooms[1]['scroll'] == 0 and rooms[2]['scroll'] == 0 and rooms[3]['scroll'] == 0 and rooms[4]['scroll'] == 0 and rooms[5]['scroll'] == 0
assert len(rooms[0]['doors']) == 4 and len(rooms[0]['zones']) == 2
assert rooms[2]['node'] == '92B3' and len(rooms[2]['doors']) == 2 and len(rooms[2]['zones']) == 1
assert [e[0] for e in rooms[2]['enemies']] == [5, 5, 5, 6, 6, 6, 6]  # Wavers and Yapping Maws; the original's population
assert sorted(e[0] for e in rooms[3]['enemies']) == [1] * 11 + [2] * 3 + [3] * 2
assert rooms[3]['node'] == '92FD' and len(rooms[3]['doors']) == 7 and len(rooms[3]['zones']) == 3
assert rooms[4]['node'] == '95D4' and len(rooms[4]['doors']) == 2 and len(rooms[4]['zones']) == 1 and not rooms[4]['enemies']
assert rooms[5]['node'] == '98E2' and len(rooms[5]['doors']) == 2 and len(rooms[5]['zones']) == 1
assert [e[0] for e in rooms[5]['enemies']] == [7, 7, 7, 8]  # Mellows and a Rio.
assert rooms[6]['node'] == '948C' and len(rooms[6]['doors']) == 3 and len(rooms[6]['zones']) == 1
assert [e[0] for e in rooms[6]['enemies']] == [10, 10, 9, 9]  # Kihunters and Scisers.
assert rooms[6]['blocks'] == [('shot', 368, 208, 400, 240)] and rooms[6]['scroll'] == 0
assert rooms[7]['node'] == '95FF' and len(rooms[7]['doors']) == 2 and not rooms[7]['enemies']
assert rooms[7]['water'] == 176 and rooms[7]['scroll'] == 1 and not any(r['water'] for r in rooms[:7])
assert rooms[7]['items'] == [('missile_tank', 10, 224, 144)] and rooms[7]['blocks'] == [('bomb', 224, 384, 240, 400)]
assert [e[:3] for e in rooms[1]['enemies']] == [(4, 128, 192), (4, 256, 192), (4, 368, 192)]  # Alcoons.
# The camera of the original leaves the last 32 px of these rooms off the screen: in one screen, it never moves down.
assert [rooms[i]['zones'][0][1][3] for i in (1, 2, 4, 5, 7)] == [224, 224, 224, 224, 480]
# A door in a wall is at the edge of the view, as in the original: past it there is nothing to see.
for r in rooms:
    for d in r['doors']:
        if d['facing'] not in ('left', 'right'):
            continue
        x, y = d['x'] + 16, d['y'] + 32
        box = next((b for t, b in r['zones'] if t[0] <= x < t[2] and t[1] <= y < t[3]), [0, 0, r['width'], r['height']])
        assert (box[2] == d['x'] + 32) if d['facing'] == 'left' else (box[0] == d['x']), (r['id'], d)
assert not rooms[0]['enemies']  # Only the ship, in the original.


def scratch():
    """A copy of the exporter inputs with only the images the maps reference."""
    tmp = Path(tempfile.mkdtemp(prefix='check_rooms_'))
    shutil.copytree(ROOT / 'rooms', tmp / 'rooms')
    for r in rooms:
        for key in ('fg_image', 'bg_image'):
            dest = tmp / 'res/images' / r['images'][key]
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(ROOT / 'res/images' / r['images'][key], dest)
    return tmp


def load(tmp, rid):
    return json.loads((tmp / f'rooms/{rid}.tmj').read_text())


def save(tmp, rid, doc):
    (tmp / f'rooms/{rid}.tmj').write_text(ex.dump_tmj(doc), newline='\n')


def layer(doc, name):
    return next(l for l in doc['layers'] if l['name'] == name)


def rejects(tmp, text):
    try:
        ex.generate(tmp)
    except ex.RoomError as error:
        assert text in str(error), f'{error!r} does not mention {text!r}'
        return
    raise AssertionError(f'accepted invalid map ({text})')


def cells(source, columns):
    data, starts = (list(map(int, re.findall(r'\d+', re.search(name + r'\[\d*\] = \{(.*?)\};', source, re.S)[1])))
                    for name in (r'const u8 map_collision_\w+', r'const u16 \w+_rows'))
    return [data[at:at + columns] for at in starts]


tmp = scratch()
try:
    # Items: flags are save data, so two items cannot share one, and none may sit inside a wall.
    good = load(tmp, 'crateria_2')
    for change, text in (({'flag': 0}, 'share one flag'), ({'x': 264, 'y': 176}, 'not in open air')):
        doc = json.loads(json.dumps(good))
        item = layer(doc, 'items')['objects'][1]
        for key, value in change.items():
            if key == 'flag':
                next(p for p in item['properties'] if p['name'] == 'flag')['value'] = value
            else:
                item[key] = value
        save(tmp, 'crateria_2', doc)
        rejects(tmp, text)
    save(tmp, 'crateria_2', good)
    # Blocks: only over solid tiles, on the grid, one block a cell; their cells carry their index.
    good = load(tmp, 'crateria_4')
    for change, text in (({'x': 272}, 'not over solid'), ({'x': 244}, '8 px grid'), ({'x': 256}, 'overlaps another')):
        doc = json.loads(json.dumps(good))
        layer(doc, 'blocks')['objects'][0].update(change)
        save(tmp, 'crateria_4', doc)
        rejects(tmp, text)
    save(tmp, 'crateria_4', good)
    values = rooms[3]['values']
    assert len(rooms[2]['blocks']) == 27 and len(rooms[3]['blocks']) == 10
    assert values[14 * 160 + 30] == 6 and values[17 * 160 + 33] == 9 and values[22 * 160 + 133] == 15
    base = ex.generate(tmp)
    assert base == ex.generate(ROOT)

    # 2. Painting one tile in the editor changes exactly that cell of the C array.
    doc = load(tmp, 'crateria_2')
    data = layer(doc, 'collision')['data']
    index = 5 * 64 + 7
    data[index] = 3 if data[index] != 3 else 1
    save(tmp, 'crateria_2', doc)
    edited = ex.generate(tmp)
    before, after = cells(base['src/map_crateria_2.c'], 64), cells(edited['src/map_crateria_2.c'], 64)
    changed = [(y, x) for y in range(32) for x in range(64) if before[y][x] != after[y][x]]
    assert changed == [(5, 7)] and after[5][7] == data[index] - 1
    assert {k for k in edited if edited[k] != base[k]} == {'src/map_crateria_2.c'}

    # 3. The route of a door comes from the world graph: Landing Site east door <-> Crateria 2 west door,
    # and Landing Site west door (link 2) <-> the 92B3 corridor.
    c1 = base['src/map_crateria_1.c']
    assert '{{0, 608}, ROOM_CRATERIA_3, {1216, 112}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_RIGHT, 2}' in c1
    assert '{{0, 1120}, ROOM_CRATERIA_4, {1216, 112}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_RIGHT, 0}' in c1
    assert '{{2272, 352}, ROOM_CRATERIA_2, {24, 112}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_LEFT, 3}' in c1
    assert '{{2272, 1120}, ROOM_CRATERIA_5, {24, 112}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_LEFT, 1}' in c1
    assert c1.count('ROOM_NO_CONNECTION') == 0  # all four Landing Site doors are connected
    assert '{{0, 96}, ROOM_CRATERIA_1, {2240, 1136}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_RIGHT, 0}' in base['src/map_crateria_5.c']
    assert '{{0, 96}, ROOM_CRATERIA_1, {2240, 368}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_RIGHT, 0}' in base['src/map_crateria_2.c']
    assert '{{1248, 96}, ROOM_CRATERIA_1, {24, 624}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_LEFT, 0}' in base['src/map_crateria_3.c']
    assert '{{0, 96}, ROOM_CRATERIA_10, {1472, 112}' in base['src/map_crateria_3.c']
    assert '{{1504, 96}, ROOM_CRATERIA_3, {24, 112}' in base['src/map_crateria_10.c']
    assert '{{1248, 96}, ROOM_CRATERIA_1, {24, 1136}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_LEFT, 1}' in base['src/map_crateria_4.c']
    assert '{{480, 864}, ROOM_CRATERIA_6, {24, 112}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_LEFT, 2}' in base['src/map_crateria_4.c']
    assert base['src/map_crateria_4.c'].count('ROOM_NO_CONNECTION') == 0
    # Through a floor door she drops from the ceiling of the next room; back up, she stands on the door.
    assert '{{352, 1232}, ROOM_CRATERIA_11, {364, 26}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_UP, 4}' in base['src/map_crateria_4.c']
    assert '{{352, 16}, ROOM_CRATERIA_4, {364, 1184}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_DOWN, 0}' in base['src/map_crateria_11.c']
    assert base['src/map_crateria_11.c'].count('ROOM_NO_CONNECTION') == 3  # 99F9 and Tourian are not built
    assert len(rooms[17]['doors']) == 1  # The elevator of 97B5 is no door.
    assert '{{0, 96}, ROOM_CRATERIA_4, {448, 880}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_RIGHT, 0}' in base['src/map_crateria_6.c']
    assert '{{736, 96}, ROOM_CRATERIA_9, {24, 112}' in base['src/map_crateria_6.c']
    assert '{{0, 96}, ROOM_CRATERIA_6, {704, 112}' in base['src/map_crateria_9.c']
    assert '{{224, 96}, ROOM_CRATERIA_7, {24, 112}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_LEFT, 1}' in base['src/map_crateria_5.c']
    assert '{{0, 96}, ROOM_CRATERIA_5, {192, 112}, ROOM_DOOR_BLUE, ROOM_DOOR_FACING_RIGHT, 0}' in base['src/map_crateria_7.c']
    assert base['src/map_crateria_7.c'].count('ROOM_NO_CONNECTION') == 1  # 962A is not built
    assert base['src/map_crateria_8.c'].count('ROOM_NO_CONNECTION') == 1  # 93FE is not built

    # 4. A door without a link, an enemy and a camera zone appear in the tables.
    doc = load(tmp, 'crateria_2')
    next_id = doc['nextobjectid']
    layer(doc, 'doors')['objects'].append({
        'id': next_id, 'name': '', 'type': 'door', 'x': 64, 'y': 128, 'width': 32, 'height': 64, 'rotation': 0, 'visible': True,
        'properties': [{'name': 'color', 'type': 'string', 'value': 'red'},
                       {'name': 'facing', 'type': 'string', 'value': 'up'}]})
    layer(doc, 'enemies')['objects'].append({
        'id': next_id + 1, 'name': '', 'type': 'enemy', 'x': 200, 'y': 200, 'width': 0, 'height': 0, 'rotation': 0,
        'visible': True, 'point': True, 'properties': [{'name': 'kind', 'type': 'int', 'value': 2}]})
    layer(doc, 'camera')['objects'].append({
        'id': next_id + 2, 'name': '', 'type': 'camera_zone', 'x': 0, 'y': 0, 'width': 256, 'height': 128, 'rotation': 0,
        'visible': True, 'properties': [{'name': f'bounds_{s}', 'type': 'int', 'value': v}
                                        for s, v in zip(('left', 'top', 'right', 'bottom'), (0, 0, 512, 256))]})
    save(tmp, 'crateria_2', doc)
    source = ex.generate(tmp)['src/map_crateria_2.c']
    assert '{{64, 128}, ROOM_NO_CONNECTION, {0, 0}, ROOM_DOOR_RED, ROOM_DOOR_FACING_UP, ROOM_NO_LINK}' in source
    assert '{2, {200, 200}, 0}' in source
    assert '{{0, 0, 256, 128}, {0, 0, 512, 256}}' in source
    assert '.door_count = sizeof(crateria_2_doors)' in source and '.enemy_spawn_count = sizeof(crateria_2_enemies)' in source

    # 5. Tiled may rewrite the data array on one line; the content is what counts.
    compact = json.loads(json.dumps(doc))
    (tmp / 'rooms/crateria_2.tmj').write_text(json.dumps(compact), newline='\n')
    assert ex.generate(tmp)['src/map_crateria_2.c'] == source
    save(tmp, 'crateria_2', load(tmp, 'crateria_2'))
    assert ex.generate(tmp)['src/map_crateria_2.c'] == source

    # 6. Invalid maps stop the export instead of producing a broken room.
    good = load(tmp, 'crateria_2')

    def broken(mutate, text):
        doc = json.loads(json.dumps(good))
        mutate(doc)
        save(tmp, 'crateria_2', doc)
        rejects(tmp, text)

    broken(lambda d: layer(d, 'collision')['data'].__setitem__(0, 0), 'empty or not a collision tile')
    broken(lambda d: layer(d, 'collision')['data'].__setitem__(0, 9), 'empty or not a collision tile')
    broken(lambda d: layer(d, 'collision')['data'].pop(), 'does not cover the whole map')
    broken(lambda d: layer(d, 'collision').update(encoding='base64'), 'CSV')
    broken(lambda d: layer(d, 'spawn')['objects'][0].update(x=99999), 'spawn outside')
    broken(lambda d: layer(d, 'spawn')['objects'].clear(), 'exactly one point')
    broken(lambda d: layer(d, 'doors')['objects'][0]['properties'][2].update(value=7), 'above 0')
    broken(lambda d: layer(d, 'doors')['objects'][0]['properties'][1].update(value='left'), 'is on the left wall')
    broken(lambda d: layer(d, 'doors')['objects'][0].update(y=128), 'belongs at block (0, 6)')
    broken(lambda d: layer(d, 'doors')['objects'].clear(), 'have no door in the map')
    broken(lambda d: layer(d, 'doors')['objects'].append(json.loads(json.dumps(layer(d, 'doors')['objects'][0]))),
           'share one link')
    broken(lambda d: [p.update(value='ZZZZ') for p in d['properties'] if p['name'] == 'world_node'], 'is not a room in rooms/world.json')
    twins = [dict(id='a', node='91F8', doors=[]), dict(id='b', node='91F8', doors=[])]
    try:
        ex.resolve_routes(twins, ex.world_graph.load())
        raise AssertionError('two rooms accepted for one world_node')
    except ex.RoomError as error:
        assert 'is also used by a' in str(error)
    broken(lambda d: layer(d, 'doors')['objects'][0]['properties'][0].update(value='pink'), 'door color')
    broken(lambda d: layer(d, 'doors')['objects'][0].update(x=500), 'outside the map')
    broken(lambda d: layer(d, 'enemies')['objects'][0]['properties'][-1].update(value=70000), 'above 65535')
    broken(lambda d: layer(d, 'camera')['objects'][0].update(width=0), 'trigger is empty')
    broken(lambda d: d.update(properties=[p for p in d['properties'] if p['name'] != 'bg_image']), 'bg_image')
    broken(lambda d: d.update(width=63), 'does not cover the whole map')
    broken(lambda d: d['tilesets'][0].update(firstgid=2), 'collision.tsj')
    broken(lambda d: d.update(layers=[l for l in d['layers'] if l['name'] != 'doors']), 'missing objectgroup "doors"')

    save(tmp, 'crateria_2', good)
    (tmp / 'rooms/world.json').write_text('{"nodes": []}', newline=chr(10))
    rejects(tmp, 'world.json')
    shutil.copy(ROOT / 'rooms/world.json', tmp / 'rooms/world.json')
    shutil.copy(tmp / 'rooms/crateria_2.tmj', tmp / 'rooms/extra_room.tmj')
    rejects(tmp, 'not listed')
    (tmp / 'rooms/extra_room.tmj').unlink()

    # 7. --check notices a hand edit of a generated file (and the write mode repairs it).
    with contextlib.redirect_stdout(io.StringIO()):
        ex.main(['--root', str(tmp)])
    target = tmp / 'src/map_crateria_1.c'
    target.write_text(target.read_text().replace('2304', '2305'), newline='\n')
    with contextlib.redirect_stderr(io.StringIO()), contextlib.redirect_stdout(io.StringIO()):
        assert ex.main(['--root', str(tmp), '--check']) == 1
    with contextlib.redirect_stdout(io.StringIO()):
        ex.main(['--root', str(tmp)])
        assert ex.main(['--root', str(tmp), '--check']) == 0
finally:
    shutil.rmtree(tmp, ignore_errors=True)

print('PASS room exporter: generated files up to date, edits regenerate, invalid maps rejected')
