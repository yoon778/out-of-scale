"""Reject faces collapsed by the coordinate precision used in game includes."""


def collapsed(corners, digits):
    scale = 10 ** digits
    a, b, c = ([round(round(float(x), digits) * scale) for x in p] for p in corners)
    u = [x - y for x, y in zip(b, a)]
    v = [x - y for x, y in zip(c, a)]
    return all(u[i] * v[j] == u[j] * v[i] for i, j in ((0, 1), (1, 2), (2, 0)))
