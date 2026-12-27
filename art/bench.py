"""The bench: a red button melodica lying across it, above aluminium panels. Our own model, after no one maker's, with no maker's name.
blender -b --factory-startup -P art/bench.py -- output_folder [quick] [window|pressed]"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tools import *
import random
# The window's own measure: 1100 x 706, y downwards. A unit here is 100 of those. plugin/Editor.cpp uses the same places.
W, H = 1100, 706
X = lambda x: (x - W / 2) / 100
Y = lambda y: (H / 2 - y) / 100
at = lambda x, y, z=0: (X(x), Y(y), z)
def box(x, y, w, h, r=2): return rounded(X(x), Y(y + h), X(x + w), Y(y), r / 100)
PANELS = [(14, 326, 560, 118), (582, 326, 504, 118), (14, 452, 720, 118), (742, 452, 344, 118), (14, 578, 800, 118), (822, 578, 264, 118)]
TABLE = (44, 240)
FIRST, STEP = 268, 55                                        # the middle of the lowest natural, and the way to the next
def buttons():
    """(x, y, width, height, sharp) of the 25 buttons, from the lowest."""
    out, white = [], 0
    for n in range(25):
        if n % 12 in (1, 3, 6, 8, 10): out.append((FIRST + STEP * (white - .5), 111, 35, 36, True))
        else: out.append((FIRST + STEP * white, 170, 41, 36, False)); white += 1
    return out

def wood(name, dark, light, scale, coat=0, rough=.4):
    m = material(name, light, rough, coat=coat); t = m.node_tree; b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED"); c = t.nodes.new("ShaderNodeTexCoord")
    q = t.nodes.new("ShaderNodeMapping"); q.inputs["Scale"].default_value = (*scale, 1); t.links.new(c.outputs["Object"], q.inputs["Vector"])
    v = t.nodes.new("ShaderNodeTexNoise"); v.inputs["Scale"].default_value = 2.2; v.inputs["Detail"].default_value = 8; v.inputs["Distortion"].default_value = .8; t.links.new(q.outputs[0], v.inputs["Vector"])
    r = t.nodes.new("ShaderNodeValToRGB"); e = r.color_ramp.elements; e[0].position = .32; e[0].color = (*dark, 1); e[1].position = .7; e[1].color = (*light, 1); t.links.new(v.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], b.inputs["Base Color"]); b.inputs["Specular IOR Level"].default_value = .25; return m

def wedge(size, where, mat, slope, bevel=.05):
    """A button: a block whose top falls towards the near edge, as they do."""
    o = block(size, where, mat, bevel)
    for v in o.data.vertices:
        if v.co.z > 0: v.co.z += slope * (v.co.y / size[1]); v.co.x *= .90; v.co.y *= .90
    return o

def shape(x0, x1, top, low, r, cut):
    """The body's outline: a rounded box whose far corners are cut off."""
    p = [(x1 - cut, low), (x0 + r, low)]
    p += [(x0 + r - r * math.sin(a), low - r + r * math.cos(a)) for a in np.linspace(0, TAU / 4, 9)[1:]] + [(x0 + r - r * math.cos(a), top + r - r * math.sin(a)) for a in np.linspace(0, TAU / 4, 9)]
    p += [(x1 - cut, top), (x1, top + cut), (x1, low - cut)]
    return [(X(x), Y(y)) for x, y in p][::-1]

