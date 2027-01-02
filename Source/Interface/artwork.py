"""V7.2 vector plates for both escape HUD styles. Both follow the same 96 px radius, 300掳 travel."""
from math import cos, sin, pi, radians, hypot

from swf import Movie

DARK = "0c0c0d"
WHITE = "fffcf5"
STEEL = [(0, "eeeae0"), (.32, "a2a2a3"), (.55, "c6c4bf"), (1, "858584")]
SILVER = [(0, "fffcf2"), (1, "c5c5c3")]
BONE = [(0, "fff5df"), (.69, "ede3cc"), (1, "d7c8ac")]
FEATHER = [(0, "968d7c"), (.38, "b6aa92"), (.66, "e5d7bc"), (.80, "eee2ca"), (1, "ddceaf")]
WELL = [(0, "333438e6"), (.14, "0b0c0ee6"), (.64, "1f2022e6"), (.83, "141519e6"), (1, "424245e6")]
BRASS = [(0, "815126"), (.24, "e7ac4e"), (.66, "ffdc86"), (.84, "ffebac"), (1, "bb7229")]
GHOST = [(0, "424348"), (.71, "787979"), (1, "46464a")]
SLATE = [(0, "171d21"), (.21, "323d46"), (.64, "53636a"), (.82, "798686"), (1, "29343b")]
LENGTH = 96 * radians(300)
LEFT = -220
RIGHT = LEFT + LENGTH

