"""Bake fixed perspective artwork onto bounded, rectangular surfaces."""
from pathlib import Path
from math import sqrt


def clip(points, axis, boundary, sign):
    result = []
    for a, b in zip(points, points[1:] + points[:1]):
        da, db = sign*(a[axis]-boundary), sign*(b[axis]-boundary)
        if da >= 0:
            result.append(a)
        if (da >= 0) != (db >= 0):
            t = da / (da-db)
            result.append(tuple(x+t*(y-x) for x,y in zip(a,b)))
    return result


def project(p, eye, axis, plane):
    t = (plane-eye[axis])/(p[axis]-eye[axis])
    return tuple(x+t*(y-x) for x,y in zip(eye,p))


def paint(points, eye, axis, plane, bounds):
    # Clip source faces behind the receiving surface before perspective division.
    points = clip(points,axis,plane,1 if plane>eye[axis] else -1)
    points = [project(p,eye,axis,plane) for p in points]
    for dim,low,high in bounds:
        points = clip(clip(points,dim,low,1),dim,high,-1)
    if len(points)==4:
        yield points
    else:
        for i in range(1,len(points)-1):
            yield [points[0],points[i],points[i+1],points[i+1]]


def diffuse(points):
    # Match the diffuse term of SchoolRenderer so the gate edge casts no false seam.
    a,b,c=points[:3]
    u=[y-x for x,y in zip(a,b)]
    v=[y-x for x,y in zip(a,c)]
    n=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
    norm=sqrt(sum(x*x for x in n))
    dot=(-.8*n[0]+n[1]+.35*n[2])/(max(1e-12,norm)*sqrt(1+.8**2+.35**2))
    return .70+.30*max(0,dot)


def painted_color(source, patch, color):
    ratio=diffuse(source)/diffuse(patch)
    return tuple(c*ratio for c in color)


def save(name, faces):
    def vec(v):
        return '{'+','.join(f'{x:.6f}f' for x in v)+'}'
    rows = ['// Generated projection geometry. Edit the corresponding design/bake_*.py source.']
    for tag, points, rgb in faces:
        prefix = '' if tag is None else str(tag)+','
        rows.append('{'+prefix+','.join(vec(v) for v in [*points,rgb])+'},')
    (Path(__file__).resolve().parents[1]/name).write_bytes(('\n'.join(rows)+'\n').encode('ascii'))
