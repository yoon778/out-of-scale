"""Blender background pass for the playable environment, before GPU triangulation.

Run from the game project: blender -b --factory-startup -P rooms/shared/design/quad_environment.py -- OUTPUT_DIR
Writes separate editable scenes, game includes and a report. Never overwrites the input .blend files.
"""
import collections
import json
from pathlib import Path
import runpy
import sys

import bmesh
import bpy
from mathutils import Vector

sys.dont_write_bytecode = True
ROOMS = Path(__file__).resolve().parents[2]


def assets(kind):
    source = bpy.context.scene.objects
    if kind == 'Home':
        # Furniture collections that are instanced in Blender are drawn separately in game.
        source = {o for c in bpy.data.collections if c.name[:2].isdigit() for o in c.objects}
    for o in sorted(source, key=lambda ob: ob.name):
        if o.type != 'MESH' or (kind != 'Home' and o.hide_render):
            continue
        if kind == 'Home':
            group = o.users_collection[0].name.split(' | ')[-1]
            # Keep in sync with bedroomMesh() in HomeRoom.cpp. Retired dioramas are not instances in this scene.
            if group not in ('Interior','Shell','IntactWall','Shelf','CabinetLeftDoor',
                             'CabinetRightDoor','LockSocket','PictureDoor','Crate'):
                continue
        if kind == 'Military' and o.name.startswith(('Barracks storage', 'Barracks gun cabinet')):
            continue
        if kind == 'Parade' and o.name == 'Tank':
            continue
        yield o


def rectangles(objects):
    # Only compare parallel, co-directed planar rectangles in the same assembly.
    # In particular, never trim an alternate wall against its intact version.
    planes = collections.defaultdict(list)
    for obj in objects:
        group = obj.users_collection[0].name
        if group.split(' | ')[-1] in ('Shell', 'Interior', 'IntactWall'):
            group = 'bedroom'
        if obj.get('game_prop'):
            group = obj['game_prop']
        pts = [obj.matrix_world @ v.co for v in obj.data.vertices]
        for f in obj.data.polygons:
            if len(f.vertices) != 4:
                continue
            vs = [pts[i] for i in f.vertices]
            lo = [min(p[i] for p in vs) for i in range(3)]
            hi = [max(p[i] for p in vs) for i in range(3)]
            axis = min(range(3), key=lambda i: hi[i] - lo[i])
            if hi[axis] - lo[axis] > 1e-5:
                continue
            u, v = (axis + 1) % 3, (axis + 2) % 3
            n = (vs[1] - vs[0]).cross(vs[3] - vs[0])
            if n.length < 1e-9 or any(min(abs(p[i]-lo[i]),abs(p[i]-hi[i]))>1e-6
                                      for p in vs for i in (u,v)):
                continue
            direction = 1 if n[axis] > 0 else -1
            key = (group, axis, round(lo[axis], 5), direction)
            for low, high, other, face in planes[key]:
                if all(min(hi[i], high[i]) - max(lo[i], low[i]) > 1e-5 for i in (u, v)):
                    yield (other, face), (obj, f.index), axis, direction
            planes[key].append((lo, hi, obj, f.index))