FIST = (
    "M-36 -19 L-31 -29 L-21 -29 L-21 -9 L-24 -5 L-34 -6 Z M-17 -32 L-12 -37 H-4 L-2 -33 V-10 L-9 -6 L-17 -9 Z M2 -38 L9 -41 L17 -37 L16 -20 L2 -16 Z M21 -34 L29 -35 L35 -29 L35 -18 L21 -20 Z",
    "M-32 -1 L-21 -1 L-19 -5 L-9 -2 L-3 -4 Q-1 5 12 6 Q1 11 1 23 L12 10 L22 5 L18 -1 L8 0 L1 -4 L1 -10 L21 -16 L36 -12 L34 9 L22 23 L-18 23 L-31 10 Z M-20 28 H22 L19 43 L6 39 L-6 44 L-20 40 Z",
)
BOUND_FIST = (
    "M-28 -28 L-24 -37 L-18 -38 L-15 -35 L-16 -24 L-27 -21 Z M-11 -39 L-4 -45 L2 -41 L1 -24 L-5 -20 L-11 -22 Z M6 -40 L14 -40 L18 -36 L17 -18 L13 -15 L6 -18 Z M22 -32 L28 -30 L31 -24 L30 -14 L25 -10 L21 -13 Z",
    "M-31 -15 L-12 -19 L4 -14 L-2 -7 L-15 -6 Q0 -3 7 10 L4 0 L11 -9 L19 -10 L22 -6 L30 -7 L25 4 L17 13 L-18 13 L-30 1 Z M-17 34 L-4 36 L0 33 L6 36 L16 34 L16 42 L0 48 L-17 43 Z",
    "M-46 1 Q-36 18 -2 17 L-11 24 L-5 30 Q-39 32 -46 1 Z M-31 18 L-26 24 L-22 23 L-26 18 Z M-20 20 L-17 26 L-13 25 L-16 20 Z M8 17 Q37 15 46 1 Q41 30 4 30 L12 23 L5 23 Z M27 19 L22 25 L27 24 L31 17 Z",
)
FLECKS = "M-40 -10 L-33 4 L-40 0 Z M-52 13 L-39 25 L-48 23 Z M-36 29 L-26 35 L-36 33 Z"
# V7.2 badge paths. Cubics and circular cutouts use quadratic Flash edges.
BLADE = "M-9 -48 L10 -26 Q14 -22 14 -14 L12 10 H19 L23 16 H7 Q0 23 5 37 L10 39 L7 46 L-7 49 L-12 43 L-8 38 V18 L-19 20 L-17 13 L-9 10 Z M-4 -32 L-4 3 H0 L1 -23 Z M9 -14 L5 5 L9 3 Z"
PICKS = "M-47 27 L-18 4 L-13 4 L23 -26 L24 -38 L29 -41 L33 -25 L-9 11 L-10 17 L-34 38 L-42 35 Z M-39 -32 L-28 -42 L-23 -38 L-30 -32 L-4 -11 L-10 -6 Z M12 0 L40 23 L42 31 L34 37 L6 12 L5 6 Z"
HAMMER = "M-30 -33 H-14 L-10 -37 H10 L14 -33 H34 L37 -11 H14 L9 -8 H7 V32 L10 39 L5 46 H-6 L-10 39 L-6 33 V-8 H-10 L-15 -11 H-30 L-43 -22 Z M-20 -28 L-34 -22 L-20 -17 Z M-6 -23 L0 -16 L6 -23 L0 -30 Z M-3 -3 V28 L0 32 V-5 Z"
KEY = "M-19 -31 Q-21 -44 -10 -47 Q0 -54 10 -47 Q21 -44 19 -31 Q25 -14 7 -12 L6 -7 H10 V-2 H5 V19 H22 V27 H16 V33 H22 V41 H6 L0 49 L-6 42 V-2 H-10 V-7 H-6 L-7 -12 Q-25 -14 -19 -31 Z M0 -42 L-11 -34 L-9 -26 L0 -20 L9 -26 L11 -34 Z"
SEAX = "M-9 -54 Q-6.217 -48.453 -1.439 -43.938 Q3.339 -39.422 8.212 -35 Q13.086 -30.578 16.158 -25.312 Q19.229 -20.047 18.6 -13 Q17.6 0 6 9 L-12 8 Q-4 -8 -7 -20 Q-14 -38 -9 -54 Z M-4 -38 Q5 -21 0 5 Q15 -18 -4 -38 Z"
HILT = "M-27 16 L-15 9 L8 13 Q17 15 22 6 L25 17 L18 23 L6 20 L-1 30 L-4 36 L1 42 L-7 51 L-21 44 L-16 38 L-12 34 L-10 22 L-15 17 L-21 22 Z M-5 17 L-8 28 L1 19 Z M-11 40 L-15 43 L-8 46 L-6 42 Z"
PLAIT = "M-49 -23 Q-39 -12 -18 -21 L-10 -16 L-17 -13 L-14 -9 Q-43 -1.8 -49 -23 Z M-36 -13 L-33 -9 L-30 -10 L-32 -14 Z M-27 -14 L-24 -9 L-21 -10 L-23 -15 Z M18 11 L25 13 L23 8 Q34 16 50 9 Q39 29.5 21 21 L17 17 Z M30 15 L26 21 L29 22 L33 16 Z M39 14 L36 20 L39 19 L41 14 Z"
LOCK = (
    "M-13 -18 V-24 Q-12.664 -35.625 -6.281 -41.438 Q0.102 -47.25 8.5 -47.25 Q16.898 -47.25 23.281 -41.438 Q29.664 -35.625 30 -24 V-18 H21 V-24 Q20.805 -30.75 17.094 -34.125 Q13.383 -37.5 8.5 -37.5 Q3.617 -37.5 -0.094 -34.125 Q-3.805 -30.75 -4 -24 V-18 Z",
    "M-20 10 V-8 L-14 -13 L8 -15 L30 -13 L36 -8 V21 L30 27 L8 37 L-13 28 L0 18 L-2 25 H18 L14 14 Q17.05 12.609 19.048 9.917 Q21.045 7.224 21.492 3.902 Q21.938 0.579 20.721 -2.545 Q19.505 -5.669 16.93 -7.816 Q14.354 -9.962 11.062 -10.595 Q7.77 -11.228 4.582 -10.19 Q1.394 -9.152 -0.894 -6.701 Q-3.182 -4.251 -4 -1 Z M20 25 L31 10 L31 17 Z M23 -9 H30 V-1 Z M-15 -9 H-8 L-15 -1 Z",
    "M-44 29 L-27 18 L-22 19 L4 2 L3 -5 L8 -6 L11 4 L-17 23 L-20 31 L-35 40 L-42 39 Z M-39 33 L-35 36 L-30 32 L-33 29 Z M-28 28 L-26 30 L-23 25 Z",
)
MALLET = "M-13 -19 L13 -19 L13 -12 L10 -8 L13 -6 L13 7 L16 11 L16 18 H-16 V11 L-13 7 V-6 L-10 -8 L-13 -12 Z M-9 -14 L0 -11 L9 -14 V-11 L0 -8 L-9 -11 Z M-7 0 L0 8 L7 0 L0 -6 Z M17 -4 L55 -7 L62 -1 L56 5 L17 4 Z M-2 0 L0 -2 L2 0 L0 2 Z"
ANVIL = "M-45 8 H37 L32 16 L25 17 L22 30 L32 37 H-26 L-18 29 L-21 20 Q-37 19 -45 8 Z M-2 22 Q-3.764 20.982 -4.543 19.1 Q-5.323 17.218 -4.796 15.251 Q-4.268 13.284 -2.653 12.044 Q-1.037 10.804 1 10.804 Q3.037 10.804 4.653 12.044 Q6.268 13.284 6.796 15.251 Q7.323 17.218 6.543 19.1 Q5.764 20.982 4 22 L6 31 H-5 Z M-29 41 L-19 40 H28 L34 45 H-35 Z M-41 -25 L-36 -22 L-34 -13 Z M-50 -8 L-41 -8 L-30 2 L-44 -1 Z M25 -3 L35 -14 L34 -6 L20 3 Z"
ANTLER = "M-1 -29 Q-13 -36 -18 -48 L-20 -34 Q-28 -37 -33 -44 Q-32 -31 -21 -26 Q-15 -24 -16 -18 Q-27 -27 -39 -23 Q-30 -21 -26 -15 L-28 -7 L-17 -10 L-7 -2 L-4 -7 Q-15 -13 -10 -24 L-1 -18 Z M-14 -32 L-9 -22 L-5 -26 Z"
BOW = "M0 -23 L9 -14 L0 -4 L-9 -14 Z M0 -18 L-3 -14 L0 -11 L3 -14 Z M-11 -3 L0 2 L11 -3 L9 5 L5.6 7 V17 L13 14 L26 18 V27 L18 23 L12 26 V32 L17 34 L26 29 V41 L6 39 L0 52 L-7 43 L-5.6 36 V7 L-8 5 Z"

