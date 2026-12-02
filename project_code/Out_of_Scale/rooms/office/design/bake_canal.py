"""Build one concrete canal, then paint its driver-view projection onto the deck."""
from math import cos, sin, tau
from random import Random
from projection_mesh import paint, painted_color, save

G, FAR = -41.65, -203.0
WATER = G-2
EYE = (-35.6,-40,-180)


def bank(x0,x1,y0,y1,z):
    return [(x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z)]


def canal():
    rng = Random(41)
    yield [(-44,WATER,-188),(-24,WATER,-188),(-24,WATER,FAR),(-44,WATER,FAR)], (.16,.33,.35), 0
    # Long reflections break at different places along the same water surface.
    for i in range(76):
        x,z = rng.uniform(-44,-24),rng.uniform(FAR+.2,-188.1)
        width=rng.uniform(.12,.78)
        yield [(x,WATER+.009,z),(x+width,WATER+.009,z+.025),
               (x+width*.74,WATER+.009,z+.055),(x+.05,WATER+.009,z+.032)], (.22,.40,.40), 1
    for i in range(5):
        y=WATER+i*.4
        light=.26+i*.031
        yield bank(-44,-24,y,y+.4,FAR+.018), (light,light+.045,light+.033), 0
    # Uneven wet edge and concrete formwork joints run across both lanes.
    for i in range(40):
        x=-44+i*.5
        tide=lambda a: WATER+.22+.048*sin(1.6*a)+.032*sin(3.3*a)
        yield [(x,WATER,FAR+.038),(x+.5,WATER,FAR+.038),(x+.5,tide(x+.5),FAR+.038),(x,tide(x),FAR+.038)], (.20,.28,.26), 1
    for x in [-41.7,-38.6,-35.5,-32.4,-29.3,-26.2]:
        yield bank(x,x+.023,WATER+.23,G,FAR+.045),(.24,.28,.27),1
    # A single outfall has a dark bore, concrete lip and short mineral streak.
    cx,cy=-28.8,G-.77
    yield bank(cx-.19,cx+.21,WATER+.18,cy,FAR+.05),(.28,.32,.29),2
    for i in range(24):
        a,b=tau*i/24,tau*(i+1)/24
        def rim(t,r,z):
            return cx+cos(t)*r,cy+sin(t)*r,FAR+z
        yield [rim(a,.49,.09),rim(b,.49,.09),rim(b,.37,.11),rim(a,.37,.11)], (.48,.49,.43),3
        yield [rim(a,.37,.10),rim(b,.37,.10),(cx,cy,FAR+.08),(cx,cy,FAR+.08)], (.105,.15,.15),3
    # Rusted iron access rungs give a vertical scale on the opposite bank.
    for i in range(5):
        y=G-.23-i*.31
        yield bank(-37.1,-36.57,y-.045,y+.015,FAR+.1),(.35,.27,.20),3


def faces():
    for points, color, layer in canal():
        yield None, points, color
        # Both driver-facing edges receive paint so the slab silhouette is hidden.
        offset=.004+layer*.002
        for axis,plane,bounds in [
                (1,G+offset,[(0,-33.3,-28.7),(2,FAR,-188)]),
                (0,-33.3-offset,[(1,G-.44,G+.004),(2,FAR,-188)]),
                (2,-188+offset,[(0,-33.3,-28.7),(1,G-.44,G+.004)])]:
            for triangle in paint(points,EYE,axis,plane,bounds):
                yield None, triangle, painted_color(points,triangle,color)


if __name__ == '__main__':
    save('OfficeCanalMesh.inc',faces())