def trim_boxes(objects):
    # Recess the end of one solid, never translate a whole object or pull apart
    # shared bevels. Only move a rectangular end with four parallel return edges.
    cache = {}
    def thickness(obj, face, axis, direction):
        if obj not in cache:
            adj = collections.defaultdict(list)
            for edge in obj.data.edges:
                a, b = edge.vertices
                adj[a].append(b)
                adj[b].append(a)
            cache[obj] = adj
        depth = []
        for i in obj.data.polygons[face].vertices:
            if len(cache[obj][i]) != 3:
                return 0
            for j in cache[obj][i]:
                d = obj.matrix_world.to_3x3() @ (obj.data.vertices[i].co - obj.data.vertices[j].co)
                if abs(d[axis]) > 1e-5:
                    if abs(d.length - abs(d[axis])) > 1e-6:
                        return 0
                    depth.append(d[axis]*direction)
        return min(depth) if len(depth) == 4 else 0

    # Terminate the cross bars of thin stripes at the long bar instead of
    # thinning the paint until export rounding collapses its two sides.
    ends = {}
    for a, b, axis, direction in rectangles(objects):
        if axis != 2 or direction < 0:
            continue
        for (obj, face), (other, second) in ((a,b),(b,a)):
            if not obj.name.startswith(('Rug woven end','Paved parade square')):
                continue
            ids = obj.data.polygons[face].vertices
            coords = [(obj.matrix_world @ obj.data.vertices[i].co) for i in ids]
            xs = [p.x for p in coords]
            if max(xs)-min(xs)<1 or max(p.y for p in coords)-min(p.y for p in coords)>.1:
                continue
            bar = [(other.matrix_world @ other.data.vertices[i].co).x for i in other.data.polygons[second].vertices]
            if max(bar)-min(bar)>.12:
                continue
            for i,x in zip(ids,xs):
                if min(bar)<x<max(bar):
                    target = max(bar) if x==min(xs) else min(bar)
                    ends[obj,i] = target
    for (obj,i),target in list(ends.items()):
        p = obj.data.vertices[i].co
        for edge in obj.data.edges:
            if i in edge.vertices[:]:
                j = sum(edge.vertices)-i
                if (obj.data.vertices[j].co.xy-p.xy).length < 1e-6:
                    ends[obj,j] = target
    for (obj,i),x in ends.items():
        p = obj.matrix_world @ obj.data.vertices[i].co
        p.x = x
        obj.data.vertices[i].co = obj.matrix_world.inverted() @ p
    moves = 0
    for iteration in range(8):
        chosen = {}
        for a, b, axis, direction in rectangles(objects):
            if a in chosen or b in chosen:
                continue
            for obj, face in sorted((a,b), key=lambda item: thickness(*item,axis,direction), reverse=True):
                if thickness(obj, face, axis, direction) < .0025:
                    continue
                chosen[obj, face] = min(.002, thickness(obj, face, axis, direction)*.25)
                break
        if not chosen:
            break
        for obj, face in sorted(chosen, key=lambda item:(item[0].name,item[1])):
            f = obj.data.polygons[face]
            matrix = obj.matrix_world.to_3x3()
            normal = (matrix.inverted().transposed() @ f.normal).normalized()
            delta = matrix.inverted() @ (normal * chosen[obj, face])
            for i in f.vertices:
                obj.data.vertices[i].co -= delta
            moves += 1
        for obj, _ in chosen:
            obj.data.update()
    return moves, len(ends)


def inspect(bm):
    return collections.Counter(
        faces=len(bm.faces), nonquads=sum(len(f.verts)!=4 for f in bm.faces),
        boundary=sum(e.is_boundary for e in bm.edges),
        nonmanifold=sum(len(e.link_faces)>2 for e in bm.edges),
        flipped=sum(e.is_manifold and not e.is_contiguous for e in bm.edges),
        degenerate=sum(f.calc_area()<1e-12 for f in bm.faces),
        triangles=sum(len(f.verts)-2 for f in bm.faces))


def retopologize(obj):
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    before = inspect(bm)
    if before['boundary']:
        # Weld only genuine seams, never glue adjacent solids sharing an edge.
        trial = bm.copy()
        bmesh.ops.remove_doubles(trial, verts=[v for v in trial.verts if v.is_boundary], dist=1e-6)
        stats = inspect(trial)
        if stats['nonmanifold'] == stats['flipped'] == 0 and stats['boundary'] < before['boundary']:
            bm.free()
            bm = trial
        else:
            trial.free()
    if not before['boundary'] and not before['nonmanifold'] and bm.calc_volume(signed=True)<0:
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    # Give free fabric edges and fan blades a back and a thin rim. Flat terrain,
    # foliage cards, markings, stars and fabric prints are intentional sheets.
    if before['boundary'] and any(word in obj.name.lower() for word in
            ('duvet','pillow','cushion','throw','curtain','fan curved blade','folded fabric brim')):
        if any(e.is_boundary for e in bm.edges):
            bmesh.ops.solidify(bm,geom=list(bm.faces),thickness=.001)
            bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    # A linear split keeps all original corners. Leave disjoint quad islands alone.
    pending = set(bm.faces)
    while pending:
        stack = [pending.pop()]
        island = []
        while stack:
            face = stack.pop()
            island.append(face)
            for edge in face.edges:
                for other in edge.link_faces:
                    if other in pending:
                        pending.remove(other)
                        stack.append(other)
        odd = [f for f in island if len(f.verts)!=4]
        if not odd:
            continue
        bad = [f for f in odd if len(f.verts)>4 and not all(loop.is_convex for loop in f.loops)]
        if bad:
            island = [f for f in island if f not in bad] + bmesh.ops.triangulate(bm, faces=bad)['faces']
        split = any(len(f.verts)%2 for f in island)
        mid = {}
        for f in sorted(island, key=lambda face:face.index):
            if len(f.verts)==4 and not split:
                continue
            vs = list(f.verts)
            center = bm.verts.new(f.calc_center_median())
            if split:
                for e in f.edges:
                    if e not in mid:
                        mid[e] = bm.verts.new((e.verts[0].co+e.verts[1].co)*.5)
                faces = [(loop.vert,mid[loop.edge],center,mid[loop.link_loop_prev.edge]) for loop in f.loops]
            else:
                faces = [(center,vs[i],vs[i+1],vs[(i+2)%len(vs)]) for i in range(0,len(vs),2)]
            for verts in faces:
                child = bm.faces.new(verts, f)
                if bm.loops.layers.uv:
                    for loop in child.loops:
                        loop.copy_from_face_interp(f)
            bm.faces.remove(f)
    for e in list(bm.edges):
        if not e.link_faces:
            bm.edges.remove(e)
    bm.normal_update()
    after = inspect(bm)
    if after['nonquads'] or after['degenerate']>before['degenerate'] or after['nonmanifold']>before['nonmanifold']:
        raise ValueError((obj.name,before,after))
    if not after['boundary'] and not after['nonmanifold'] and bm.calc_volume(signed=True)<0:
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(obj.data)
    obj.data.update()
    bm.free()
    return before,after