PLUMAGE = "M-84 5 Q-83.625 20 -77.8125 31.125 Q-72 42.25 -63 46 Q-57 49 -51.25 51.75 Q-45.5 54.5 -38 62 Q-21 65 -18 83 Q-29 74 -44 74 L-50 76 L-53 70 Q-67 61 -75 42 Q-85 22 -84 5 Z M-68 47 Q-58 60 -45 59 Q-57 54 -68 47 Z M-52 62 Q-45 65 -40 64 Q-42 70 -48 68 Z M-37 67 Q-28 68 -23 77 Q-30 72 -40 72 Z M-73 45 Q-65 63 -55 67 Q-66 58 -73 45 Z"
VANE = "M-77 13 Q-72 37 -50 47 Q-65 44 -71 35 Q-77 25 -77 13 Z M-70 17 Q-66 34 -54 37 Q-64 28 -70 17 Z M-63 41 Q-50 46 -44 54 Q-58 46 -63 41 Z"
KNOT = "M-38 76 Q-28 75 -22 84 L-34 80 Q-41 84 -48 78 Q-42 80 -38 76 Z"


def outlined(movie, d, ink, width):
    return movie.sprite((movie.shape(d, stroke=(width, DARK)),), (movie.shape(d, ink),))


def emblem(movie, parts, ink, width, pair=None):
    # Draw the shared dark silhouette below all the interior fills.
    layers = []
    for outer in (True, False):
        def glyph(d):
            if outer:
                return movie.shape(d, "100f0ef5", (width, "100f0ef5"))
            return movie.shape(d, ink)
        for d, *transform in parts:
            layers.append((glyph(d), "", *transform))
        if pair:
            ref = glyph(pair)
            layers.extend([(ref,), (ref, "", 0, 0, 1, 0, -1)])
    return movie.sprite(*layers)


def classic_badges(m):
    return tuple((emblem(m, [(d,) for d in parts], SILVER, 6.8), name, LEFT - 56, 0, size, angle)
                 for name, parts, size, angle in (
                     ("struggle", FIST, .57, -14), ("cut", [BLADE], .57, 44),
                     ("pick", [PICKS], .57, -4), ("repair", [HAMMER], .54, 38),
                     ("key", [KEY], .57, 46)))


def raven_badges(m):
    def badge(parts, pair=None):
        return emblem(m, parts, BONE, 4.3, pair)

    # Optical corrections apply only to the emblems, never to the track.
    return (
        (badge([(d,) for d in BOUND_FIST], FLECKS), "struggle", 1.05 * .4, -3 - 1.05 * .9, 1.05 * .898 * .97, -11),
        (badge([(SEAX, 0, 0, 1, 39), (HILT, 0, 0, 1, 39), (PLAIT,)]),
         "cut", 1.05 * .35, -3 + 1.05 * .7, 1.05 * 1.033),
        (badge([(d,) for d in LOCK]), "pick", -1.05 * 3.8, -3 + 1.05 * .45, 1.05 * 1.01),
        (badge([(MALLET, -14, -16, 1, -26), (ANVIL,)]), "repair", 1.05 * 1.65, -3 - 1.05 * 2.95, 1.05 * .911),
        (badge([(BOW,)], ANTLER), "key", -1.05 * 2.05, -3 + 1.05 * 4.25, 1.05 * .966, 0, 1.085 / .966),
    )