def melodica(pressed):
    red = material("red", (.33, .006, .009), .20, coat=.9); ivory = worn(material("cream", (.70, .60, .40), .32, coat=.35), .1, 1.1, .90); key = material("natural", (.78, .70, .52), .26, coat=.5); black = material("sharp", (.012, .011, .012), .16, coat=.8); dark = material("dark", (.008, .007, .006), .9); steel = material("steel", (.5, .5, .5), .28, 1); slot = material("slot", (.012, .011, .01), .9)
    Z = .0
    flat("under", [shape(166, 1090, 59, 226, 12, 20)], Z + .17, .34, .06, ivory)
    holes = [box(x - w / 2 - 4, y - h / 2 - 4, w + 8, h + 8, 6) for x, y, w, h, _ in buttons()]
    flat("top", [shape(170, 1085, 64, 221, 12, 18)] + holes, Z + .43, .20, .055, red); flat("floor", [shape(180, 1075, 74, 211, 8, 12)], Z + .36, .03, .005, dark)
    for (x, y, w, h, sharp) in buttons(): wedge((w / 100 * (.90 if pressed else 1), h / 100 * (.90 if pressed else 1), .36), at(x, y, Z + (.30 if pressed else .62) + (.02 if sharp else 0)), black if sharp else key, (.03 if pressed else .09) if not sharp else (.03 if pressed else .07))
    for x, y in ((205, 200), (1052, 88)):                   # the screws that hold it shut
        lathe("cup", [(.09, 0, 0), (.088, .015, 0), (.07, .035, 0), (.004, .045, 0)], steel, at(x, y, Z + .525), 48); o = block((.15, .018, .016), at(x, y, Z + .57), slot, .002); o.rotation_euler.z = .6 if x < 500 else 1.3
    # The mouthpiece: a collar, and a flattened spout that widens towards the body.
    block((.34, 1.24, .40), at(158, 142, Z + .22), ivory, .07)
    v, f = [], []; sections = [(142, 46, .40), (112, 40, .36), (92, 25, .31), (40, 20, .27), (22, 19, .26)]; n = 40
    for x, half, high in sections:
        for i in range(n):
            a = TAU * i / n; c, s = math.cos(a), math.sin(a); q = (abs(c) ** 5 + abs(s) ** 5) ** (-1 / 5); v.append((X(x), Y(142) + half / 100 * c * q, Z + .22 + high / 2 * s * q))
    for k in range(len(sections) - 1):
        for i in range(n): j = (i + 1) % n; f.append((k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i))
    f.append(tuple(range((len(sections) - 1) * n, len(sections) * n)))
    m = bpy.data.meshes.new("spout"); m.from_pydata(v, [], f); m.update(); m.materials.append(ivory); o = bpy.data.objects.new("spout", m); C.collection.objects.link(o)
    for p in m.polygons: p.use_smooth = True
    c = bpy.data.curves.new("name", "FONT"); c.body = "blown reed"; c.size = .20; c.extrude = .001; c.align_x = "LEFT"
    try: c.font = bpy.data.fonts.load("C:/Windows/Fonts/georgiai.ttf")
    except RuntimeError: pass
    o = bpy.data.objects.new("name", c); C.collection.objects.link(o); o.location = at(182, 90, Z + .533); c.materials.append(material("paint", (.85, .80, .66), .4))

def bench(pressed=False):
    rnd = random.Random(1959); case = wood("case", (.022, .0055, .002), (.095, .024, .008), (.3, 4.5), .12)
    alu = worn(material("alu", (.60, .61, .615), .36, 1, grain=(.35, 60)), .10, .8, .86); steel = material("steel", (.46, .47, .48), .28, 1); slot = material("slot", (.012, .011, .01), .9); brass = worn(material("brass", (.62, .42, .16), .3, 1), .2, 3, .6)
    def screw(x, y, z, r=.062, mat=None):
        lathe("cup", [(r * 1.25, z - .002, 0), (r * 1.2, z + .012, 0), (r, z + .02, 0), (r * .8, z + .034, 0), (.004, z + .04, 0)], mat or steel, at(x, y), 48); o = block((r * 1.7, r * .24, .016), at(x, y, z + .036), slot, .002); o.rotation_euler.z = rnd.uniform(0, 3)
    a, b = TABLE; block((11.4, .44, .5), at(550, 22, .05), case, .04); block((11.4, (b - a) / 100 + .1, .2), at(550, (a + b) / 2, -.12), wood("table", (.10, .048, .018), (.21, .108, .042), (.22, 5), 0, .5), .01); block((11.4, (H - b) / 100 + .1, .5), at(550, (b + H) / 2 + 5, 0), case, .04)
    for y in (82, 136, 190): block((11.4, .012, .012), at(550, y + rnd.uniform(-2, 2), -.022), slot, .001)
    F = .25
    for x, y, w, h in PANELS:
        flat("panel", [box(x, y, w, h, 3)], F + .03, .06, .012, alu)
        for u in (x + 9, x + w - 9):
            for v in (y + 9, y + h - 9): screw(u, v, F + .06, .045)
    def frame(x, y, w, h, z, r=3, m=2): flat("frame", [box(x - m, y - m, w + 2 * m, h + 2 * m, r + m), box(x, y, w, h, r)], z + .012, .03, .008, brass); flat("dark", [box(x, y, w, h, r)], z + .002, .006, .001, slot)
    frame(212, 9, 250, 24, .30); frame(940, 17, 120, 9, .30)
    ivory = worn(material("ivory", (.72, .64, .47), .3, coat=.4), .1, 1.2, .88)
    for x, y, w in ((706, 252, 116), (706, 288, 116), (836, 288, 240)): flat("key", [box(x, y, w, 28, 3)], F + .045, .09, .018, ivory)
    for x, y in ((14, 21), (1086, 21)): screw(x, y, .30, .055, brass)
    melodica(pressed)

if __name__ == "__main__":
    q = "quick" in sys.argv; n = 24 if q else 160; some = [a for a in ("window", "pressed") if a in sys.argv] or ["window", "pressed"]
    if "window" in some: reset(W / 100, H / 100, W if q else W * 2, n); bench(); shoot("window", True)
    if "pressed" in some:                                    # the same light and place, with every button down: only the strip with the instrument
        reset(W / 100, H / 100, W * 2, n); bench(True); s = C.scene; y0, y1 = TABLE; s.camera.location.y = Y((y0 + y1) / 2); s.render.resolution_x = W if q else W * 2; s.render.resolution_y = round(s.render.resolution_x * (y1 - y0) / W); shoot("pressed", True)