def build(kind, out):
    folder = ROOMS / ('home' if kind=='Home' else 'military') / 'design'
    source = folder / {'Military':'군대 방 맵.blend','Parade':'연병장.blend','Home':'내 방.blend'}[kind]
    if out == folder:
        raise ValueError('Output must be separate from the Blender source')
    bpy.ops.wm.open_mainfile(filepath=str(source),load_ui=False)
    objects = list(assets(kind))
    for obj in objects:
        if obj.data.users > 1:
            obj.data = obj.data.copy()
    if kind == 'Parade':
        # Extend the long painted edge lines down to the asphalt; keep the top surface fixed.
        pavement = bpy.data.objects['Paved parade square and parking lines'].data
        for vert in pavement.vertices:
            x,y,z = vert.co
            if abs(z-.002)<1e-6 and (abs(abs(x)-26.60)<.031 or abs(abs(x)-2.32)<.028):
                vert.co.z = -.001
        pavement.update()
    stats = {'objects':len(objects),'before':collections.Counter(),'after':collections.Counter()}
    stats['overlap_before'] = sum(1 for _ in rectangles(objects))
    stats['trimmed'],stats['stripe_vertices'] = trim_boxes(objects)
    for o in objects:
        if o.name in ('Barracks ref | Clock face','Barracks ref | Clock frame'):
            if sum(p.center.dot(p.normal)*p.area for p in o.data.polygons)<0:
                o.data.flip_normals()
                o.data.update()
    stats['overlap_after'] = sum(1 for _ in rectangles(objects))
    # The GPU uses the equivalent coarse surface before the linear face splits.
    # This keeps silhouette, bevel widths and the cost of flat surfaces stable.
    bpy.context.view_layer.update()
    target = out/(kind+'Geometry.inc')
    script = folder/('export_parade_geometry.py' if kind=='Parade' else 'export_geometry.py')
    sys.argv=['blender','--','--output',str(target)]
    runpy.run_path(str(script),run_name='__main__')
    stats['uv_layers_before'] = sum(len(o.data.uv_layers) for o in objects)
    for o in objects:
        a,b = retopologize(o)
        stats['before'].update(a)
        stats['after'].update(b)
    bpy.context.view_layer.update()
    stats['uv_layers_after'] = sum(len(o.data.uv_layers) for o in objects)
    print(kind,stats,flush=True)
    stats['quad_overlap_after'] = sum(1 for _ in rectangles(objects))
    if stats['overlap_after'] or stats['quad_overlap_after'] or stats['uv_layers_before'] != stats['uv_layers_after']:
        raise ValueError(f'{kind}: check overlapping rectangles and UV layers before publishing')
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(out/source.name),copy=True,compress=True)
    return stats


if __name__ == '__main__':
    output = Path(sys.argv[sys.argv.index('--')+1]).resolve()
    output.mkdir(parents=True,exist_ok=True)
    report = {kind:build(kind,output) for kind in ('Home','Military','Parade')}
    (output/'environment-audit.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