def miter(points, width):
    """Flash Shape3 strokes have round caps. Outline the steel inlay as a fill."""
    normals = []
    for (x, y), (u, v) in zip(points, points[1:]):
        length = hypot(u - x, v - y)
        normals.append(((y - v) / length, (u - x) / length))
    left, right = [], []
    for i, (x, y) in enumerate(points):
        ax, ay = normals[max(i - 1, 0)]
        bx, by = normals[min(i, len(normals) - 1)]
        factor = width / (2 * (1 + ax * bx + ay * by))
        dx, dy = (ax + bx) * factor, (ay + by) * factor
        left.append(f"{x + dx:.4f} {y + dy:.4f}")
        right.append(f"{x - dx:.4f} {y - dy:.4f}")
    return "M" + " L".join(left + right[::-1]) + " Z"


def inlay(m, outer, inner, *lines):
    return m.sprite(*((m.shape(miter(line, width), ink),)
                      for width, ink in ((outer, DARK), (inner, STEEL)) for line in lines))


def classic_rail(m):
    clasp = inlay(m, 7.1, 3.65,
                  [(0, -13.6), (14, 0), (0, 13.6)],
                  [(7, -12), (18, -23), (40, 0), (18, 23), (7, 12)],
                  [(14, -5), (20, -11), (31, 0), (20, 11), (14, 5)])
    corner_id = inlay(m, 7.5, 3.78,
                      [(-26, -20), (0, -46), (26, -20)],
                      [(-17, -38), (0, -55), (17, -38)],
                      [(-8, -45), (0, -37), (8, -45)])
    shoulder = "M-226 -16 H285.65 L293.65 -8 V8 L285.65 16 H-226 L-234 8 V-8 Z"
    bevel = ("M-223.8 -15.5 H284.45 L291.6 -8.4 V8.4 L284.45 15.5 H-223.8 L-230.9 8.4 V-8.4 Z "
             "M-222.2 -11.7 H282.85 L287.7 -6.8 V6.8 L282.85 11.7 H-222.2 L-227.1 6.8 V-6.8 Z")
    return m.sprite(
        (m.shape(shoulder, "0c0c0df0", (3, "0c0c0deb")),),
        (m.shape(bevel, STEEL),),
        (m.shape(f"M{LEFT} -10 H{RIGHT} V10 H{LEFT} Z", WELL),),
        (clasp, "", RIGHT),
        (m.shape("M5 -3.5 H23 V3.5 H5 Z", DARK), "", RIGHT),
        (m.shape("M5 -1.55 H23 V1.55 H5 Z", "c5c3bb"), "", RIGHT),
        (m.shape("M-48 0 L0 -48 L48 0 L0 48 Z", "101113cf"), "", LEFT - 56),
        *((corner_id, "", LEFT - 56, 0, 1, a) for a in range(0, 360, 90)),
    )


