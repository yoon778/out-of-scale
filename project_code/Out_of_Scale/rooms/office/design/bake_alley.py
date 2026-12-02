"""Project a service alley onto the sliding gate and the recessed roller shutter."""
from math import cos, pi, sin, sqrt
from projection_mesh import paint, painted_color, project, save

G = -41.65
SEAT=(-31.,-40.,-119.)
MIRROR=(-30.73,-39.545,-120.04)
FOCUS=(-19.,G+.16,-112.)
NEAR_X, FAR_X=-27.35,-23.16


def unit(v):
    length=sqrt(sum(x*x for x in v))
    return tuple(x/length for x in v)


def sub(a,b):
    return tuple(x-y for x,y in zip(a,b))


def reflected_eye(lean):
    correct=(SEAT[0],*SEAT[1:])
    normal=unit(tuple(x+y for x,y in zip(unit(sub(correct,MIRROR)),unit(sub(FOCUS,MIRROR)))))
    eye=(SEAT[0]+lean,*SEAT[1:])
    d=sum(x*y for x,y in zip(sub(eye,MIRROR),normal))
    return tuple(x-2*d*y for x,y in zip(eye,normal))


def ground(x0,x1,z0,z1,y):
    return [(x0,y,z0),(x1,y,z0),(x1,y,z1),(x0,y,z1)]


def alley():
    def rear(z0,z1,y0,y1,x):
        return [(x,y0,z0),(x,y0,z1),(x,y1,z1),(x,y1,z0)]
    yield rear(-120,-104,G,G+6,-12.45),(.33,.40,.39),0
    yield rear(-115.8,-110.8,G,G+3.35,-12.49),(.23,.29,.29),1
    for i in range(13):
        y=G+.16+i*.24
        yield rear(-115.8,-110.8,y,y+.029,-12.51),(.34,.40,.38),2
    yield rear(-116.05,-110.55,G+3.35,G+3.56,-12.58),(.48,.46,.37),2
    # The bend beyond the shutter is marked with the same colours as the road stripe.
    yield rear(-111.8,-105.9,G+.62,G+1.84,-12.61),(.08,.46,.42),3
    for z in (-110.9,-109.4,-107.9):
        for y0,y1,dz0,dz1 in [(.79,1.23,0,-.46),(1.23,1.67,-.46,0)]:
            yield [(-12.64,G+y0,z+dz0),(-12.64,G+y0,z+dz0+.35),
                   (-12.64,G+y1,z+dz1+.35),(-12.64,G+y1,z+dz1)],(.99,.92,.71),4
    yield ground(-28,-12.46,-120,-104,G+.027),(.21,.25,.25),1
    # Follow the service lane around the loading bay and into the side street.
    bend_end = 8+2*pi
    def path(distance, offset, height):
        if distance<=8:
            return (-28+distance,height,-112+offset)
        angle=min((distance-8)/4,pi/2)
        return (-20+(4+offset)*sin(angle),height,
                -116+(4+offset)*cos(angle)-max(0,distance-bend_end))
    samples = [0,8]+[8+i*pi/8 for i in range(1,17)]+[bend_end+8]
    def strip(a,b,inner,outer,height):
        return [path(a,inner,height),path(b,inner,height),path(b,outer,height),path(a,outer,height)]
    for a,b in zip(samples,samples[1:]):
        for curb in [-1.85,1.85]:
            yield strip(a,b,curb-.18,curb+.18,G+.16),(.57,.58,.53),3
            edge=curb+(.18 if curb<0 else -.18)
            yield [path(a,edge,G+.025),path(b,edge,G+.025),
                   path(b,edge,G+.16),path(a,edge,G+.16)],(.35,.39,.37),2
        yield strip(a,b,-1.49,-1.22,G+.043),(.13,.17,.17),2
    for i in range(72):
        a=i*.28
        yield strip(a,a+.055,-1.48,-1.23,G+.049),(.45,.46,.40),3
    for i in range(12):
        a=i*1.65
        yield strip(a,a+.77,-.044,.044,G+.046),(.71,.64,.43),2
    # A turquoise dispatch stripe bends around the loading dock. Project its cream
    # chevrons from the same road as the curbs so they survive opening the gate.
    for a,b in zip(samples,samples[1:]):
        yield strip(a,b,.25,1.14,G+.051),(.12,.53,.48),2
    for a in [3,6,9,12,15,18]:
        for inner,outer,start,end in [(.32,.695,a,a+.40),(.695,1.07,a+.40,a)]:
            yield [path(start,inner,G+.06),path(start+.25,inner,G+.06),
                   path(end+.25,outer,G+.06),path(end,outer,G+.06)],(.96,.88,.63),3
    for i in range(7):
        x=-22.1+i*1.15
        yield [(x,G+.042,-115.4),(x+.14,G+.042,-115.4),
               (x+.85,G+.042,-114.22),(x+.71,G+.042,-114.22)],(.69,.62,.42),2


def faces():
    eye=reflected_eye(0)
    lip=project((-19,G+.16,-112),eye,0,NEAR_X)[1]
    for points,color,layer in alley():
        yield 0,points,color
        for tag,x,y0,y1,z0,z1 in [(1,NEAR_X,G,lip,-119.6,-114.8),
                                  (2,FAR_X,G,G+4.3,-116.90,-107.10)]:
            for triangle in paint(points,eye,0,x-.004-layer*.002,
                                  [(1,y0,y1),(2,z0,z1)]):
                yield tag,triangle,painted_color(points,triangle,color)

        # The driver can also see the narrow cap of the sliding gate.
        for triangle in paint(points,eye,1,lip+.002+layer*.001,
                              [(0,NEAR_X,NEAR_X+.15),(2,-119.6,-114.8)]):
            yield 1,triangle,painted_color(points,triangle,color)


if __name__=='__main__':
    save('OfficeAlleyMesh.inc',faces())
