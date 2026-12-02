"""Build the yard that appears in the mirror and receives the reversing car."""
from math import cos, pi, sin
from projection_mesh import save

# Surface tags are consumed by OfficeTrafficDraw.
YARD, PLINTH, WALL_PAINT = 0, 1, 2

G = -41.65


def alley():
    def floor(x0, x1, z0, z1, h, colour):
        return (YARD, [(x0,G+h,z0),(x0,G+h,z1),(x1,G+h,z1),(x1,G+h,z0)], colour)

    def end_wall(x, z0, z1, h0, h1, colour):
        return (YARD, [(x,G+h0,z0),(x,G+h0,z1),(x,G+h1,z1),(x,G+h1,z0)], colour)

    def side_wall(z, x0, x1, h0, h1, colour):
        return (YARD, [(x0,G+h0,z),(x0,G+h1,z),(x1,G+h1,z),(x1,G+h0,z)], colour)

    stone=(.64,.59,.48)
    shadow=(.16,.21,.23)
    brick=(.60,.38,.27)
    lintel=(.43,.48,.46)
    light=(1.,.87,.58)

    # Shade at the threshold gives way to a sunlit turning court.
    for left,right in ((-28,-23),(-23,-10.1)):
        yield floor(left,right,-120,-101.9,.026,(.22,.26,.27))
    yield floor(-18.4,-10.15,-110,-101.95,.039,(.48,.43,.33))
    yield side_wall(-115.6,-23,-20.7,0,4.1,(.29,.35,.35))
    yield side_wall(-108.9,-23,-18.9,0,4.25,brick)
    yield end_wall(-18.9,-108.9,-102.9,0,4.25,(.66,.44,.30))
    yield side_wall(-102.9,-23,-18.9,0,4.25,stone)
    yield floor(-23,-18.9,-108.9,-102.9,4.25,stone)
    # A dark entrance lintel, a closer brick corner and a bright recessed doorway
    # give the small reflected image three distinct, overlapping silhouettes.
    yield floor(-23,-20.9,-115.6,-108.9,3.9,(.24,.29,.29))
    yield end_wall(-20.9,-115.6,-108.9,3.9,4.35,lintel)
    yield side_wall(-108.92,-22.3,-20.25,.76,2.6,shadow)
    for x in (-22.14,-21.29):
        yield side_wall(-108.95,x,x+.67,1.11,2.44,(.44,.57,.57))
    yield side_wall(-108.98,-22.44,-20.14,.73,.87,stone)
    for y in (.45,1.15,1.85,2.55,3.25):
        yield end_wall(-18.87,-108.88,-106.65,y,y+.06,(.49,.32,.26))
    yield end_wall(-10.2,-120,-101.9,0,5.9,(.64,.52,.40))
    yield end_wall(-10.23,-120,-101.9,0,.57,(.37,.36,.32))
    for z in (-116.4,-112.9,-109.4,-105.9):
        yield end_wall(-10.25,z,z+1.8,2.65,4.65,shadow)
        yield end_wall(-10.28,z+.11,z+1.69,2.81,4.48,(.48,.62,.64))
        yield end_wall(-10.31,z+.84,z+.96,2.8,4.5,lintel)
        yield end_wall(-10.33,z-.10,z+1.9,2.54,2.7,stone)
    # The loading door is set back behind a second frame at the far end of the bend.
    yield side_wall(-103.2,-18.9,-10.2,0,5.1,(.85,.66,.46))
    yield side_wall(-103.24,-16.9,-12.0,.04,3.65,(.21,.27,.27))
    yield side_wall(-103.28,-16.64,-12.25,.10,3.38,(.34,.43,.43))
    for y in (.53,1.,1.47,1.94,2.41,2.88):
        yield side_wall(-103.31,-16.64,-12.25,y,y+.055,(.25,.32,.33))
    yield side_wall(-103.45,-17.2,-11.72,3.65,3.90,stone)
    yield side_wall(-103.48,-15.67,-13.24,3.98,4.14,light)
    for x,z in [(-21.6,-112.6),(-15.9,-105.35)]:
        yield floor(x-.21,x+.21,z-.86,z+.86,3.82,shadow)
        yield floor(x-.15,x+.15,z-.65,z+.65,3.79,light)

    # Same centreline as the reversing car after it crosses the wall:
    # straight to x=-19, then a 4.5 metre radius bend into the pocket.
    def pavement(distance,side,h):
        if distance<=9:
            return (-28+distance,G+h,-112+side)
        angle=min((distance-9)/4.5,pi/2)
        radius=4.5-side
        return (-19+radius*sin(angle),G+h,-107.5-radius*cos(angle)+max(0,distance-9-4.5*pi/2))
    def strip(a,b,l,r,h,colour):
        return (PLINTH if a<9 else WALL_PAINT),[pavement(a,l,h),pavement(b,l,h),pavement(b,r,h),pavement(a,r,h)],colour
    end=9+4.5*pi/2
    samples=[3,5,9]+[9+4.5*pi*i/32 for i in range(1,17)]+[end+3.65]
    for a,b in zip(samples,samples[1:]):
        yield strip(a,b,-2.35,2.35,.055,(.24,.29,.30))
        for side in [-2.35,2.35]:
            # Leave the outer edge flush where the forward route rejoins the service lane.
            if side<0 and a>=9:
                continue
            yield strip(a,b,side-.13,side+.13,.23,stone)
            edge=side+(.13 if side<0 else -.13)
            yield (PLINTH if a<9 else WALL_PAINT),[pavement(a,edge,.055),pavement(b,edge,.055),
                        pavement(b,edge,.23),pavement(a,edge,.23)],(.32,.34,.31)
        for l,r in [(-2.06,-1.88),(1.88,2.06)]:
            yield strip(a,b,l,r,.078,(.93,.81,.55))
    for a in (3.4,5.8,9.4,12.9,16.4):
        yield strip(a,a+1.15,-.065,.065,.069,(.88,.81,.62))


if __name__=='__main__':
    save('OfficeAlleyMesh.inc',alley())