def classic(m):
    trail = m.sprite(
        (outlined(m, f"M{-LENGTH * .06} -19 L0 -27 V-18 Z", "f7f5eb", 2.5),),
        (m.shape(f"M{-LENGTH * .06} 0 L0 -6 V6 Z", "dfddd3a1"),),
    )
    diamond = outlined(m, "M-6 0 L0 -6 L6 0 L0 6 Z", "c7bfb2", 3.2)
    under = m.sprite(
        *((m.shape(f"M{LEFT} {25 - width / 2} H{RIGHT} V{25 + width / 2} H{LEFT} Z", ink),)
          for width, ink in ((13, "0c0c0df0"), (9, "8d8d87d9"), (6.5, "1a1919"))),
        (diamond, "", LEFT, 25), (diamond, "", RIGHT, 25),
    )

    def bar(gradient, shine=None):
        glass = (m.shape("M0 -10 H100 V10 H0 Z", gradient),)
        return m.sprite(glass, (m.shape(*shine),)) if shine else m.sprite(glass)

    def cap(ink):
        return m.sprite((m.shape("M0 -11 H5.12 V11 H0 Z", "0c0c0dc9"),),
                        (m.shape("M0 -16 H3.12 V16 H0 Z", ink),))

    def arrow(ink):
        return m.sprite(
            (m.shape("M0 -14 V14", stroke=(6.2, DARK)),),
            (m.shape("M0 -14 V14", stroke=(2.65, ink)),),
            (outlined(m, "M0 -12 L-12 -31 L0 -40 L12 -31 Z M-5 -30 L0 -23 L5 -30 L0 -34 Z", ink, 5.3),),
            (outlined(m, "M0 11 L5.5 18 H-5.5 Z", ink, 4.5),),
        )

    gleam = ("M0 -9.275 H100 V-6.725 H0 Z", "eff2e963")
    low, dim = cap("fff2be"), cap("aba9a2")
    repair = "M0 21.75 H100 V28.25 H0 Z"
    return m.sprite(
        (under, "under"), (classic_rail(m),), *classic_badges(m), (trail, "trail"),
        (bar(SLATE, gleam), "stroke", LEFT), (bar(BRASS, gleam), "unlock", LEFT),
        (m.sprite((m.shape(repair, "91dbc6"),)), "gain", LEFT),
        (m.sprite((m.shape(repair, "ec9e76"),)), "loss", LEFT),
        (bar(GHOST), "ghost"), (dim, "dimLow"), (dim, "dimHigh", 0, 0, 1, 0, -1),
        (bar(BRASS, ("M0 -8.3 H100 V-5.7 H0 Z", "fff5c6c7")), "gold"),
        (low, "low"), (low, "high", 0, 0, 1, 0, -1),
        (m.sprite((arrow(WHITE), "plain"), (arrow("ffd184"), "warm")), "head"),
    )


def xy(radius, angle):
    return f"{radius * cos(angle):.5f} {radius * sin(angle):.5f}"


def rim(width, radius=96):
    # Quadratic arcs with flat ends. At 15 degrees per segment radial error
    # is smaller than one Flash twip.
    inner, outer = radius - width / 2, radius + width / 2
    start, end = radians(120), radians(420)
    step = radians(15)
    d = "M" + xy(outer, start)
    for radius, angle, delta in ((outer, start, step), (inner, end, -step)):
        if radius == inner:
            d += " L" + xy(inner, end)
        for i in range(20):
            control = xy(radius / cos(delta / 2), angle + (i + .5) * delta)
            d += f" Q{control} " + xy(radius, angle + (i + 1) * delta)
    return d + " Z"


def ravens(m):
    side = m.sprite((outlined(m, PLUMAGE, FEATHER, 3.35),),
                    (outlined(m, VANE, "aa9d86", 2.8),),
                    (outlined(m, KNOT, BONE, 3.2),))
    under = m.sprite((m.shape(rim(6, 125), "0c0c0dd1"),), (m.shape(rim(1.65, 125), "c8bfad87"),))
    tail = (f"M{xy(107, -pi / 10)} Q{xy(111, -pi / 20)} 113 0 L104 0 "
            f"Q{xy(103, -pi / 20)} {xy(107, -pi / 10)} Z")
    orbit = m.sprite((outlined(m, tail, "fff7e4", 2.5), "trail"))
    pointer = ("M99 0 L112 -10 L119 -10 L114 -4 L109.5 0 L114 4 L119 10 "
               "L112 10 Z M113 0 L117 -3.5 L120 0 L117 3.5 Z")

    def sight(start, end, width, ink):
        # Flat ends along the head's local +X axis. Double the coordinates so
        # even an odd number of twips (2.65 px) stays centered on the ray.
        d = f"M{2 * start} {-width} H{2 * end} V{width} H{2 * start} Z"
        return m.shape(d, ink), "", 0, 0, .5

    return m.sprite(
        (m.shape(rim(7.7), "0c0c0de0"),),
        (m.shape(rim(3.2), "e2d4bb"),),
        (side,), (side, "", 0, 0, 1, 0, -1),
        (under, "under"), *raven_badges(m), (orbit, "orbit"),
        (m.sprite(), "progress"), (m.sprite(), "ghost"), (m.sprite(), "gold"),
        (m.sprite(sight(84.6, 102.2, 6.1, DARK),
                  (outlined(m, pointer, WHITE, 6.2), "plain"),
                  (outlined(m, pointer, "ffd184", 6.2), "warm"),
                  sight(85.9, 101.6, 2.65, "fffdf5")), "head"),
    )


def template():
    movie = Movie()
    face = movie.sprite((classic(movie), "classic"), (ravens(movie), "ravens"))
    movie.sprite((face, "face"), widget=True)
    return movie.encode()
