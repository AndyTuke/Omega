# Renders the panel's parts as photographs: every knob, jack, switch, button and screw is a 3D model
# lit by one studio set-up, seen straight on. A part's shadow on the panel is a picture of its own
# (shadow-*), which the panel draws, as a control can only draw inside its own bounds. Run by
# render.ps1; the parts go to omega-core/UI/Art, a whole face to its product's Source/UI/Art, and they are built into the plugins.
# One Blender unit is one reference pixel. Light comes from the top left, as everywhere on the panels.
import bpy, math, random, sys, os
from mathutils import Vector

args = sys.argv[sys.argv.index('--') + 1:]
OUT, SAMPLES = args[0], int(args[1])
ONLY = args[2].split(',') if len(args) > 2 and args[2] else None
SCALE = 3         # picture pixels per reference pixel
SHADOW_SCALE = 2  # shadows are soft, so fewer will do
FACE_SCALE = 2    # a whole front panel is large
PI, TAU = math.pi, 2 * math.pi

# Blender 4 renamed some of what this uses; it runs in 2.83 and 4.2 alike.
RENAMED = {'Specular': 'Specular IOR Level', 'Clearcoat': 'Coat Weight', 'Emission': 'Emission Color'}
def socket(p, name): return p.inputs[name if name in p.inputs else RENAMED[name]]
def hide_from(o, ray):  # 'camera' or 'diffuse'
    if hasattr(o, 'visible_' + ray): setattr(o, 'visible_' + ray, False)
    else: setattr(o.cycles_visibility, ray, False)

# ------------------------------------------------------------------ materials
def material(name, base, metallic=0.0, rough=0.4, spec=0.5, aniso=0.0, bump=None, clearcoat=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    p = n['Principled BSDF']
    p.inputs['Base Color'].default_value = (*base, 1)
    p.inputs['Metallic'].default_value = metallic
    p.inputs['Roughness'].default_value = rough
    socket(p, 'Specular').default_value = spec
    socket(p, 'Clearcoat').default_value = clearcoat
    if aniso:  # turned metal: the highlight fans out from the centre
        p.inputs['Anisotropic'].default_value = aniso
        t = n.new('ShaderNodeTangent')
        t.direction_type, t.axis = 'RADIAL', 'Z'
        l.new(t.outputs[0], p.inputs['Tangent'])
    if bump:
        kind, scale, strength, distance = bump
        c = n.new('ShaderNodeTexCoord')
        b = n.new('ShaderNodeBump')
        b.inputs['Strength'].default_value, b.inputs['Distance'].default_value = strength, distance
        if kind == 'rings':  # the lathe's fine circles: noise that varies only with radius
            ln = n.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'
            sep = n.new('ShaderNodeSeparateXYZ'); com = n.new('ShaderNodeCombineXYZ')
            l.new(c.outputs['Object'], sep.inputs[0])
            l.new(sep.outputs[0], com.inputs[0]); l.new(sep.outputs[1], com.inputs[1])
            l.new(com.outputs[0], ln.inputs[0])
            t = n.new('ShaderNodeTexNoise'); t.noise_dimensions = '1D'
            t.inputs['Scale'].default_value, t.inputs['Detail'].default_value = scale, 4
            l.new(ln.outputs['Value'], t.inputs['W'])
        else:
            t = n.new('ShaderNodeTexNoise')
            t.inputs['Scale'].default_value, t.inputs['Detail'].default_value = scale, 3
            l.new(c.outputs['Object'], t.inputs['Vector'])
        l.new(t.outputs['Fac'], b.inputs['Height'])
        l.new(b.outputs[0], p.inputs['Normal'])
    return m

def emission(name, colour, strength):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    n = m.node_tree.nodes
    n.clear()
    e, o = n.new('ShaderNodeEmission'), n.new('ShaderNodeOutputMaterial')
    e.inputs[0].default_value, e.inputs[1].default_value = (*colour, 1), strength
    m.node_tree.links.new(e.outputs[0], o.inputs[0])
    return m

# ------------------------------------------------------------------ shapes
def mesh(name, verts, faces, mat, smooth=True, angle=35):
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    me.update()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(mat)
    if smooth:
        for f in me.polygons:
            f.use_smooth = True
        if hasattr(me, 'set_sharp_from_angle'):
            me.set_sharp_from_angle(angle=math.radians(angle))
        else:
            me.use_auto_smooth = True
            me.auto_smooth_angle = math.radians(angle)
    return o

# Turned on a lathe: a profile of (radius, height) points from the outside bottom to the middle top.
# shape(angle, radius, height) may pull the radius in and out, for scallops, ridges and flats.
def lathe(name, profile, mat, segments=256, shape=None, angle=35):
    v, f, k = [], [], len(profile)
    for s in range(segments):
        a = TAU * s / segments
        for r, z in profile:
            q = r if shape is None else shape(a, r, z)
            v.append((q * math.cos(a), q * math.sin(a), z))
    for s in range(segments):
        t = (s + 1) % segments
        for i in range(k - 1):
            f.append((s * k + i, t * k + i, t * k + i + 1, s * k + i + 1))
    return mesh(name, v, f, mat, angle=angle)

def painted(o, colour):
    # Gives a mesh its own light, colour(angle, radius) at each point: for what a small set can't light.
    layer = o.data.vertex_colors.new(name='light')
    for loop in o.data.loops:
        v = o.data.vertices[loop.vertex_index].co
        c = colour(math.atan2(v.y, v.x), math.hypot(v.x, v.y))
        layer.data[loop.index].color = (*c, 1)
    m = bpy.data.materials.new('painted')
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    n.clear()
    a, e, out = n.new('ShaderNodeVertexColor'), n.new('ShaderNodeEmission'), n.new('ShaderNodeOutputMaterial')
    a.layer_name = 'light'
    l.new(a.outputs[0], e.inputs[0]); l.new(e.outputs[0], out.inputs[0])
    o.data.materials.clear(); o.data.materials.append(m)

def moulded(corners, radius, profile, mat, angle=50):
    # A flat shape with rounded corners, built up through (inset, height) steps and closed on top.
    n, k = len(corners), 12
    def outline(q):
        pts = []
        for i, (x, y) in enumerate(corners):
            (px, py), (nx, ny) = corners[i - 1], corners[(i + 1) % n]
            a0, a1 = math.atan2(-(x - px), y - py), math.atan2(-(nx - x), ny - y)
            # a0 to a1: the outward directions of the two sides that meet here
            while a1 < a0: a1 += TAU
            pts += [(x + q * math.cos(a0 + (a1 - a0) * j / k), y + q * math.sin(a0 + (a1 - a0) * j / k)) for j in range(k + 1)]
        return pts
    v, f = [], []
    for inset, z in profile:
        v += [(x, y, z) for x, y in outline(radius - inset)]
    m = n * (k + 1)
    for ring in range(len(profile) - 1):
        f += [(ring * m + i, ring * m + (i + 1) % m, (ring + 1) * m + (i + 1) % m, (ring + 1) * m + i) for i in range(m)]
    f.append(tuple(range((len(profile) - 1) * m, len(profile) * m)))
    return mesh('moulded', v, f, mat, angle=angle)

def rounded(r, z, bevel, steps=6, r0=None):
    """Profile of a disc's edge: up the side, round the corner, in to the middle."""
    pts = [(r if r0 is None else r0, 0)]
    for i in range(steps + 1):
        a = PI / 2 * i / steps
        pts.append((r - bevel + bevel * math.cos(a), z - bevel + bevel * math.sin(a)))
    return pts

def hexagon(flat_radius):
    # The distance to a hexagon's edge at an angle, points at left and right as on the panels.
    return lambda a: flat_radius * math.cos(PI / 6) / math.cos((a % (PI / 3)) - PI / 6)

def hex_nut(radius, height, mat, hole, turn=0.0):
    # A flat top whose corners are turned off by a shallow cone, as nuts are made: seen from above, six
    # straight edges and a bright circle that just touches them.
    h, circle, segments = hexagon(radius), radius * math.cos(PI / 6) * 0.985, 384
    top = lambda q: height - max(0.0, q - circle) * 0.62
    v, f = [], []
    for s in range(segments):
        a = TAU * s / segments
        edge = h(a - math.radians(turn))
        rings = [(edge, 0.0), (edge, top(edge) - 0.25), (edge - 0.25, top(edge - 0.25))]
        if edge - 0.3 > circle:
            rings.append((circle + (edge - 0.25 - circle) * 0.5, top(circle + (edge - 0.25 - circle) * 0.5)))
        else:
            rings.append((edge - 0.27, top(edge - 0.27)))
        rings += [(min(circle, edge - 0.3), height), (hole + 0.5, height), (hole, height - 0.5), (hole, 0.0)]
        v += [(q * math.cos(a), q * math.sin(a), z) for q, z in rings]
    k = 8
    for s in range(segments):
        t = (s + 1) % segments
        f += [(s * k + i, t * k + i, t * k + i + 1, s * k + i + 1) for i in range(k - 1)]
    return mesh('nut', v, f, mat, angle=20)

# ------------------------------------------------------------------ the studio
def studio():
    s = bpy.context.scene
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    s.render.engine = 'CYCLES'
    s.cycles.device = 'CPU'
    s.cycles.samples = SAMPLES
    s.cycles.max_bounces = 8
    s.cycles.sample_clamp_indirect = 4
    s.view_layers[0].cycles.use_denoising = True
    s.render.film_transparent = True
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGBA'
    s.render.image_settings.compression = 100
    s.view_settings.view_transform = 'Standard'
    s.view_settings.look = 'None'

    # The room: dark, a little lighter overhead, so metal facing the camera has something to reflect.
    w = bpy.data.worlds.new('room')
    s.world = w
    w.use_nodes = True
    n, l = w.node_tree.nodes, w.node_tree.links
    c, sep, ramp = n.new('ShaderNodeTexCoord'), n.new('ShaderNodeSeparateXYZ'), n.new('ShaderNodeValToRGB')
    l.new(c.outputs['Generated'], sep.inputs[0])
    l.new(sep.outputs[2], ramp.inputs[0])
    l.new(ramp.outputs[0], n['Background'].inputs[0])
    n['Background'].inputs[1].default_value = 1.0
    e = ramp.color_ramp.elements
    e[0].position, e[0].color = 0.0, (0.02, 0.02, 0.022, 1)
    e[1].position, e[1].color = 1.0, (0.30, 0.305, 0.315, 1)
    m = e.new(0.75); m.color = (0.09, 0.09, 0.095, 1)

    def soft_box(at, size, size_y, power, colour=(1, 1, 1)):
        d = bpy.data.lights.new('box', 'AREA')
        d.shape, d.size, d.size_y, d.energy, d.color = 'RECTANGLE', size, size_y, power, colour
        o = bpy.data.objects.new('box', d)
        s.collection.objects.link(o)
        o.location = at
        o.rotation_euler = (Vector((0, 0, 0)) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
        return o
    soft_box((-190, 250, 300), 150, 110, 1.75e6, (1.0, 0.975, 0.94))  # the key, up and left
    soft_box((300, 60, 190), 60, 260, 3.6e5, (0.88, 0.94, 1.0))       # a cool strip on the right, for edges
    soft_box((-60, -330, 170), 260, 50, 1.6e5)                         # a faint fill from below
    # Overhead, to the left: flat faces mirror its near edge, so metal shades from bright to dark
    # across its own width as real metal under a lamp does. It is only seen in reflections.
    top = soft_box((-95, 62, 230), 150, 150, 3.3e5, (1.0, 0.99, 0.97))
    top.rotation_euler = (0, 0, math.radians(-33))
    hide_from(top, 'diffuse')

def windows():
    # What gloss black shows: a tall soft window either side, seen only in reflections.
    s = bpy.context.scene
    for at, w, h, power in (((-330, 190, 330), 170, 210, 2.4e6), ((300, 230, 330), 150, 170, 1.5e6)):
        d = bpy.data.lights.new('window', 'AREA')
        d.shape, d.size, d.size_y, d.energy = 'RECTANGLE', w, h, power
        o = bpy.data.objects.new('window', d)
        s.collection.objects.link(o)
        o.location = at
        o.rotation_euler = (Vector((0, 0, 0)) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
        hide_from(o, 'diffuse')

def shoot(name, half_w, half_h=None, scale=SCALE):
    s = bpy.context.scene
    half_h = half_w if half_h is None else half_h
    cam = bpy.data.cameras.new('cam')
    cam.type, cam.ortho_scale, cam.clip_end = 'ORTHO', 2 * max(half_w, half_h), 2000
    o = bpy.data.objects.new('cam', cam)
    s.collection.objects.link(o)
    o.location = (0, 0, 800)
    s.camera = o
    s.render.resolution_x, s.render.resolution_y = int(2 * half_w * scale), int(2 * half_h * scale)
    s.render.resolution_percentage = 100
    # Written under another name first, so a picture that is there is always a whole one.
    s.render.filepath = os.path.join(OUT, 'unfinished.png')
    bpy.ops.render.render(write_still=True)
    os.replace(s.render.filepath, os.path.join(OUT, name + '.png'))
    print('RENDERED', name, flush=True)

def floor():
    # The panel itself, there only to catch shadows.
    o = mesh('floor', [(-300, -300, 0), (300, -300, 0), (300, 300, 0), (-300, 300, 0)], [(0, 1, 2, 3)],
             material('floor', (0.02, 0.02, 0.02)), smooth=False)
    (o if hasattr(o, 'is_shadow_catcher') else o.cycles).is_shadow_catcher = True
    # Light from the floor's own faint surface would tint the parts, so only shadows show.
    return o

# ------------------------------------------------------------------ what they are made of
def nickel(rough=0.16): return material('nickel', (0.80, 0.765, 0.70), 1.0, rough)
def plated(): return material('plated', (0.78, 0.745, 0.68), 1.0, 0.24, bump=('noise', 1.4, 0.05, 0.12))
def chrome(rough=0.13): return material('chrome', (0.80, 0.80, 0.81), 1.0, rough, bump=('noise', 0.6, 0.06, 0.2))
def black_plastic(rough=0.38): return material('plastic', (0.014, 0.014, 0.015), 0.0, rough, 0.75, bump=('noise', 3.0, 0.10, 0.06))
def spun_aluminium(): return material('spun', (0.86, 0.865, 0.875), 1.0, 0.30, aniso=0.85, bump=('rings', 1.6, 0.16, 0.10))
def white_paint(): return material('white', (0.86, 0.86, 0.84), 0.0, 0.5, 0.3)
def dark_hole(): return material('hole', (0.002, 0.002, 0.002), 0.0, 0.6, 0.2)

# ------------------------------------------------------------------ parts


def cap(radius, z):
    # The turned metal cap. Its fine circles spread the lamps into two bright fans, left and right, across
    # the whole face, which no small set of lamps gives; so the light on it is painted on.
    rnd = random.Random(7)
    tone = [1.0 + 0.06 * (rnd.random() - 0.5) for _ in range(64)]
    def light(a, q):
        side = math.cos(a + math.radians(14)) ** 2
        t = max(0.0, min(1.0, (side - 0.30) / 0.42))
        v = 0.57 + 0.38 * t * t * (3 - 2 * t) + 0.035 * math.sin(6 * a + 0.8) + 0.03 * math.sin(a)
        v *= tone[min(63, int(q / radius * 64))]
        v = min(1.0, v) ** 2.2
        return (v, v * 1.0, v * 1.005)
    face = lathe('face', [((radius - 1.0) * (1 - i / 64.0) + 0.01, z) for i in range(65)], nickel(), 360)
    painted(face, light)
    lathe('edge', [(radius, z - 5.0), (radius, z - 0.9), (radius - 0.35, z - 0.25), (radius - 1.0, z)], material('edge', (0.86, 0.865, 0.875), 1.0, 0.2), 256)

FLUTES, KNOB_FRAMES = 8, 10  # the knob repeats every 45 degrees; the pictures are 4.5 apart

def big_knob(frame):
    # A gloss black round skirt of radius 40, a fluted body standing on it, and a turned metal cap.
    turn = -math.radians(360.0 / FLUTES * frame / KNOB_FRAMES)
    gloss = material('gloss', (0.007, 0.007, 0.0075), 0.0, 0.13, 0.65)
    def flutes(a, r, z):
        if r < 26.5 or r > 35.5:
            return r
        depth = 2.7 * min(1.0, (35.5 - r) / 3.0, (r - 26.5) / 2.0)
        return r - depth * (0.5 - 0.5 * math.cos(FLUTES * (a - turn)))
    prof = [(40.0, 0.0), (40.0, 1.4), (39.6, 2.1), (38.8, 2.5), (36.8, 3.4), (35.4, 4.2), (34.0, 5.4), (33.0, 7.2), (32.4, 10.0), (32.0, 14.0), (31.7, 18.0),
            (31.4, 19.6), (30.8, 20.8), (30.0, 21.5), (29.0, 21.8), (27.6, 21.9), (26.6, 21.8), (25.9, 21.2), (25.7, 20.0), (0.01, 20.0)]
    lathe('body', prof, gloss, 480, flutes, 60)
    cap(25.2, 24.6)

def small_knob():
    # Radius 17: a plain gloss black cylinder whose edge catches the light.
    gloss = material('gloss', (0.010, 0.010, 0.011), 0.0, 0.16, 0.7)
    lathe('knob', [(17.0, 0.0), (17.0, 13.0), (16.75, 13.8), (16.2, 14.4), (15.2, 14.7), (12.0, 14.75), (0.01, 14.6)], gloss, 256, None, 60)

def jack(turn):
    # The nut is wherever the spanner left it; a stepped, polished collar stands up through it.
    hex_nut(17.6, 4.6, plated(), 13.4, turn)
    prof = [(13.6, 0.0), (13.6, 5.2), (13.4, 5.9), (12.9, 6.3), (12.3, 6.2), (11.9, 5.7), (11.6, 5.8), (11.4, 6.8), (11.0, 7.5), (10.3, 7.8),
            (9.6, 7.5), (9.1, 6.7), (8.9, 5.4), (8.8, -2.0)]
    lathe('collar', prof, nickel(0.17), 256, None, 50)
    lathe('socket', [(8.9, 4.6), (8.6, 2.0), (8.4, -2.0), (0.01, -2.0)], dark_hole(), 96)
    lathe('spring', [(6.4, -1.9), (6.1, -1.4), (5.5, -1.4), (5.2, -1.9)], material('contact', (0.05, 0.04, 0.03), 1.0, 0.5), 96)

def toggle(direction):
    # A short bat toggle: nut, stepped bushing with a dark well, and a lever leaning up (1), down (-1) or straight at the eye (0).
    hex_nut(13.0, 3.4, plated(), 9.6, 14)
    prof = [(9.8, 0.0), (9.8, 3.9), (9.5, 4.5), (8.8, 4.8), (8.2, 4.5), (8.0, 4.4), (7.8, 5.6), (7.3, 6.3), (6.5, 6.5), (5.8, 6.1), (5.5, 5.2)]
    lathe('bushing', prof, nickel(0.18), 192, None, 50)
    lathe('well', [(5.6, 5.4), (5.4, 3.0), (0.01, 3.0)], dark_hole(), 96)
    length, tip, base = 17.0, 3.5, 2.2
    prof = [(base, -2.0), (base, 0.0)]
    for i in range(1, 9):
        t = i / 8.0
        prof.append((base + (tip - base) * t ** 1.4, (length - tip) * t))
    for i in range(1, 11):
        a = PI / 2 * i / 10
        prof.append((max(0.01, tip * math.cos(a)), length - tip + tip * math.sin(a)))
    bat = lathe('bat', prof, nickel(0.2), 128, None, 60)
    bat.location = (0, 0, 4.0)
    bat.rotation_euler = (-direction * math.radians(40), 0, 0)

def round_toggle(way):
    # The same lever without a nut, in a plain round collar set into the panel, leaning left (-1), right (1) or at the eye (0).
    lathe('collar', [(13.2, 0.0), (13.2, 1.4), (12.6, 2.2), (11.6, 2.5), (10.6, 2.2), (10.1, 1.2)], nickel(0.18), 192, None, 50)
    lathe('dish', [(10.2, 1.3), (9.4, 0.5), (6.4, 0.5)], dark_hole(), 128)
    lathe('bushing', [(6.8, 0.0), (6.8, 2.8), (6.3, 3.6), (5.5, 3.8), (4.6, 3.4), (4.2, 2.4)], nickel(0.22), 128, None, 50)
    lathe('well', [(4.4, 3.0), (4.2, 1.6), (0.01, 1.6)], dark_hole(), 96)
    length, tip, base = 15.0, 3.3, 1.9
    prof = [(base, -2.0), (base, 0.0)] + [(base + (tip - base) * (i / 8.0) ** 1.4, (length - tip) * i / 8.0) for i in range(1, 9)]
    prof += [(max(0.01, tip * math.cos(PI / 20 * i)), length - tip + tip * math.sin(PI / 20 * i)) for i in range(1, 11)]
    bat = lathe('bat', prof, nickel(0.2), 128, None, 60)
    bat.location = (0, 0, 2.6)
    bat.rotation_euler = (0, way * math.radians(42), 0)

def screw(turn):
    # Black oxide pan head, radius 8, with a cross cut in it.
    head = lathe('head', [(8.0, 0.0), (8.0, 0.9), (7.7, 1.7), (6.9, 2.5), (5.6, 3.1), (3.6, 3.5), (0.01, 3.6)],
                 material('oxide', (0.17, 0.165, 0.155), 1.0, 0.25, bump=('noise', 1.5, 0.1, 0.1)), 128, None, 60)
    # The cross is laid over the head as dark, sloping-sided slots.
    hole = dark_hole()
    lip = material('lip', (0.42, 0.41, 0.39), 1.0, 0.22)
    for a in (turn, turn + PI / 2):
        for w, l, z, m in ((1.10, 4.5, 3.72, lip), (0.78, 4.1, 3.76, hole)):
            pts = [(-l, -w * 0.55), (-l * 0.55, -w), (l * 0.55, -w), (l, -w * 0.55), (l, w * 0.55), (l * 0.55, w), (-l * 0.55, w), (-l, w * 0.55)]
            c, s = math.cos(a), math.sin(a)
            zz = lambda x: z - 0.006 * x * x
            mesh('slot', [(x * c - y * s, x * s + y * c, zz(x)) for x, y in pts], [tuple(range(8))], m, smooth=False)

def black_button():
    # Radius 10: a small gloss black button in a thin ring, dished where the finger goes.
    lathe('ring', [(10.9, 0), (10.9, 1.0), (10.6, 1.4), (10.1, 1.4), (9.9, 0.6)], material('ring', (0.10, 0.10, 0.105), 1.0, 0.35), 128)
    lathe('cap', [(9.6, 0.0), (9.6, 4.0), (9.3, 4.8), (8.6, 5.3), (7.6, 5.35), (5.0, 4.3), (3.4, 4.0), (0.01, 3.9)],
          black_plastic(0.22), 192, None, 60)

KEY = [(-6.0, -5.0), (6.0, -5.0), (6.0, 5.0), (-6.0, 5.0)]     # the corners' centres, 4 in from the edges
WIDE = [(-15.0, -7.0), (15.0, -7.0), (15.0, 7.0), (-15.0, 7.0)]  # 36 by 20, 3 in
ARROW = [(5.4, -6.4), (5.4, 6.4), (-5.6, 0.0)]

def key(kind, corners):  # a rubber key, square, wide or an arrow, in its cut-out
    corner = 3.0 if corners is WIDE else 4.0
    if kind == 'body':
        moulded(corners, corner, [(-1.2, 0.05), (-1.2, 0.1)], dark_hole())
    moulded(corners, corner, [(0.0, 0.0), (0.0, 3.6), (0.15, 4.2), (0.6, 4.7), (1.3, 4.9)], tinted(kind, 0.34))

# Parts that come in many colours are shot twice, once for their colour (white, no shine) and once for
# their shine alone (black, glossy); the plugin tints the first and adds the second.
# The dishes and domes below are shaped to catch the lamp.
def tinted(kind, rough):
    return material('body', (0.66, 0.66, 0.66), 0.0, 0.7, 0.0) if kind == 'body' else material('shine', (0, 0, 0), 0.0, rough, 0.5, clearcoat=0.4)

def matt_tint(kind):  # as tinted, for soft plastic that throws hardly any light back
    return tinted(kind, 0.5) if kind == 'body' else material('shine', (0, 0, 0), 0.0, 0.62, 0.22)

def ring(kind):  # the black ring round one: plain black in the colour picture, so it is never tinted
    return dark_hole() if kind == 'body' else black_plastic(0.3)

def round_button(kind):   # a coloured button, radius 10
    lathe('ring', [(11.6, 0), (11.6, 0.8), (11.2, 1.3), (10.4, 1.3), (10.2, 0.4)], ring(kind), 128)
    lathe('cap', [(9.9, 0.0), (9.9, 3.8), (9.6, 4.8), (8.9, 5.5), (7.6, 6.0), (4.0, 6.5), (0.01, 6.7)], tinted(kind, 0.14), 192, None, 60)

def pad(kind):   # the big trigger and run buttons, radius 22
    lathe('ring', [(23.6, 0), (23.6, 0.8), (23.3, 1.2), (22.8, 1.2), (22.5, 0.4)], ring(kind), 192)
    lathe('pad', [(22.0, 0.0), (22.0, 5.6), (21.8, 6.3), (21.2, 6.8), (20.2, 7.0), (0.01, 7.1)], tinted(kind, 0.36), 256, None, 60)

def lens(kind):  # a light, radius 8: a clear dome in a black ring
    lathe('ring', [(9.1, 0), (9.1, 1.0), (8.7, 1.5), (8.2, 1.5), (8.0, 0.8)], ring(kind), 128)
    prof = [(7.9, 0.0)] + [(7.9 * math.cos(PI / 2 * i / 14) + (0.01 if i == 14 else 0), 1.0 + 4.6 * math.sin(PI / 2 * i / 14)) for i in range(15)]
    lathe('dome', prof, tinted(kind, 0.08), 192, None, 80)

def plug_collar():  # a plug's metal collar, radius 10
    lathe('collar', [(10.0, 2.0), (10.0, 13.0), (9.7, 14.0), (9.0, 14.5), (7.4, 14.6), (7.0, 13.4)], chrome(0.16), 192,
          lambda a, r, z: r - (0.22 * (0.5 - 0.5 * math.cos(44 * a)) if r > 9.8 else 0.0), 40)

def plug_cap(kind):  # and the coloured cap on it, radius 7, with the socket another lead goes in
    lathe('cap', [(7.1, 12.0), (7.1, 18.5), (6.8, 19.6), (6.0, 20.3), (4.6, 20.5), (2.7, 20.5), (2.3, 20.2), (2.2, 19.0)], tinted(kind, 0.16), 192, None, 60)
    lathe('hole', [(2.35, 20.1), (2.2, 18.0), (0.01, 18.0)], dark_hole(), 64)

def fader(upright):  # a fader's cap, 15 along the travel and 24 across: milky plastic lit from below, a black line across it
    def box(half_along, half_across, corner):
        x, y = (half_across, half_along) if upright else (half_along, half_across)
        x, y = x - corner, y - corner
        return [(-x, -y), (x, -y), (x, y), (-x, y)]
    plastic = material('milky', (0.86, 0.88, 0.92), 0.0, 0.22, 0.5)
    p = plastic.node_tree.nodes['Principled BSDF']
    socket(p, 'Emission').default_value = (0.30, 0.32, 0.36, 1)
    if 'Emission Strength' in p.inputs: p.inputs['Emission Strength'].default_value = 1.0
    moulded(box(7.5, 12.0, 2.0), 2.0, [(0.0, 0.0), (0.0, 7.0), (0.3, 8.0), (1.1, 8.8), (2.4, 9.2)], plastic)
    moulded(box(0.8, 9.6, 0.4), 0.4, [(0.0, 9.0), (0.0, 9.35)], black_plastic(0.4))

def slim_fader():  # a drum machine's slider: a black pill, 9 across the travel and 21 along it
    pill = lathe('pill', [(4.5, 0.0), (4.5, 6.0), (4.3, 7.6), (3.7, 9.2), (2.7, 10.3), (1.4, 10.9), (0.01, 11.0)],
                 material('pill', (0.035, 0.035, 0.037), 0.0, 0.24, 0.6), 128, None, 80)
    pill.scale.y = 21 / 9

def chrome_fader():  # a drum machine's slider: a wide metal bar, 39 across the travel and 13 along it, a white line down its middle
    w, h = 19.5, 6.5
    def box(x, y): return [(-x, -y), (x, -y), (x, y), (-x, y)]
    steel = material('steel', (0.30, 0.30, 0.31), 1.0, 0.24)
    moulded(box(w - 0.8, h - 0.8), 0.8, [(0.0, 0.0), (0.0, 4.0), (0.5, 5.2), (1.6, 6.4), (2.3, 6.4), (2.6, 5.9), (3.0, 5.9), (3.3, 6.8), (4.2, 7.4)], steel)
    line = material('line', (0.90, 0.90, 0.92), 0.0, 0.30, 0.5)
    p = line.node_tree.nodes['Principled BSDF']
    socket(p, 'Emission').default_value = (0.35, 0.35, 0.37, 1)
    moulded(box(w - 0.5, 1.2), 0.3, [(0.0, 5.0), (0.0, 7.6), (0.2, 7.8)], line)

def framed_key(kind, w, h, tab, band=3.6):  # a glossy black key in a thick moulded frame that lights up; a pad's frame has a tab for its number
    corner = band
    def rect(l, b, r, t, q): return [(l + q, b + q), (r - q, b + q), (r - q, t - q), (l + q, t - q)]
    light = tinted(kind, 0.34)
    # Up a rounded shoulder, over a flat ridge and down a bevel to the key, which lies lower.
    moulded(rect(-w / 2, -h / 2, w / 2, h / 2, corner), corner,
            [(0.0, 0.0), (0.0, 2.2), (0.3, 3.3), (0.8, 4.1), (1.4, 4.4), (band - 1.3, 4.4), (band - 0.7, 3.9), (band, 2.2), (band, 0.4)], light, 70)
    if kind == 'body':  # the gap, and the key's edge, which stay black
        moulded(rect(-w / 2 + band - 0.1, -h / 2 + band - 0.1, w / 2 - band + 0.1, h / 2 - band + 0.1, 0.9), 0.9, [(0.0, 0.5), (0.0, 0.6)], dark_hole())
    face = emission('unlit', (0, 0, 0), 1.0) if kind == 'body' else material('face', (0.010, 0.010, 0.011), 0.0, 0.34, 0.13, bump=('noise', 2.6, 0.06, 0.05))
    q = band + 0.7
    moulded(rect(-w / 2 + q, -h / 2 + q, w / 2 - q, h / 2 - q, 1.2), 1.2, [(0.0, 0.5), (0.0, 2.2), (0.25, 2.6), (0.7, 2.8)], face, 60)
    if tab:
        moulded(rect(-14.0, h / 2 - 12.5, 14.0, h / 2 - 1.6, 2.4), 2.4, [(0.0, 1.0), (0.0, 4.4), (0.2, 4.6)], light)

def ringed_knob():  # radius 40: a toothed foot, a bright thin edge and a flat black top. The white line is the plugin's
    lathe('foot', [(40.0, 0.0), (40.0, 6.0), (39.0, 8.0), (36.6, 9.0)], black_plastic(0.42), 480,
          lambda a, r, z: r - 2.0 * (0.5 - 0.5 * math.cos(48 * a)) if r > 38 else r, 30)
    lathe('edge', [(36.6, 8.0), (36.6, 20.0), (35.6, 22.2), (34.0, 23.0), (32.8, 22.4)], chrome(0.30), 256, None, 50)
    lathe('top', [(33.0, 21.8), (32.2, 22.6), (26.0, 23.6), (14.0, 24.6), (0.01, 25.0)], material('top', (0.030, 0.030, 0.032), 0.0, 0.42, 0.22, bump=('noise', 3.0, 0.10, 0.06)), 192, None, 60)

def flat_key(kind, w, h):  # a hard plastic key with a flat top and a wide bevel, in a dark gap
    x, y = w / 2 - 1.5, h / 2 - 1.5
    corners = [(-x, -y), (x, -y), (x, y), (-x, y)]
    if kind == 'body':
        moulded(corners, 1.5, [(-1.3, 0.05), (-1.3, 0.1)], dark_hole())
        m = material('body', (0.66, 0.66, 0.66), 0.0, 0.7, 0.0, bump=('noise', 2.2, 0.30, 0.25))
    else:
        m = tinted(kind, 0.45)
    moulded(corners, 1.5, [(0.0, 0.0), (0.0, 3.4), (0.5, 4.0), (1.45, 5.2)], m, angle=20)

def soft_key(kind):  # 58 x 56: a silicone key, round at its corners and softly domed, lit through from below
    corners = [(-21, -20), (21, -20), (21, 20), (-21, 20)]
    if kind == 'body': moulded(corners, 8.0, [(-1.2, 0.05), (-1.2, 0.1)], dark_hole())
    moulded(corners, 8.0, [(0.0, 0.0), (0.0, 3.6), (0.3, 4.6), (1.0, 5.4), (2.0, 5.8), (3.4, 6.0), (6.0, 6.05)], matt_tint(kind), 80)

def step_key(kind):  # 42 x 58: a coloured key whose top end, where its lamp is, lies lower than the rest
    for t, b, h in ((29.0, 15.4, 2.6), (15.0, -29.0, 6.0)):
        corners = [(-19.4, b + 1.6), (19.4, b + 1.6), (19.4, t - 1.6), (-19.4, t - 1.6)]
        if kind == 'body': moulded(corners, 1.6, [(-1.3, 0.05), (-1.3, 0.1)], dark_hole())
        moulded(corners, 1.6, [(0.0, 0.0), (0.0, h - 1.8), (0.5, h - 1.1), (1.5, h)], tinted(kind, 0.36), angle=20)

def capped_knob(kind):  # radius 40: a black toothed foot and a flat cap in any colour. The line on it is the plugin's
    foot = emission('unlit', (0, 0, 0), 1.0) if kind == 'body' else black_plastic(0.42)
    lathe('foot', [(40.0, 0.0), (40.0, 5.0), (39.0, 7.5), (36.0, 9.5), (33.6, 12.0), (32.8, 24.0), (32.0, 25.0)], foot, 480,
          lambda a, r, z: r - 1.6 * (0.5 - 0.5 * math.cos(40 * a)) if r > 32.5 else r, 30)
    lathe('cap', [(31.8, 18.0), (31.8, 25.2), (31.2, 26.6), (29.8, 27.2), (26.0, 27.3), (0.01, 27.1)], tinted(kind, 0.42), 256, None, 60)

def dial_knob():  # radius 40: a wide black skirt, a grip with broad flats cut round it and a flat matt top. The lines are the plugin's
    m = material('dial', (0.007, 0.007, 0.0075), 0.0, 0.50, 0.22, bump=('noise', 3.0, 0.10, 0.08))
    lathe('skirt', [(40.0, 0.0), (40.0, 2.4), (39.3, 3.6), (37.5, 4.4), (33.5, 6.2), (33.0, 7.0)], m, 256, None, 60)
    lathe('grip', [(33.0, 6.0), (32.0, 22.0), (31.4, 24.0), (30.2, 25.0), (28.6, 25.4), (0.01, 25.2)], m, 480,
          lambda a, r, z: r - 1.1 * abs(math.sin(9 * a)) if r > 31.0 and z < 24.5 else r, 26)

def dome_button():  # radius 31: a pebbled black dome in a sunken ring
    lathe('ring', [(33.5, 0.0), (33.3, 1.0), (32.6, 1.5), (31.6, 1.2), (31.2, 0.2)], black_plastic(0.35), 192, None, 50)
    dome = [(29.6 * math.cos(q), 3.0 + 9.0 * math.sin(q)) for q in [PI / 2 * i / 20 for i in range(20)]] + [(0.01, 12.0)]
    lathe('dome', [(29.6, 0.0)] + dome, material('pebbled', (0.016, 0.016, 0.017), 0.0, 0.40, 0.5, bump=('noise', 1.6, 0.35, 0.30)), 256, None, 80)

def pointer_knob(kind, turn):  # radius 40: a round black foot and body, and on it a small cap in any colour that runs out into a pointer
    black = emission('unlit', (0, 0, 0), 1.0) if kind == 'body' else material('rubber', (0.010, 0.010, 0.011), 0.0, 0.62, 0.24)
    flat = matt_tint(kind)
    lathe('foot', [(40.0, 0.0), (40.0, 5.0), (39.4, 6.6), (38.0, 7.6), (33.0, 11.5), (30.2, 17.0), (28.8, 21.0), (27.4, 22.2), (0.01, 22.2)], black, 256, None, 60)
    lathe('cap', [(22.0, 18.0), (22.0, 23.2), (21.5, 23.8), (0.01, 23.8)], flat, 192, None, 60)
    # The pointer: a raised bar from the middle of the cap out to the edge of the foot, bent down over it
    solid(pointing(turn, [(-2.7, 0.0), (2.7, 0.0), (2.6, 22.0), (2.4, 39.6), (-2.4, 39.6), (-2.6, 22.0)]), lambda y: 27.6 - max(0.0, y - 22.0) * 0.85, 7.0, flat, 22.0)

def clear_knob(kind):  # radius 40: one piece of clear plastic, lit from below, in any colour: toothed, with a sunken top. The line on it is the plugin's
    m = tinted(kind, 0.30)
    if kind == 'body':  # the light comes up through it: brightest across the top, dim down in the teeth
        n, l = m.node_tree.nodes, m.node_tree.links
        c, length, ramp, light = n.new('ShaderNodeTexCoord'), n.new('ShaderNodeVectorMath'), n.new('ShaderNodeValToRGB'), n.new('ShaderNodeEmission')
        length.operation = 'LENGTH'
        scale = n.new('ShaderNodeMapping'); scale.inputs['Scale'].default_value = (1 / 40, 1 / 40, 0)
        l.new(c.outputs['Object'], scale.inputs[0]); l.new(scale.outputs[0], length.inputs[0]); l.new(length.outputs['Value'], ramp.inputs[0])
        e = ramp.color_ramp.elements
        e[0].position, e[0].color, e[1].position, e[1].color = 0.0, (0.62, 0.62, 0.62, 1), 1.0, (0.05, 0.05, 0.05, 1)
        for q, v in ((0.62, 0.42), (0.74, 0.30), (0.80, 0.44), (0.88, 0.16)): e.new(q).color = (v, v, v, 1)
        l.new(ramp.outputs[0], light.inputs[0])
        both, out = n.new('ShaderNodeAddShader'), n['Material Output']
        l.new(n['Principled BSDF'].outputs[0], both.inputs[0]); l.new(light.outputs[0], both.inputs[1]); l.new(both.outputs[0], out.inputs[0])
    lathe('knob', [(40.0, 0.0), (40.0, 5.0), (38.6, 8.0), (36.0, 12.0), (34.0, 24.0), (32.6, 26.6), (31.0, 27.4), (29.0, 27.2), (27.6, 25.2), (24.0, 24.4), (0.01, 24.2)], m, 480,
          lambda a, r, z: r - 1.7 * (0.5 - 0.5 * math.cos(36 * a)) if r > 33.0 and z < 25.0 else r, 40)

def lamped_key(kind):  # 52 x 52: a square key in a tall sloping surround, with a small window for its lamp near the top (the plugin lights it)
    def square(half, q): return [(q - half, q - half), (half - q, q - half), (half - q, half - q), (q - half, half - q)]
    if kind == 'body': table()
    edge = material('edge', (0.63, 0.61, 0.56), 0.0, 0.7, 0.0) if kind == 'body' else tinted(kind, 0.5)
    v = [(x, y, z) for half, z in ((26.0, 0.0), (25.8, 1.2), (25.4, 1.6), (20.9, 8.6), (20.5, 8.8), (20.1, 8.6), (20.1, 4.0)) for x, y in square(half, 0.0)]
    mesh('surround', v, [(4 * r + i, 4 * r + (i + 1) % 4, 4 * r + 4 + (i + 1) % 4, 4 * r + 4 + i) for r in range(6) for i in range(4)], edge, smooth=False)
    if kind == 'body': moulded(square(20.1, 1.0), 1.0, [(0.0, 4.0), (0.0, 4.2)], material('gap', (0.50, 0.485, 0.445), 0.0, 0.7, 0.0))
    # Its sides lean in and its edges are rounded over, more at the corners.
    moulded(square(19.8, 6.4), 6.4, [(0.0, 4.0), (0.5, 9.0), (1.0, 11.2), (1.8, 12.5), (2.9, 13.2), (4.4, 13.5), (6.0, 13.55)], tinted(kind, 0.46), 80)
    lamp = [(-7.6, 10.4), (7.6, 10.4), (7.6, 15.6), (-7.6, 15.6)]
    moulded(lamp, 0.7, [(0.0, 12.0), (0.0, 13.8)], emission('unlit', (0, 0, 0), 1.0) if kind == 'body' else black_plastic(0.3))

def table(colour=(0.62, 0.60, 0.53)):
    # The pale case round a part, out of the picture: what lights the part from below and gives its sides their colour.
    o = mesh('table', [(-300, -300, 0), (300, -300, 0), (300, 300, 0), (-300, 300, 0)], [(0, 1, 2, 3)], material('table', colour, 0.0, 0.8, 0.1), smooth=False)
    hide_from(o, 'camera')

# A tall round drum seen a little from the front, as a photograph of the whole machine shows it: its flat cap lies up and to
# the left of its foot, and its side shows below and to the right. The light and the lean stay put as it turns, so one
# picture does. Its cap's middle is DRUM_CAP from the picture's; the mark on it is the plugin's.
DRUM_CAP, DRUM_HEIGHT = (-4.0, 7.6), 30.0
def drum_knob(cap, wall):
    table()
    def leaning(o):
        for v in o.data.vertices:
            t = 2.0 * v.co.z / DRUM_HEIGHT - 1.0
            v.co.x += DRUM_CAP[0] * t; v.co.y += DRUM_CAP[1] * t
        o.data.update()
        return o
    side = material('side', wall, 0.0, 0.62, 0.25, bump=('noise', 2.0, 0.10, 0.08))
    leaning(lathe('side', [(35.6, 0.0), (35.6, 1.0), (34.6, DRUM_HEIGHT - 3.0)], side, 480,
                  lambda a, r, z: r - 0.45 * (0.5 - 0.5 * math.cos(60 * a)), 80))
    leaning(lathe('rim', [(34.6, DRUM_HEIGHT - 3.2), (34.9, DRUM_HEIGHT - 2.6), (34.9, DRUM_HEIGHT - 1.0), (34.5, DRUM_HEIGHT - 0.3), (33.7, DRUM_HEIGHT), (33.0, DRUM_HEIGHT - 0.3)],
                  material('rim', (0.008, 0.008, 0.008), 0.0, 0.35, 0.5), 256, None, 80))
    leaning(prism('cap', [(33.2 * math.cos(TAU * i / 256), 33.2 * math.sin(TAU * i / 256)) for i in range(256)], DRUM_HEIGHT - 1.0, DRUM_HEIGHT - 0.1,
                  material('cap', cap, 0.0, 0.65, 0.25, bump=('noise', 3.2, 0.25, 0.10))))
def grey_drum(): drum_knob((0.135, 0.142, 0.115), (0.52, 0.505, 0.42))
def black_drum(): drum_knob((0.008, 0.008, 0.009), (0.44, 0.43, 0.36))

# Behringer's drum machine knobs, radius 40. Seen from above they show where they point by their shape alone, so there is a
# picture for every few degrees and the light stays where it is.
def grey_plastic(): return material('grey', (0.050, 0.050, 0.052), 0.0, 0.46, 0.5, bump=('noise', 2.6, 0.22, 0.12))

def silver_plastic(): return material('silver', (0.560, 0.565, 0.570), 0.55, 0.36, 0.5, bump=('noise', 2.6, 0.16, 0.10))

def solid(outline, height, foot, mat, split=None):
    # A block from its outline, standing on `foot`, its top at height(along); split: where along it the top bends.
    v, n = [], len(outline)
    for x, along, px, py in outline: v.append((px, py, foot))
    for x, along, px, py in outline: v.append((px, py, height(along)))
    f = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    if split is None: f.append(tuple(range(n, 2 * n)))
    else:
        f.append(tuple(n + i for i in range(n) if outline[i][1] >= split - 1e-6))
        f.append(tuple(n + i for i in range(n) if outline[i][1] <= split + 1e-6))
    return mesh('solid', v, f, mat, smooth=False)

def pointing(turn, points):  # (across, along the pointer) to the picture, the pointer turned clockwise from the top
    c, s = math.cos(turn), math.sin(turn)
    return [(x, y, x * c + y * s, -x * s + y * c) for x, y in points]

def facet_knob(turn, silver=False):  # a round knob with a slope cut from the side it points to, a ring of teeth and a small index
    m = silver_plastic() if silver else grey_plastic()
    lathe('skirt', [(40.0, 0.0), (40.0, 5.0), (39.4, 8.0), (38.0, 11.5), (36.4, 14.0), (35.0, 15.2), (34.6, 15.0)], m, 192, None, 60)
    lathe('under', [(34.8, 13.0), (0.01, 13.0)], m, 96)
    lathe('teeth', [(34.6, 13.0), (34.6, 22.0), (33.6, 23.0), (32.4, 23.0)], m, 480, lambda a, r, z: r - (0.9 * (0.5 - 0.5 * math.cos(60 * (a + turn))) if r > 33 else 0), 30)
    top, bend, slope = 32.4, 15.0, 0.62
    a = math.asin(bend / top)
    arcs = [a + (PI - 2 * a) * i / 60 for i in range(61)] + [PI - a + (PI + 2 * a) * i / 120 for i in range(1, 120)]
    height = lambda y: 27.0 - max(0.0, y - bend) * slope
    solid(pointing(turn, [(top * math.cos(q), top * math.sin(q)) for q in arcs]), height, 12.0, m, bend)
    ridge = material('ridge', (0.8,) * 3 if silver else (0.16, 0.16, 0.165), 0.0, 0.4, 0.5)
    w = math.sqrt(top * top - bend * bend) - 0.6
    solid(pointing(turn, [(-w, bend - 0.45), (w, bend - 0.45), (w, bend + 0.45), (-w, bend + 0.45)]), lambda y: 27.05, 26.0, ridge)
    solid(pointing(turn, [(-2.2, 30.5), (2.2, 30.5), (2.2, 36.6), (-2.2, 36.6)]), lambda y: 24.0, 10.0, material('index', (0.40, 0.40, 0.405) if silver else (0.085, 0.085, 0.088), 0.0, 0.4, 0.5))

def bar_knob(turn, silver=False):  # a selector: a wide bar across it to hold, sloped where it points
    m = silver_plastic() if silver else grey_plastic()
    lathe('skirt', [(40.0, 0.0), (40.0, 9.0), (39.5, 10.5), (38.6, 11.0), (0.01, 11.0)], m, 192, None, 50)
    half, edge, bend = 20.5, 38.4, 13.0
    end = lambda r, x: math.sqrt(r * r - x * x)
    arc = [(x, end(edge, x)) for x in [half - 2 * half * i / 24 for i in range(25)]]
    bar = arc + [(-half, bend)] + [(-x, -y) for x, y in arc] + [(half, bend)]
    solid(pointing(turn, bar), lambda y: 25.0 - max(0.0, y - bend) * 0.42, 8.0, m, bend)
    ridge = material('ridge', (0.8,) * 3 if silver else (0.15, 0.15, 0.155), 0.0, 0.4, 0.5)
    solid(pointing(turn, [(-half, bend - 0.45), (half, bend - 0.45), (half, bend + 0.45), (-half, bend + 0.45)]), lambda y: 25.05, 24.0, ridge)
    for side in (1, -1):
        x0 = half + 2.0
        reach = math.acos(x0 / edge)
        piece = [(side * edge * math.cos(q), edge * math.sin(q)) for q in [side * (reach - 2 * reach * i / 40) for i in range(41)]]
        solid(pointing(turn, piece[::-1]), lambda y: 20.0, 8.0, m)

def lever(direction):  # a slot switch's thick metal lever, leaning up (1) or down (-1) out of its slot
    brass = material('brass', (0.62, 0.57, 0.38), 0.45, 0.24, 0.6)
    away, tall = 32.0, 30.0
    shaft = lathe('shaft', [(9.0, 0.0), (9.6, math.hypot(away, tall))], brass, 128)
    shaft.location = (0, 0, -4)
    shaft.rotation_euler = (-direction * math.atan2(away, tall), 0, 0)
    tip = lathe('tip', [(9.6, -6.0), (9.6, 1.6), (9.2, 2.4), (8.4, 2.7), (0.01, 2.7)], chrome(0.2), 128, None, 40)
    tip.location = (0, direction * away, tall - 4)
    tip.rotation_euler = (-direction * math.radians(16), 0, 0)

STEEL = {'up': (0, 28), 'down': (0, -28), 'left': (-26, 0), 'middle': (0, 0), 'right': (26, 0)}
def steel_lever(x, y):  # the same thing thinner and of bright steel, leaning x and y pixels out of its slot
    away, tall = math.hypot(x, y), 32.0
    turn = math.atan2(-x, y) if away else 0.0
    shaft = lathe('shaft', [(8.6, 0.0), (10.0, math.hypot(away, tall))], material('steel', (0.42, 0.42, 0.41), 0.45, 0.26, 0.6), 128)
    shaft.location = (0, 0, -4)
    shaft.rotation_euler = (-math.atan2(away, tall), 0, turn)
    tip = lathe('tip', [(10.0, -6.0), (10.0, 1.4), (9.6, 2.4), (8.6, 2.9), (0.01, 3.2)], chrome(0.2), 128, None, 40)
    tip.location = (x, y, tall - 4)
    tip.rotation_euler = (-math.radians(16) if away else 0.0, 0, turn)

def slide_cap():  # a slide switch's ridged cap, 20 by 24
    m = grey_plastic()
    moulded([(-9, -11), (9, -11), (9, 11), (-9, 11)], 1.0, [(0.0, 0.0), (0.0, 5.0), (0.6, 5.6)], m)
    for i in range(5):
        y = -9.0 + 4.5 * i
        moulded([(-8.8, y - 0.9), (8.8, y - 0.9), (8.8, y + 0.9), (-8.8, y + 0.9)], 0.4, [(0.0, 5.0), (0.0, 7.4), (0.4, 7.8)], m)

def round_jack():  # a black ring, radius 16.5, round a bright sleeve
    lathe('ring', [(16.5, 0.0), (16.5, 3.0), (16.1, 4.0), (15.2, 4.5), (13.0, 4.7), (11.6, 4.4), (11.0, 3.4)], black_plastic(0.3), 192, None, 50)
    lathe('sleeve', [(11.0, 2.0), (10.8, 3.6), (10.0, 4.4), (9.0, 4.4), (8.0, 3.4), (7.5, 1.0), (7.3, -3.0)], chrome(0.12), 192, None, 60)
    lathe('hole', [(7.4, 0.0), (6.4, -1.0), (6.2, -3.0), (0.01, -3.0)], dark_hole(), 96)

def collar(inner, outer, colour=(0.42, 0.395, 0.245)):  # the raised ring of the panel's own metal that a knob stands in
    gold = material('collar', colour, 0.35, 0.40, 0.4)
    band = outer - inner
    return lambda: lathe('collar', [(outer, 0.0), (outer - 0.4, 1.4), (outer - 0.3 * band, 2.0), (outer - 0.42 * band, 1.0), (inner + 0.2 * band, 0.9), (inner, 1.6), (inner - 0.6, 0.0)], gold, 192, None, 40) \
        and lathe('well', [(inner - 0.4, 0.3), (0.01, 0.3)], dark_hole(), 96)

def skirted_knob():
    # Radius 23: a tall black knob on a wide thin skirt, its top a shallow dish. The white line is the plugin's.
    gloss = material('gloss', (0.010, 0.010, 0.011), 0.0, 0.20, 0.65, bump=('noise', 2.0, 0.05, 0.05))
    def grip(a, r, z):  # faint flutes down the body
        return r - 0.35 * (0.5 - 0.5 * math.cos(36 * a)) if 15.0 < r < 18.2 and 5.0 < z < 23.0 else r
    lathe('knob', [(23.0, 0.0), (23.0, 1.6), (22.7, 2.4), (22.0, 2.9), (20.2, 3.5), (18.9, 4.2), (18.2, 5.4), (17.9, 8.0), (17.2, 15.0), (16.6, 22.0),
                   (16.4, 23.4), (15.8, 24.4), (14.8, 24.9), (13.4, 24.9), (9.0, 24.3), (0.01, 24.0)], gloss, 432, grip, 50)

# A whole front, in the editor's own pixels (the product's editor puts the controls on it): a painted plate with
# its colours screened on thick enough to feel, slots cut through it for faders, sockets and screws. Lettering is
# the plugin's, so it stays sharp at any size.
FACE_W, FACE_H, FACE_INK = 1456, 640, 3  # ink pixels per reference pixel
class Ink:
    # Each shape is a distance to its edge, negative inside, so edges come out smooth.
    def __init__(self, paint):
        import numpy as np
        self.np, k = np, FACE_INK
        self.X, self.Y = np.meshgrid((np.arange(FACE_W * k, dtype=np.float32) + 0.5) / k + 22, (np.arange(FACE_H * k, dtype=np.float32) + 0.5) / k)
        self.colour = np.empty(self.X.shape + (3,), np.float32); self.colour[:] = paint
        self.height = np.zeros(self.X.shape + (1,), np.float32)
    def box(self, l, t, r, b, tl=0.0, tr=None, br=None, bl=None):
        np, X, Y = self.np, self.X, self.Y
        tr, br, bl = (tl if q is None else q for q in (tr, br, bl))
        cx, cy = (l + r) / 2, (t + b) / 2
        q = np.where(X < cx, np.where(Y < cy, tl, bl), np.where(Y < cy, tr, br)).astype(np.float32)
        dx, dy = np.abs(X - cx) - (r - l) / 2 + q, np.abs(Y - cy) - (b - t) / 2 + q
        return np.minimum(np.maximum(dx, dy), 0) + np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) - q
    def outline(self, l, t, r, b, corner, thick=1.5): return self.np.abs(self.box(l, t, r, b, corner) + thick / 2) - thick / 2
    def poly(self, points):  # a convex shape, its points clockwise on the panel
        np, X, Y = self.np, self.X, self.Y
        d = np.full_like(X, -1e6)
        for (x0, y0), (x1, y1) in zip(points, points[1:] + points[:1]):
            n = math.hypot(x1 - x0, y1 - y0)
            d = np.maximum(d, ((X - x0) * (y1 - y0) - (Y - y0) * (x1 - x0)) / n)
        return d
    def print(self, shapes, ink):
        np, d = self.np, self.np.full_like(self.X, 1e6)
        for q in shapes: np.minimum(d, q, out=d)
        self.colour += (np.array(ink, np.float32) - self.colour) * np.clip(0.5 - d * FACE_INK, 0, 1)[..., None]
        self.height = np.maximum(self.height, np.clip(0.5 - d / 1.4, 0, 1)[..., None])  # the ink's rounded edge
    def images(self):
        def image(name, data, plain):
            im = bpy.data.images.new(name, self.X.shape[1], self.X.shape[0], float_buffer=plain)
            if plain: im.colorspace_settings.name = 'Non-Color'
            rgba = self.np.ones(self.X.shape + (4,), self.np.float32)
            rgba[..., :3] = data
            im.pixels.foreach_set(rgba[::-1].ravel())
            im.update()
            im.pack()
            return im
        return image('ink', self.colour, False), image('ink height', self.height, True)

def sds3_ink():
    ink = Ink((0.115, 0.115, 0.122))
    np, X, Y, box, poly = ink.np, ink.X, ink.Y, ink.box, ink.poly
    drums, master = [22 + 296 * i for i in range(4)], 1206
    overall, effects = master + 82, master + 226
    red = [box(drums[0] + 146, 144, overall + 45, 238, 45, 45, 0, 45), box(overall - 38, 144, overall + 45, 402, 0, 45, 38, 38),
           box(drums[0] + 30, 430, effects + 38, 512, 0, 0, 24, 0), box(effects - 38, 40, effects + 38, 470, 36, 36, 0, 0)]
    red += [box(x + 164, 374, x + 254, 460, 43, 43, 0, 0) for x in drums]
    blue = [q for x in drums for q in (box(x + 35, 144, x + 125, 512, 43, 43, 0, 0), box(x + 6, 398, x + 60, 512, 8, 0, 0, 8))]
    white = [box(x - 1.6, 44, x + 1.6, 604) for x in drums[1:] + [master]]
    for x, length in [(x + 148, 196) for x in drums] + [(master + 136, 186)]:
        white += [box(x - length / 2 + length * i / 6 - 1.3, 531 if i % 2 == 0 else 536, x - length / 2 + length * i / 6 + 1.3, 547) for i in range(7)]
    ax = overall + 30  # the arrows either side of the middle of OVERALL PITCH
    white += [box(ax - 1.8, 200, ax + 1.8, 260), box(ax - 1.8, 284, ax + 1.8, 344),
              poly([(ax, 182), (ax + 6.5, 202), (ax - 6.5, 202)]), poly([(ax, 362), (ax - 6.5, 342), (ax + 6.5, 342)])]
    for x in drums:  # the bent arrows, outlined, from the middle to noise and to tone
        for side in (-1, 1):
            c, r = x + 209, 37.0
            a = np.arctan2(Y - 306, (X - c) * side)  # 0 straight out, growing downwards
            d = np.hypot(X - c, Y - 306)
            band = np.maximum(np.abs(d - r) - 3.0, np.maximum((-0.42 - a) * r, (a - 0.36) * r))
            tip, back, half = 0.72, 0.36, 6.5
            head = np.maximum(np.abs(d - r) - np.clip((tip - a) / (tip - back), 0, 1) * half, np.maximum((back - a) * r, (a - tip) * r + 1.0))
            whole = np.minimum(band, head)
            white.append(np.where((X - c) * side > 0, np.abs(whole + 0.8) - 0.8, 1e6))
    for shapes, colour in ((red, (0.72, 0.135, 0.115)), (blue, (0.045, 0.36, 0.83)), (white, (0.92, 0.92, 0.89))):
        ink.print(shapes, colour)
    return ink

def prism(name, outline, low, high, mat):  # a closed solid from an outline
    n = len(outline)
    v = [(x, y, z) for z in (low, high) for x, y in outline]
    f = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(reversed(range(n))), tuple(range(n, 2 * n))]
    return mesh(name, v, f, mat, smooth=False)

def capsule(x, y, w, h):  # a slot's outline, round at both ends
    r, pts = min(w, h) / 2, []
    dx, dy = w / 2 - r, h / 2 - r
    for i in range(48):
        a = TAU * (i + 0.5) / 48
        pts.append((x + math.copysign(dx, math.cos(a)) + r * math.cos(a), y + math.copysign(dy, math.sin(a)) + r * math.sin(a)))
    return pts

def move(before, x, y):  # everything made since `before`, to a place on the panel
    for o in bpy.data.objects:
        if o not in before and o.type == 'MESH':
            o.location.x += x; o.location.y += y

def midi_socket():  # radius 28: a moulded black surround, a deep round well lined with a metal screen, and at its bottom five holes like
    # keyholes, on a half circle, with the ends of the contacts showing in them. The key lets the plug in one way round only.
    lathe('surround', [(28.0, 0.0), (28.0, 1.8), (27.3, 2.9), (26.0, 3.2), (23.4, 3.2), (22.5, 2.7), (22.1, 1.8), (22.0, -2.0)], black_plastic(0.36), 256, None, 50)
    lathe('screen', [(22.1, 0.2), (21.5, 0.5), (20.7, 0.3), (20.4, -0.4), (20.4, -9.0)], nickel(0.24), 256, None, 50)
    lathe('floor', [(20.5, -8.0), (19.7, -8.0), (19.2, -7.6), (0.01, -7.6)], black_plastic(0.5), 192, None, 50)
    contact = nickel(0.3)
    for i in range(5):
        a = PI + PI * i / 4
        turned = lambda pts, a=a: [(14.0 * math.cos(a) + x * math.cos(a) - y * math.sin(a), 14.0 * math.sin(a) + x * math.sin(a) + y * math.cos(a)) for x, y in pts]
        rim = black_plastic(0.22)
        for q, z, mat in ((0.45, -7.5, rim), (0.0, -7.4, dark_hole())):
            prism('slot', turned(capsule(0, 0, 10.4 + 2 * q, 2.4 + 2 * q)), -8.0, z, mat)
            prism('hole', turned(capsule(0, 0, 6.6 + 2 * q, 6.6 + 2 * q)), -8.0, z + 0.02, mat)
        prism('contact', turned([(-2.3, -0.9), (-0.2, -2.0), (1.1, -1.9), (1.1, 1.9), (-0.2, 2.0), (-2.3, 0.9)]), -8.0, -7.33, contact)
        prism('bore', turned(capsule(0.6, 0, 3.2, 3.0)), -8.0, -7.3, dark_hole())
    prism('key', [(-3.4, 14.6), (3.4, 14.6), (3.4, 22.3), (-3.4, 22.3)], -8.0, -1.3, black_plastic(0.3))
    prism('notch', [(-2.3, 15.6), (2.3, 15.6), (2.3, 23.2), (-2.3, 23.2)], -8.0, -1.2, dark_hole())

def recess(outline, depth, edge, floor):  # a hole in the panel: its edge turned in and catching the light, its walls, and what lies at the bottom
    # outline (inset): the hole's edge that much further in.
    rings = [outline(inset) for inset, z in ((0.0, 0.0), (0.35, 0.0), (0.75, -0.4), (0.9, -1.0), (0.9, -depth))]
    n, zs = len(rings[0]), (0.0, 0.0, -0.4, -1.0, -depth)
    v = [(x, y, z) for ring, z in zip(rings, zs) for x, y in ring]
    mesh('edge', v, [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(len(rings) - 1) for i in range(n)], edge, angle=50)
    prism('floor', rings[-1], -depth - 1.0, -depth, floor)

def fader_slot():  # 5 wide; its middle is stretched, so nothing changes along it (UI/PanelArt.cpp, faderSlot)
    recess(lambda q: capsule(0, 0, 6.4 - 2 * q, 57.4 - 2 * q), 14.0, material('edge', (0.030, 0.030, 0.032), 0.0, 0.30, 0.6), dark_hole())
    prism('rail', capsule(0, 0, 2.2, 52), -11.0, -8.0, material('rail', (0.10, 0.10, 0.105), 1.0, 0.45))

def meter_window():  # 20 x 60: smoked glass let into the panel; its corners stay and its sides are stretched (meterWindow)
    def rounded(q, w=20.0, h=60.0, r=2.6):
        r, pts = r - q, []
        for cx, cy, a0 in ((w / 2 - q - r, h / 2 - q - r, 0), (-w / 2 + q + r, h / 2 - q - r, 1), (-w / 2 + q + r, -h / 2 + q + r, 2), (w / 2 - q - r, -h / 2 + q + r, 3)):
            pts += [(cx + r * math.cos((a0 + i / 8) * PI / 2), cy + r * math.sin((a0 + i / 8) * PI / 2)) for i in range(9)]
        return pts
    recess(rounded, 1.8, material('edge', (0.035, 0.035, 0.037), 0.0, 0.28, 0.6), material('glass', (0.0025, 0.0027, 0.003), 0.0, 0.25, 0.12))

FACE_SCREWS = [(x, y) for y in (17, 623) for x in (76, 568, 960, 1454)]
def front(ink, slots=(), sockets=(), screws=FACE_SCREWS, metallic=0.0, rough=0.42, gold=None, fixtures=(), rails=True, leather=False, shine=0.34):
    # slots: outlines cut through, each with a fader's rail behind it. sockets: (model, x, y, radius). fixtures: (model, x, y),
    # standing on the panel. gold: a moulded case of this colour instead of a plate between black lips, its front edge
    # sloping away from this far down. leather: its surface is a coarse pebbled one, smooth where there is ink;
    # a number: finer pebbles, as round as they are long.
    at = lambda x, y: (x - 750, 320 - y)
    colour, height = ink.images()
    m = material('ink', (0, 0, 0), metallic, rough, shine)
    n, l = m.node_tree.nodes, m.node_tree.links
    p = n['Principled BSDF']
    c, mp = n.new('ShaderNodeTexCoord'), n.new('ShaderNodeMapping')
    mp.inputs['Scale'].default_value = (1 / FACE_W, 1 / FACE_H, 1)
    mp.inputs['Location'].default_value = (0.5, 0.5, 0)
    l.new(c.outputs['Object'], mp.inputs[0])
    def picture(im):
        t = n.new('ShaderNodeTexImage'); t.image, t.extension = im, 'EXTEND'
        l.new(mp.outputs[0], t.inputs[0])
        return t.outputs[0]
    l.new(picture(colour), p.inputs['Base Color'])
    # The satin finish: a fine grain along the panel, under the ink's edges.
    gm, grain = n.new('ShaderNodeMapping'), n.new('ShaderNodeTexNoise')
    gm.inputs['Scale'].default_value = (0.16, 1.0, 1.0) if gold is None else (1.0, 1.0, 1.0)
    grain.inputs['Scale'].default_value, grain.inputs['Detail'].default_value = (1.1, 4) if gold is None else (0.55, 2)
    l.new(c.outputs['Object'], gm.inputs[0]); l.new(gm.outputs[0], grain.inputs['Vector'])
    fine, edge = n.new('ShaderNodeBump'), n.new('ShaderNodeBump')
    fine.inputs['Strength'].default_value, fine.inputs['Distance'].default_value = (0.34, 0.25) if gold is None else (0.5, 0.5)
    edge.inputs['Strength'].default_value, edge.inputs['Distance'].default_value = 0.85, 0.55
    if leather:
        grain.inputs['Scale'].default_value, grain.inputs['Detail'].default_value, grain.inputs['Distortion'].default_value = 0.52, 0.5, 0.4
        if leather is not True: gm.inputs['Scale'].default_value, grain.inputs['Scale'].default_value = (1.0, 1.0, 1.0), leather
        fine.inputs['Distance'].default_value = 1.05
        bare = n.new('ShaderNodeMath'); bare.operation, bare.inputs[0].default_value = 'SUBTRACT', 1.0
        most = n.new('ShaderNodeMath'); most.operation, most.inputs[1].default_value = 'MULTIPLY', 0.8
        l.new(picture(height), bare.inputs[1]); l.new(bare.outputs[0], most.inputs[0]); l.new(most.outputs[0], fine.inputs['Strength'])
    l.new(grain.outputs['Fac'], fine.inputs['Height'])
    l.new(picture(height), edge.inputs['Height'])
    l.new(fine.outputs[0], edge.inputs['Normal'])
    l.new(edge.outputs[0], p.inputs['Normal'])

    W, H = FACE_W / 2, FACE_H / 2
    front_edge = -H + 6 if gold is None else H - gold
    plate = prism('plate', [(-W, front_edge), (W, front_edge), (W, H - 6), (-W, H - 6)], -4.0, 0.0, m)
    def slot(x, y, w, h, square=False):
        cx, cy = at(x, y)
        return [(cx - w / 2, cy - h / 2), (cx + w / 2, cy - h / 2), (cx + w / 2, cy + h / 2), (cx - w / 2, cy + h / 2)] if square else capsule(cx, cy, w, h)
    slots = [slot(*q) for q in slots]
    holes = slots + [capsule(*at(x, y), 2 * radius + 0.4, 2 * radius) for model, x, y, radius in sockets]
    for hole in holes:
        cutter = prism('cutter', hole, -10.0, 10.0, m)
        cutter.hide_render = True
        cut = plate.modifiers.new('cut', 'BOOLEAN')
        cut.operation, cut.object = 'DIFFERENCE', cutter
    # Behind the slots: a dark case, and each fader's rail catching a little light.
    prism('inside', [(-W, -H), (W, -H), (W, H), (-W, H)], -30.0, -22.0, dark_hole())
    rail = material('rail', (0.10, 0.10, 0.105), 1.0, 0.45)
    for hole in slots if rails else ():
        xs, ys = [x for x, y in hole], [y for x, y in hole]
        across = max(xs) - min(xs) > max(ys) - min(ys)
        cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
        prism('rail', capsule(cx, cy, max(xs) - min(xs) if across else 2.6, 2.6 if across else max(ys) - min(ys)), -12.0, -9.0, rail)
    # The case's lip above and below, standing a little proud, its edge turned over.
    lip = material('lip', (0.016, 0.016, 0.017), 0.0, 0.35, 0.5)
    if gold is not None:
        # The case's own rounded rim, catching the light along the top and the left, and its sloping front.
        rim = [(6.0, 0.0), (4.6, 0.5), (3.0, 0.3), (1.2, -1.2), (0.0, -4.0)]
        k = len(rim)
        for line in ([(x, H - inset, z) for x in (-W, W) for inset, z in rim], [(-W + inset, y, z) for y in (-H, H) for inset, z in rim],
                     [(W - inset, y, z) for y in (H, -H) for inset, z in rim]):
            mesh('rim', line, [(i, k + i, k + i + 1, i + 1) for i in range(k - 1)], m, angle=60)
        mesh('slope', [(-W, front_edge, 0.0), (W, front_edge, 0.0), (W, front_edge - 1.5, -0.8), (-W, front_edge - 1.5, -0.8), (-W, -H - 2, -20.0), (W, -H - 2, -20.0)],
             [(3, 2, 1, 0), (4, 5, 2, 3)], m, angle=10)
    for side in (1, -1) if gold is None else ():
        edge_line = [(5.6, -4.0), (5.6, 2.2), (5.2, 3.0), (4.4, 3.4), (0.0, 3.4), (-3.0, 3.4)]
        v = [(x, side * (H - inset), z) for x in (-W - 2, W + 2) for inset, z in edge_line]
        k = len(edge_line)
        mesh('lip', v, [(i, i + 1, k + i + 1, k + i) for i in range(k - 1)], lip, angle=30)
    parts = [(model, x, y) for model, x, y, radius in sockets] + list(fixtures)
    parts += [(lambda t=t: screw(t), x, y) for t, (x, y) in zip((0.3, 1.1, 0.7, 1.4, 0.95, 0.2, 1.25, 0.55), screws)]
    for build, x, y in parts:
        before = set(bpy.data.objects)
        build()
        move(before, *at(x, y))
    # A lamp above the top left: its reflection in the satin is brightest there and fades across.
    s = bpy.context.scene
    d = bpy.data.lights.new('sheen', 'AREA')
    d.shape, d.size, d.size_y, d.energy = 'RECTANGLE', 700, 260, 2.6e6
    o = bpy.data.objects.new('sheen', d)
    s.collection.objects.link(o)
    o.location = (-430, 330, 620)
    o.rotation_euler = (Vector((-150, 40, 0)) - Vector(o.location)).to_track_quat('-Z', 'Y').to_euler()

def sds3_face():
    front(sds3_ink(), [(22 + 296 * i + 148, 570, 208, 10) for i in range(4)] + [(1342, 570, 198, 10), (1288, 272, 10, 188)], [(midi_socket, 1356, 88, 25)])

# The Mini Pops 7's front (MiniPopsEditor.cpp), measured on the owner's picture of the original: a moulded case in pale
# gold, green blocks, the collars its knobs stand in and the slots of its switches. Its lines and lettering are the plugin's.
# The RD-6 (Rd6Editor.cpp) has the same case in silver with black blocks and slide switches.
MP_X, MP_Y = (lambda x: 22 + x * 1456 / 2507), (lambda y: (y - 45) * 640 / 1320)
def step_box(paint, blocks, switches):
    ink = Ink(paint)
    def box(l, t, r, b, corner=5): return ink.box(MP_X(l), MP_Y(t), MP_X(r), MP_Y(b), corner)
    green = [box(41, 989, 278, 1268), box(2229, 989, 2467, 1268)]
    for top, edges in ((781, (1081, 1756)), (831, (743, 1081, 1419, 1756, 2094)), (881, (1306,)), (931, (856, 1306, 1756))):
        starts = [418] + [e + 8 for e in edges]
        green += [box(l, top, r, top + 41, 4) for l, r in zip(starts, list(edges) + [2219])]
    ink.print(green, blocks)
    small = [(MP_X(x), MP_Y(334)) for x in (156, 355, 555, 754, 954, 1153, 1951, 2152, 2350)]
    big = [(MP_X(x), MP_Y(618)) for x in (155, 755, 1154, 2350)]
    fixtures = [(collar(28.6, 33.8), x, y) for x, y in small] + [(collar(44.0, 51.0), x, y) for x, y in big]
    front(ink, switches + [(MP_X(350), MP_Y(878), 22, 62, True)], screws=(), metallic=0.30, rough=0.42, gold=MP_Y(1284), fixtures=fixtures, rails=False)
def minipops7_face(): step_box((0.800, 0.775, 0.625), (0.215, 0.375, 0.285), [(MP_X(x), MP_Y(618), 24, 58) for x in (429, 2078)])
def rd6_face(): step_box((0.720, 0.725, 0.695), (0.022, 0.022, 0.022), [(MP_X(x), MP_Y(618), 54, 22, True) for x in (428, 2078)])

# The two bass line machines' fronts (BassLineEditor.cpp), in the same case; measured on the owner's pictures at 1500 pixels
# wide, as BassLinePrint.h is. Black blocks behind the headings, the black keys, START / STOP and WRITE.
TD_X, TD_Y = (lambda x: 22 + x * 1456 / 1500), (lambda y: (y - 20) * 640 / 789.8)
def bass_line_face(paint, metallic, slots, small, big):
    ink = Ink(paint)
    def box(l, t, r, b, corner=4): return ink.box(TD_X(l), TD_Y(t), TD_X(r), TD_Y(b), corner)
    ink.print([box(20, 583, 166, 754), box(1334, 583, 1480, 754), box(175, 461, 342, 487), box(354, 461, 996, 487), box(1007, 461, 1326, 487)]
              + [box(x - 23, 470, x + 23, 606) for x in (430, 511, 675, 756, 838)], (0.022, 0.022, 0.022))
    fixtures = [(collar(28.6, 33.8, paint), TD_X(x), TD_Y(y)) for x, y in small] + [(collar(44.0, 51.0, paint), TD_X(x), TD_Y(363)) for x in big]
    front(ink, [(TD_X(x), TD_Y(363), w, h, True) for x, w, h in slots], screws=(), metallic=metallic, rough=0.42, gold=TD_Y(762), fixtures=fixtures, rails=False)
def td3_face(): bass_line_face((0.840, 0.845, 0.835), 0.20, [(257, 54, 22), (1243, 54, 22)], [(x, 193) for x in (93, 212, 332, 451, 571, 690, 1168, 1287, 1406)], (93, 452, 692, 1406))
def td3mo_face():
    knobs = [(x, 193) for x in (93, 212, 332, 451, 571, 690, 929, 1048, 1168, 1287, 1406)] + [(929, 363), (1168, 363)]
    bass_line_face((0.780, 0.765, 0.730), 0.08, [(320, 22, 54)], knobs, (181, 494, 692, 1320))

# The LmDrum's front (LmDrumEditor.cpp), measured on the owner's picture of the original: charcoal paint and a slot for each
# slider. Its lines and lettering are the plugin's (LmDrumPrint.h has the same LM_X and LM_Y).
LM_X, LM_Y = (lambda x: 22 + (x - 37) * 1456 / 1926), (lambda y: (y - 62) * 0.635)
def lmdrum_face():
    sliders = [LM_X(1075 + 55.67 * i) for i in range(16)]
    front(Ink((0.034, 0.034, 0.035)), [(x, LM_Y(y), 9, h) for x in sliders for y, h in ((565, 75), (891, 140))], screws=(), rough=0.5, rails=False)

# The BMX's front (BmxEditor.cpp), measured the same way (BmxPrint.h): charcoal paint and a slot for each of eight sliders.
def bmx_face():
    front(Ink((0.034, 0.034, 0.035)), [(LM_X(127 + 116.7 * i), LM_Y(370), 10, 105) for i in range(8)], screws=(), rough=0.5, rails=False)

# The RD-78's front (Rd78Editor.cpp), measured the same way (Rd78Print.h): a moulded charcoal case and the slots of its slide
# switches: four for the instruments, two for the fades, one for the variations and one for the scale.
RD_X, RD_Y = (lambda x: 22 + (x - 3) * 1456 / 1994), (lambda y: (y - 38) * 640 / 1052)
def rd78_face():
    slots = [(RD_X(816), RD_Y(y), 54, 22, True) for y in (368, 435, 502, 569)] + [(RD_X(124), RD_Y(774), 54, 22, True)]
    slots += [(RD_X(x), RD_Y(469), 22, 52, True) for x in (1398, 1494)] + [(RD_X(280), RD_Y(677), 22, 62, True)]
    front(Ink((0.036, 0.038, 0.041)), slots, screws=(), rough=0.5, gold=RD_Y(1020), rails=False)

# The RD-8's front (Rd8Editor.cpp), measured the same way (Rd8Print.h): a black case between two black ends, grey blocks under
# the keys, and the slots of five slide switches.
R8_X, R8_Y = (lambda x: 22 + (x - 40) * 1456 / 1920), (lambda y: (y - 50) * 640 / 990)
def rd8_face():
    ink = Ink((0.022, 0.023, 0.025))
    def box(l, t, r, b, corner=4): return ink.box(R8_X(l), R8_Y(t), R8_X(r), R8_Y(b), corner)
    ink.print([box(0, 0, 66, 1100, 0), box(1933, 0, 2000, 1100, 0)], (0.010, 0.010, 0.011))
    ink.print([box(113, 718, 782, 832), box(113, 790, 452, 1000), box(430, 962, 1431, 1000), box(794, 718, 1173, 832), box(1184, 718, 1753, 832),
               box(1442, 962, 1886, 1000), box(1764, 836, 1886, 1000)], (0.430, 0.450, 0.540))
    ink.print([box(452, 834, 1764, 960)], (0.012, 0.012, 0.013))
    front(ink, [(R8_X(529 + 118 * i), R8_Y(581), 22, 40, True) for i in range(3, 8)], screws=(), rough=0.5, gold=R8_Y(1022), rails=False)

# The RD-9's front (Rd9Editor.cpp), measured the same way (Rd9Print.h): a cream case between two green ends, and dark blocks
# under the keys.
R9_X, R9_Y = (lambda x: 22 + (x - 40) * 1456 / 1920), (lambda y: (y - 45) * 640 / 1035)
def rd9_face():
    ink = Ink((0.800, 0.780, 0.728))
    def box(l, t, r, b, corner=4): return ink.box(R9_X(l), R9_Y(t), R9_X(r), R9_Y(b), corner)
    ink.print([box(0, 0, 52, 1200, 0), box(1948, 0, 2000, 1200, 0)], (0.420, 0.460, 0.365))
    dark = [box(82, 733, 776, 852), box(82, 840, 432, 1026), box(786, 733, 1180, 852), box(1190, 733, 1780, 852), box(1791, 852, 1918, 1026)]
    ink.print(dark + [box(l, 984, r, 1026) for l, r in ((420, 766), (777, 1106), (1117, 1447), (1457, 1918))], (0.215, 0.222, 0.245))
    front(ink, screws=(), rough=0.28, gold=R9_Y(1046), rails=False, leather=True)
    for o in bpy.data.objects:  # a pale case: no ink is light enough by itself
        if o.type == 'LIGHT': o.data.energy *= 1.5

R10_X, R10_Y = (lambda x: 22 + x * 1456 / 2000), (lambda y: (y + 45) * 640 / 1030)
def rs9_face():
    ink = Ink((0.800, 0.800, 0.806))
    def box(l, t, r, b, corner=7): return ink.box(R10_X(l), R10_Y(t), R10_X(r), R10_Y(b), corner)
    ink.print([box(45, 326, 184, 618), box(200, 326, 1014, 618), box(45, 634, 516, 784), box(534, 634, 1225, 784), box(45, 800, 516, 900), box(534, 800, 1225, 900)], (0.125, 0.140, 0.158))
    ink.print([box(864, 329, 1012, 615, 6), box(536, 803, 880, 897, 6)], (0.800, 0.800, 0.806))
    front(ink, screws=(), rough=0.36)
    for o in bpy.data.objects:  # a pale panel, as the RD-9's
        if o.type == 'LIGHT': o.data.energy *= 1.35

# The MonoPoly's front (MonoPolyEditor.cpp): blue leather-grained plates between grooves, on black.
MO_X, MO_Y = (lambda x: 22 + (x - 62) * 1456 / 1876), (lambda y: (y - 20) * 1.16)
def monopoly_face():
    ink = Ink((0.022, 0.026, 0.034))
    def box(l, t, r, b, corner=2.5): return ink.box(MO_X(l), MO_Y(t), MO_X(r), MO_Y(b), corner)
    top, second, third, fourth = (42, 165), (168, 288), (291, 411), (414, 532)
    plates = [(81, *top, 882), (888, *top, 998), (1003, *top, 1113), (1119, *top, 1460), (1466, *top, 1919),
              (81, *second, 303), (425, *second, 535), (540, *second, 767), (771, *second, 882), (888, *second, 998), (1003, *second, 1460), (1466, *second, 1919),
              (309, 168, 411, 420), (425, *third, 882), (888, *third, 998), (1003, *third, 1460), (1466, *third, 1919),
              (81, 291, 532, 303), (309, *fourth, 535), (541, *fourth, 650), (656, *fourth, 998), (1003, *fourth, 1460), (1466, *fourth, 1576),
              (1581, *fourth, 1692), (1697, *fourth, 1808), (1813, *fourth, 1919)]
    ink.print([box(l, t, r, b) for l, t, b, r in plates], (0.038, 0.215, 0.410))
    ink.print([box(190.5, 291, 193, 494, 0.5)], (0.022, 0.026, 0.034))
    front(ink, screws=(), rough=0.45, leather=True)

# The Grind's front (GrindEditor.cpp): a black plate with orange bands, let into a grey case.
GR_X, GR_Y = (lambda x: 22 + (x - 50) * 1456 / 1900), (lambda y: (y - 66) * 640 / 944)
def grind_face():
    ink = Ink((0.125, 0.126, 0.130))
    def box(l, t, r, b, corner=2.0): return ink.box(GR_X(l), GR_Y(t), GR_X(r), GR_Y(b), corner)
    ink.print([box(68, 263, 1933, 975, 5)], (0.012, 0.012, 0.013))
    ink.print([box(l, t, r, t + 24) for l, t, r in ((76, 271, 997), (1003, 271, 1693), (1696, 271, 1925), (76, 535, 765), (768, 535, 997),
                                                    (1003, 535, 1463), (1466, 535, 1925), (76, 725, 1925))], (1.0, 0.27, 0.075))
    front(ink, screws=(), rough=0.42)

# The Volca Sample's front (VolcaSampleEditor.cpp): white plates in a grey moulded frame, grey fields under the knobs and the buttons.
VS_X, VS_Y = (lambda x: 22 + x * 1456 / 1600), (lambda y: (y - 122) * 640 / 955)
def scaled(model, k):
    def build():
        before = set(bpy.data.objects)
        model()
        for o in set(bpy.data.objects) - before: o.scale = (k, k, k)
    return build
def power_socket():  # radius 28: a deep black tube with a pin in it
    lathe('ring', [(28.0, 0.0), (28.0, 7.0), (27.2, 8.6), (25.6, 9.0), (18.0, 9.0), (16.6, 8.0), (16.2, 2.0), (16.2, 0.3)], black_plastic(0.36), 192, None, 50)
    lathe('back', [(16.4, 0.4), (0.01, 0.4)], dark_hole(), 96)
    lathe('pin', [(3.4, 0.3), (3.4, 4.0), (2.6, 5.4), (0.01, 5.6)], chrome(0.2), 64, None, 50)
def power_button():  # radius 23: a flat white cap in a narrow gap
    lathe('gap', [(24.6, 0.35), (22.0, 0.35)], dark_hole(), 128)
    lathe('cap', [(22.4, -2.0), (22.4, 4.0), (21.6, 5.6), (19.6, 6.4), (0.01, 6.6)], material('cap', (0.62, 0.62, 0.61), 0.0, 0.34, 0.4), 192, None, 50)
def usb_socket():  # 50 x 20: the small kind, its lower corners cut off
    shape = lambda k: [(x * k, y * k) for x, y in ((-17, -9), (17, -9), (24, -2), (24, 9), (-24, 9), (-24, -2))]
    prism('shell', shape(1.0), 0.0, 1.8, chrome(0.25))
    prism('inside', [(x * 0.90, y * 0.76) for x, y in shape(1.0)], 1.0, 2.0, dark_hole())
    prism('tongue', [(-13, 1.0), (13, 1.0), (13, 4.4), (-13, 4.4)], 1.0, 2.6, black_plastic(0.4))
def bright_screw():
    before = set(bpy.data.objects)
    screw(0.5)
    for o in set(bpy.data.objects) - before:
        if o.name.startswith('head'): o.data.materials[0] = chrome(0.22)
# The front of the bass line machine of 1981 (Tb303Editor.cpp), measured on a photograph of one, 1656 pixels wide, its case
# from 20 to 800 down; above it a strip of the case's back with its sockets and its waveform switch, where the front's own
# arrows point. Silver paint on plastic, and forty years of hands on it: wear() below.
TB_X, TB_Y = (lambda x: 22 + (x - 15) * 1456 / 1625), (lambda y: 66 + (y - 20) * 574 / 780)
TB_BACK = 31
def wear(ink, bare, seed=303):  # rubbed paint, chips, scratches and dirt, over whatever is printed so far
    np, X, Y = ink.np, ink.X, ink.Y
    rng = np.random.RandomState(seed)
    def cloud(size):  # soft noise from 0 to 1, its lumps so many panel pixels across
        gh, gw = int(FACE_H / size) + 3, int(FACE_W / size) + 3
        grid = rng.rand(gh, gw).astype(np.float32)
        fx, fy = (X - 22) / size, Y / size
        x0, y0 = fx.astype(int), fy.astype(int)
        u, v = fx - x0, fy - y0
        u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
        return (grid[y0, x0] * (1 - u) + grid[y0, x0 + 1] * u) * (1 - v) + (grid[y0 + 1, x0] * (1 - u) + grid[y0 + 1, x0 + 1] * u) * v
    rough = 0.5 * cloud(9) + 0.3 * cloud(3.2) + 0.2 * cloud(1.6)
    def blend(amount, colour):
        ink.colour += (np.array(colour, np.float32) - ink.colour) * np.clip(amount, 0, 1)[..., None]
    def near(shape, reach): return np.clip(1 - np.maximum(shape, 0) / reach, 0, 1)
    # The silver has yellowed unevenly, and dirt has settled in the corners and along the steps.
    blend(0.15 * cloud(140) + 0.06 * cloud(30), (0.54, 0.50, 0.40))
    grime = np.maximum.reduce([near(np.abs(Y - TB_Y(y)), 7) for y in (165, 405, 757)] + [near(np.abs(ink.box(TB_X(37), TB_Y(418), TB_X(1615), TB_Y(742), 3)), 8)])
    blend(0.50 * grime * (0.35 + 0.65 * cloud(22)), (0.10, 0.085, 0.06))
    # Where fingers and the case's own edges have rubbed the paint through to the plastic: the thresholds make ragged edges.
    def rubbed(where, most): blend(np.clip((where * (0.55 + 0.9 * rough) - most) * 9, 0, 1) * 0.92, bare)
    edge = np.maximum(near(np.abs(Y - (FACE_H - 34)), 9), np.maximum(near(np.abs(X - 22), 6), near(np.abs(X - 1478), 6)))
    rubbed(edge * cloud(60), 0.52)
    for x, y, r in ((124, 621, 70), (1526, 621, 68), (28, 780, 62), (1630, 40, 40), (1628, 770, 52), (1000, 766, 30), (252, 621, 38)):
        rubbed(near(np.hypot(X - TB_X(x), Y - TB_Y(y)), r) ** 0.8, 0.56)
    # Chips: small and angular, darkest in the middle.
    for x, y, r in [(rng.uniform(30, 1470), FACE_H - 34 + rng.uniform(-5, 6), rng.uniform(1.2, 4.5)) for _ in range(20)] + [(rng.uniform(30, 1470), rng.uniform(70, 630), rng.uniform(0.7, 2.0)) for _ in range(38)]:
        d = np.hypot((X - x) * rng.uniform(0.6, 1.4), (Y - y) * rng.uniform(0.6, 1.4)) + 2.2 * r * (rough - 0.5)
        hit = np.clip((r - d) * 2.2, 0, 1)
        blend(hit * 0.9, bare)
        ink.height *= 1 - 0.8 * hit[..., None]
    # Scratches: long faint ones and a few that went deep.
    for i in range(95):
        deep = i < 11
        x, y, a = rng.uniform(30, 1470), rng.uniform(72, 632), rng.normal(0.25, 0.9)
        half, bow = rng.uniform(16, 90) if deep else rng.uniform(6, 60), rng.uniform(-0.0018, 0.0018)
        along, across = (X - x) * math.cos(a) + (Y - y) * math.sin(a), -(X - x) * math.sin(a) + (Y - y) * math.cos(a)
        off = np.abs(across - bow * along * along)
        line = np.clip(((0.75 if deep else 0.42) - off) * 2.6, 0, 1) * np.clip((half - np.abs(along)) / 8, 0, 1) * (0.4 + 0.6 * (rough > 0.44))
        blend(line * (0.85 if deep else 0.42), bare if deep else ((0.95, 0.93, 0.87) if i % 3 else (0.16, 0.14, 0.11)))
def tb303_face():
    paint = (0.875, 0.875, 0.865)
    ink = Ink(paint)
    def box(l, t, r, b, *corner): return ink.box(TB_X(l), TB_Y(t), TB_X(r), TB_Y(b), *corner)
    black, light = (0.020, 0.019, 0.018), (0.930, 0.920, 0.890)
    ink.print([ink.box(0, -10, 1500, 62, 0)], (0.50, 0.49, 0.465))          # the back, in shadow
    ink.print([ink.box(0, 61, 1500, 66, 0)], (0.05, 0.047, 0.042))
    for y in (165, 405): ink.print([ink.box(0, TB_Y(y) - 1.0, 1500, TB_Y(y) + 1.0, 0)], (0.17, 0.165, 0.15))
    ink.print([box(37, 418, 1615, 742, 3)], black)                          # the sunken plate the keys stand in
    ink.print([box(40.5, 422, 1611.5, 738, 2)], light)
    ink.print([box(207, 428, 365, 546, 0), box(365, 428, 1101, 450, 0), box(1087, 440, 1101, 546, 0), box(1101, 514, 1262, 546, 0), box(1265, 514, 1442, 546, 0)], black)
    ink.print([box(300, 622, 365, 705, 0, 0, 0, 10), box(364, 640, 1087, 705, 0, 0, 10, 0)], black)       # the block the pattern numbers stand on
    ink.print([box(1264, 667, 1442, 705, 0, 0, 0, 10)], black)
    whites = [414, 502, 590, 680, 769, 858, 947, 1036]
    edges = [367, 458, 546, 636, 725, 814, 903, 992, 1086]
    for l, r in zip(edges, edges[1:]): ink.print([box(l + 1, 450, r - 1, 666, 0, 0, 8, 8)], light)
    ink.print([box(x - 26, 449, x + 26, 578, 0, 0, 7, 7) for x in (458, 547, 725, 814, 903)], black)
    wear(ink, (0.150, 0.142, 0.130))
    # The gaps the keys move in.
    def well(x, y, w, h): return ink.box(TB_X(x) - w / 2, TB_Y(y) - h / 2, TB_X(x) + w / 2, TB_Y(y) + h / 2, 3)
    wells = [well(x, 621, 34, 57) for x in [252] + whites + [1131, 1219, 1309, 1398]] + [well(x, 517, 30, 53) for x in (458, 547, 725, 814, 903)]
    wells += [well(x, y, 65, 35) for x, y in ((124, 512), (286, 512), (1392, 491), (1526, 512))] + [well(x, 621, 90, 57) for x in (124, 1526)]
    ink.print(wells, (0.006, 0.006, 0.006))
    fixtures = [(collar(28.6, 33.4, paint), TB_X(x), TB_Y(103)) for x in (495, 617, 738, 859, 980, 1102)]
    fixtures += [(collar(44.0, 50.0, paint), TB_X(x), TB_Y(298)) for x in (250, 494, 738, 1436)]
    fixtures += [(scaled(round_jack, 1.25), TB_X(x), TB_BACK) for x in (90, 1358, 1452)]
    fixtures += [(scaled(round_jack, 0.85), TB_X(x), TB_BACK) for x in (1203, 1275)] + [(scaled(power_socket, 0.60), TB_X(1546), TB_BACK)]
    front(ink, [(TB_X(202), TB_BACK, 54, 22, True)], [(midi_socket, TB_X(335), TB_BACK, 25)], screws=(), metallic=0.30, rough=0.40, gold=FACE_H - 34, fixtures=fixtures, rails=False)

# The MC-202: a strip of its back above its front, whose places are in the pixels of the straightened photograph, 1500 by 900.
MC_X, MC_Y = (lambda x: 22 + x * 1456 / 1500), (lambda y: 46 + y * 0.66)
def mc202_face():
    grey = (0.400, 0.405, 0.415)
    ink = Ink(grey)
    def box(l, t, r, b, *corner): return ink.box(MC_X(l), MC_Y(t), MC_X(r), MC_Y(b), *corner)
    def shaped(x, y, w, h, corner=2.5): return ink.box(MC_X(x) - w / 2, MC_Y(y) - h / 2, MC_X(x) + w / 2, MC_Y(y) + h / 2, corner)
    ink.print([ink.box(0, -10, 1500, 43, 0)], (0.235, 0.238, 0.246))      # the back, in shadow
    ink.print([ink.box(0, 42.6, 1500, 46, 0)], (0.012, 0.012, 0.013))
    def groove(l, t, r, b):  # a step in the moulding: dark, with the light on its far edge
        across = r - l > b - t
        ink.print([box(l, t, r, b, 0)], (0.110, 0.112, 0.116))
        ink.print([ink.box(MC_X(l), MC_Y(b), MC_X(r), MC_Y(b) + 1, 0) if across else ink.box(MC_X(r), MC_Y(t), MC_X(r) + 1, MC_Y(b), 0)], (0.600, 0.605, 0.615))
    for l, t, r, b in ((-20, 74, 1520, 76.5), (-20, 381, 1520, 384), (696, 384, 698, 680), (1021, 384, 1023, 680), (124, 680, 1282, 683), (124, 683, 126.5, 900), (1280, 683, 1282.5, 900)): groove(l, t, r, b)
    # Every slider stands in a trough.
    sliders = (62, 126, 219, 351, 514, 578, 640, 804, 867, 931, 994, 1057, 1230, 1293, 1357, 1420)
    ink.print([shaped(x, 253, 37, 127) for x in sliders], (0.100, 0.102, 0.106))
    ink.print([ink.box(MC_X(x) - 17, MC_Y(253) - 61, MC_X(x) + 18.5, MC_Y(253) + 63.5, 2) for x in sliders], (0.300, 0.304, 0.313))
    # The keyboard, printed on the tray, and the gaps its keys move in.
    edges = [134 + 59.6 * i for i in range(20)]
    white = (0.800, 0.800, 0.790)
    ink.print([box(l + 1, 716, r - 1, 852, 0) for l, r in zip(edges, edges[1:])], white)
    blacks = (195, 258, 319, 432, 495, 610, 673, 733, 846, 910, 1023, 1086, 1146)
    ink.print([box(x - 23, 714, x + 23, 774, 0) for x in blacks], grey)
    dark = (0.006, 0.006, 0.006)
    ink.print([shaped(x, 743, 31, 31) for x in blacks] + [shaped((l + r) / 2, 818, 31, 31) for l, r in zip(edges, edges[1:])], dark)
    small = [(x, 623) for x in (181, 262, 345, 456, 565, 646, 1073, 1182, 1265, 1347, 1429)]
    big = [(62, 623), (62, 716), (62, 817), (1340, 716), (1432, 716), (1342, 818), (1435, 818)]
    ink.print([shaped(x, y, 51, 31) for x, y in small] + [shaped(x, y, 61.5, 37) for x, y in big], dark)
    ink.print([ink.box(MC_X(750) - 5, MC_Y(625) - 27, MC_X(968) + 5, MC_Y(625) + 27, 3)], (0.170, 0.173, 0.180))  # the sunken edge of the display
    slots = [(MC_X(x), MC_Y(253), 11, 108, True) for x in sliders]
    slots += [(MC_X(x), MC_Y(253), 23, h, True) for x, h in ((278, 64), (409, 52), (697, 52), (1143, 42))]
    fixtures = [(scaled(round_jack, 0.86), MC_X(x), 20) for x in (198, 335, 471, 584, 826, 880, 948, 1003, 1070, 1125, 1193, 1247)]
    fixtures += [(scaled(round_jack, 1.0), MC_X(x), 20) for x in (1334, 1425)] + [(scaled(power_socket, 0.55), MC_X(62), 20)]
    front(ink, slots, screws=(), rough=0.50, gold=FACE_H - 8, fixtures=fixtures, rails=False, shine=0.30)

# The Drumtraks' front (DrumtraksPrint.cpp): finely pebbled black, every group in a white frame, two that touch sharing a side.
DT_X, DT_Y = (lambda x: 22 + (x - 160) * 1456 / 1325), (lambda y: (y - 285) * 1.04)
def drumtraks_face():
    ink = Ink((0.0155, 0.0155, 0.0160))
    top, bottom, thick = (327, 598), (653, 876), 2.5
    groups = [(286, 327, 424, 463), (286, 463, 424, 598)] + [(l, *top[:1], r, top[1]) for l, r in ((435, 722), (722, 912), (912, 1206), (1218, 1376))]
    groups += [(l, bottom[0], r, bottom[1]) for l, r in ((264, 462), (508, 577), (577, 708), (708, 840), (840, 973), (973, 1108), (1108, 1380))]
    half = thick / 2
    ink.print([ink.outline(DT_X(l) - half, DT_Y(t) - half, DT_X(r) + half, DT_Y(b) + half, 12, thick) for l, t, r, b in groups], (1.0, 0.995, 0.970))
    front(ink, screws=(), rough=0.50, leather=0.95)

# The SP-12's front (Sp12Print.cpp, in the panel's own pixels): a pale plate in a dark case, dark blue groups edged in white,
# each with a grey heading strip and two lines under it.
def sp12_face():
    ink = Ink((0.800, 0.825, 0.880))
    box = lambda l, t, r, b, *q: ink.box(22 + l, t, 22 + r, b, *q)
    groups = [(13, 46, 289, 246), (304, 46, 603, 246), (618, 46, 748, 246), (763, 46, 1058, 246), (1073, 46, 1443, 500), (13, 256, 1058, 361), (13, 371, 1058, 626)]
    more = [(1040, 510, 1443, 626)]  # PERFORMANCE goes on under MASTER CONTROL
    ink.print([box(0, 0, 1456, 5, 0), box(0, 635, 1456, 640, 0)], (0.030, 0.034, 0.040))
    ink.print([box(l - 4, t - 4, r + 4, b + 4, 11) for l, t, r, b in groups + more], (0.90, 0.90, 0.87))
    ink.print([box(l, t, r, b, 8) for l, t, r, b in groups + more], (0.022, 0.060, 0.235))
    ink.print([box(l, t, r, t + 26, 8, 8, 0, 0) for l, t, r, b in groups], (0.560, 0.585, 0.630))
    ink.print([box(l, t + 21, r, t + 22.6, 0) for l, t, r, b in groups], (0.520, 0.010, 0.016))
    ink.print([box(l, t + 24, r, t + 25.6, 0) for l, t, r, b in groups], (0.022, 0.050, 0.240))
    ink.print([box(314, 407.3 + 10.2 * i, 1010, 408.7 + 10.2 * i, 0) for i in range(10)], (0.80, 0.80, 0.78))
    slots = [(22 + 344 + 91 * i, 454, 7, 110) for i in range(8)]
    front(ink, slots, screws=(), rough=0.44, shine=0.32)

def volcasample_face():
    ink = Ink((0.520, 0.500, 0.470))
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VS_Y(t), VS_X(r), VS_Y(b), corner)
    white, grey, shade = (0.800, 0.800, 0.800), (0.560, 0.563, 0.560), (0.690, 0.693, 0.693)
    ink.print([box(17, 137, 1583, 1059, 7)], (0.010, 0.010, 0.010))
    ink.print([box(20, 140, 1580, 1055, 6)], white)
    ink.print([box(390, 345, 955, 738, 1), box(972, 464, 1542, 738, 1)], grey)
    ink.print([box(20, 343, 1580, 345.5, 0), box(20, 749, 1580, 751.5, 0)], (0.520, 0.520, 0.515))
    ink.print([box(61, 773, 1537, 980, 6)], shade)
    ink.print([box(120 + 90.5 * i - 35, 789, 120 + 90.5 * i + 35, 906, 3) for i in range(16)], (0.500, 0.503, 0.503))  # the touch pads
    ink.print([box(79, 588, 343, 720, 4)], (0.500, 0.480, 0.480))  # the display's surround
    screws = [(bright_screw, VS_X(x), VS_Y(y)) for x, y in ((51, 180), (1547, 180), (51, 722), (1558, 722))]
    front(ink, screws=(), rough=0.40, sockets=[(scaled(midi_socket, 1.6), VS_X(1088), VS_Y(258), 40.0)],
          fixtures=screws + [(power_socket, VS_X(247), VS_Y(230)), (power_button, VS_X(124), VS_Y(227)), (usb_socket, VS_X(935), VS_Y(237))])
    for o in bpy.data.objects:  # a pale panel, as the RD-9's
        if o.type == 'LIGHT': o.data.energy *= 1.3

# The Volca Beats' front (VolcaBeatsEditor.cpp): a satin black plate in a dark case, gold keys in a sunken field with a sloping surround.
VB_Y = lambda y: y * 640 / 956
def volcabeats_face():
    ink = Ink((0.012, 0.012, 0.013))
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VB_Y(t), VS_X(r), VB_Y(b), corner)
    def disc(x, y, radius): return ink.box(VS_X(x) - radius, VB_Y(y) - radius, VS_X(x) + radius, VB_Y(y) + radius, radius)
    ink.print([box(14, 14, 1586, 942, 7)], (0.030, 0.030, 0.031))
    ink.print([box(18, 18, 1582, 938, 6)], (0.0115, 0.0115, 0.0125))
    # The surround of the keys: lit from above on its lower slope, dark at the sides
    ink.print([box(24, 634, 1576, 934, 5)], (0.130, 0.130, 0.138))
    ink.print([box(24, 634, 1576, 637, 0)], (0.260, 0.260, 0.268))
    ink.print([box(64, 646, 1536, 849, 4)], (0.012, 0.012, 0.012))
    ink.print([box(122 + 90.33 * i - 35, 669, 122 + 90.33 * i + 35, 804, 3) for i in range(16)], (0.520, 0.400, 0.235))
    ink.print([box(80, 468, 344, 597, 4)], (0.004, 0.004, 0.004))  # the display's window
    ink.print([disc(117, 382, 48), disc(307, 382, 48)], (0.560, 0.560, 0.560))
    screws = [(bright_screw, VS_X(x), VB_Y(y)) for x, y in ((51, 59), (1547, 59), (51, 604), (1547, 604))]
    front(ink, screws=(), rough=0.40, sockets=[(scaled(midi_socket, 1.6), VS_X(1088), VB_Y(143), 40.0)],
          fixtures=screws + [(power_socket, VS_X(247), VB_Y(108)), (dark_power_button, VS_X(126), VB_Y(105))])
# The Volca Bass's front (VolcaBassEditor.cpp): brushed silver in a black case, black and gold keys in a sunken field with a sloping surround.
VT_Y = lambda y: y * 640 / 952
def volcabass_face():
    ink = Ink((0.018, 0.018, 0.018))
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VT_Y(t), VS_X(r), VT_Y(b), corner)
    ink.print([box(20, 22, 1580, 626, 4)], (0.640, 0.645, 0.655))
    ink.print([box(24, 634, 1576, 934, 5)], (0.060, 0.060, 0.063))
    ink.print([box(24, 634, 1576, 637, 0)], (0.200, 0.200, 0.206))
    ink.print([box(64, 646, 1536, 849, 4)], (0.010, 0.010, 0.010))
    X = lambda i: 122 + 90.4 * i
    ink.print([box(X(i) - 35, 669, X(i) + 35, 804, 3) for i in range(16)], (0.520, 0.400, 0.235))
    ink.print([box(X(i) - 32.5, 671.5, X(i) + 32.5, 801.5, 2) for i in range(16) if i not in (1, 4, 6, 9, 11, 13)], (0.008, 0.008, 0.008))
    ink.print([box(80, 466, 344, 597, 4)], (0.004, 0.004, 0.004))  # the display's window
    screws = [(bright_screw, VS_X(x), VT_Y(y)) for x, y in ((53, 61), (1543, 60), (52, 601), (1548, 601))]
    front(ink, screws=(), rough=0.38, metallic=0.15, sockets=[(scaled(midi_socket, 1.6), VS_X(1089), VT_Y(143), 40.0)],
          fixtures=screws + [(power_socket, VS_X(248), VT_Y(110)), (dark_power_button, VS_X(127), VT_Y(107))])
    for o in bpy.data.objects:  # a pale panel, as the RD-9's
        if o.type == 'LIGHT': o.data.energy *= 1.3
# The Volca Nubass's front (VolcaNubassEditor.cpp): blue running out into black through a grid of dots, grey and white keys in a glossy tray.
VU_Y = lambda y: y * 640 / 957
def volcanubass_face():
    ink = Ink((0.012, 0.012, 0.013))
    np = ink.np
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VU_Y(t), VS_X(r), VU_Y(b), corner)
    ink.print([box(20, 22, 1580, 632, 4)], (0.034, 0.037, 0.044))
    # The blue, in dots that shrink towards the right: turned a little, as a printer's screen is
    share = np.clip((VS_X(1010) - ink.X) / (VS_X(1010) - VS_X(330)), 0, 1)
    pitch = 2.6
    u, v = (ink.X + ink.Y) / pitch / 1.4142, (ink.X - ink.Y) / pitch / 1.4142
    wave = 0.5 + 0.25 * (np.cos(2 * PI * u) + np.cos(2 * PI * v))
    dots = np.clip((share * 1.25 - 0.12 - (1 - wave)) * 5 + 0.5, 0, 1) * np.clip(share * 6, 0, 1)
    inside = np.clip(0.5 - box(20, 22, 1580, 632, 4) * 2, 0, 1)
    ink.colour += (np.array((0.034, 0.215, 0.600), np.float32) - ink.colour) * (dots * inside)[..., None]
    ink.print([box(437, 22, 814, 60, 0), box(440, 30, 811, 190, 40)], (0.012, 0.012, 0.014))  # the tube's bezel
    ink.print([box(24, 638, 1576, 938, 5)], (0.120, 0.122, 0.128))
    ink.print([box(24, 638, 1576, 641, 0)], (0.300, 0.300, 0.310))
    ink.print([box(60, 652, 1540, 850, 4)], (0.008, 0.008, 0.009))
    X = lambda i: 120 + 90.7 * i
    white = (1, 4, 6, 9, 11, 13)
    ink.print([box(X(i) - 41, 664, X(i) + 41, 790, 4) for i in range(16) if i not in white], (0.400, 0.406, 0.420))
    ink.print([box(X(i) - 41, 664, X(i) + 41, 790, 4) for i in white], (0.840, 0.845, 0.855))
    ink.print([box(80, 468, 344, 599, 4)], (0.004, 0.004, 0.004))  # the display's window
    front(ink, screws=[(VS_X(x), VU_Y(y)) for x, y in ((53, 59), (1550, 60), (52, 604), (1550, 604))], rough=0.36,
          sockets=[(scaled(midi_socket, 1.6), VS_X(1076), VU_Y(143), 40.0)],
          fixtures=[(power_socket, VS_X(248), VU_Y(110)), (dark_power_button, VS_X(127), VU_Y(106))])
# The Volca Keys' front (VolcaKeysEditor.cpp): brushed champagne, and a keyboard of two octaves in gold on black glass.
VK_Y = lambda y: y * 640 / 953
def volcakeys_face():
    ink = Ink((0.014, 0.013, 0.013))
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VK_Y(t), VS_X(r), VK_Y(b), corner)
    ink.print([box(20, 20, 1580, 524, 4)], (0.690, 0.585, 0.495))
    ink.print([box(24, 536, 1576, 934, 5)], (0.075, 0.070, 0.074))
    ink.print([box(24, 536, 1576, 539, 0)], (0.230, 0.220, 0.220))
    ink.print([box(64, 548, 1536, 848, 4)], (0.010, 0.010, 0.011))
    X = lambda i: 123 + 90.4 * i
    gold = (0.520, 0.390, 0.215)
    ink.print([box(X(i) - 36, 688, X(i) + 36, 816, 3) for i in range(16)], gold)
    sharps = [X(i + 0.5) for i in (0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14)]
    ink.print([box(x - 35, 562, x + 35, 676, 3) for x in sharps], gold)
    ink.print([box(x - 32.5, 564.5, x + 32.5, 673.5, 2) for x in sharps], (0.007, 0.007, 0.008))
    screws = [(bright_screw, VS_X(x), VK_Y(y)) for x, y in ((54, 57), (1546, 57), (53, 497), (1547, 496))]
    front(ink, screws=(), rough=0.36, metallic=0.15, sockets=[(scaled(midi_socket, 1.6), VS_X(1089), VK_Y(141), 40.0)],
          fixtures=screws + [(power_socket, VS_X(247), VK_Y(106)), (dark_power_button, VS_X(127), VK_Y(102))])
    for o in bpy.data.objects:  # a pale panel, as the RD-9's
        if o.type == 'LIGHT': o.data.energy *= 1.3
# The Volca FM's front (VolcaFmPrint.cpp): a satin dark brown plate, two sliders in a black pit, champagne keys on black.
def volcafm_face():
    ink = Ink((0.012, 0.011, 0.012))
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VK_Y(t), VS_X(r), VK_Y(b), corner)
    ink.print([box(20, 20, 1580, 526, 4)], (0.130, 0.066, 0.054))
    ink.print([box(24, 538, 1576, 934, 5)], (0.012, 0.011, 0.012))
    ink.print([box(24, 538, 1576, 541, 0)], (0.090, 0.080, 0.080))
    ink.print([box(80, 552, 1522, 846, 4)], (0.0065, 0.0060, 0.0065))
    X = lambda i: 121 + 90.6 * i
    gold = (0.930, 0.810, 0.635)
    ink.print([box(X(i) - 35, 691, X(i) + 35, 819, 3) for i in range(16)], gold)
    sharps = [X(i + 0.5) for i in (0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14)]
    ink.print([box(x - 35, 564, x + 35, 678, 3) for x in sharps], gold)
    ink.print([box(x - 32.5, 566.5, x + 32.5, 675.5, 2) for x in sharps], (0.0050, 0.0050, 0.0058))
    screws = [(socket_screw, VS_X(x), VK_Y(y)) for x, y in ((52, 57), (1548, 57), (52, 497), (1548, 497))]
    front(ink, screws=(), rough=0.44, metallic=0.05, fixtures=screws + [(round_jack, VS_X(1036), VK_Y(105)), (round_jack, VS_X(1137), VK_Y(105)),
          (power_socket, VS_X(247), VK_Y(109)), (dark_power_button, VS_X(126), VK_Y(104))])
# The Volca Kick's front (VolcaKickEditor.cpp): black gloss, white and black keys under dark glass, and a grey slope below them.
def volcakick_face():
    ink = Ink((0.012, 0.012, 0.013))
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VU_Y(t), VS_X(r), VU_Y(b), corner)
    ink.print([box(20, 20, 1580, 628, 4)], (0.0125, 0.0125, 0.0135))
    ink.print([box(24, 636, 1576, 940, 5)], (0.105, 0.107, 0.111))
    ink.print([box(24, 636, 1576, 639, 0)], (0.300, 0.300, 0.310))
    ink.print([box(64, 648, 1536, 851, 4)], (0.006, 0.006, 0.007))
    X = lambda i: 121 + 90.6 * i
    black = (1, 4, 6, 9, 11, 13)
    white = (0.900, 0.910, 0.920)
    ink.print([box(X(i) - 37, 669, X(i) + 37, 786, 4) for i in range(16)], white)
    ink.print([box(X(i) - 34.5, 672.5, X(i) + 34.5, 782.5, 3) for i in black], (0.007, 0.007, 0.008))
    ink.print([box(79, 467, 349, 602, 4)], (0.004, 0.004, 0.004))  # the display's window
    front(ink, screws=[(VS_X(x), VU_Y(y)) for x, y in ((55, 59), (1546, 61), (55, 605), (1546, 604))], rough=0.34,
          sockets=[(scaled(midi_socket, 1.6), VS_X(1090), VU_Y(143), 40.0)],
          fixtures=[(power_socket, VS_X(248), VU_Y(110)), (dark_power_button, VS_X(127), VU_Y(106))])
# The Volca Drum's front (VolcaDrumPrint.cpp): satin black on the left and brushed gold on the right, meeting in a bent line, a moulded
# grey frame round the display, fine rings about the wave guide's knobs, and grey and black keys on cream.
VR_Y = lambda y: y * 640 / 953
def volcadrum_face():
    ink = Ink((0.012, 0.012, 0.012))
    np = ink.np
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VR_Y(t), VS_X(r), VR_Y(b), corner)
    def poly(*points): return ink.poly([(VS_X(x), VR_Y(y)) for x, y in points])
    ink.print([box(20, 18, 1580, 627, 4)], (0.0115, 0.0112, 0.0110))
    gold = np.minimum(np.minimum(box(803, 18, 1580, 627, 4), poly((764, 200), (806, 200), (806, 349), (802, 349))), poly((802, 348), (1300, 348), (1300, 627), (700, 627)))
    ink.print([gold], (0.700, 0.605, 0.465))
    # Its grain: long strokes across, each row of a slightly different shade
    rows = np.random.default_rng(7).normal(0.0, 1.0, (ink.X.shape[0], ink.X.shape[1] // 180 + 2)).astype(np.float32)
    at = ink.X[0] / (180.0 / FACE_INK)
    k = np.clip(at.astype(int), 0, rows.shape[1] - 2)
    streak = rows[:, k] + (rows[:, k + 1] - rows[:, k]) * (at - k)
    ink.colour *= 1.0 + (0.045 * streak * np.clip(0.5 - gold * FACE_INK, 0, 1))[..., None]
    middle = (VS_X(985), VR_Y(345))
    for i in range(6):
        turn = 0.5 + i * math.pi / 3
        r = np.abs(np.hypot(ink.X - middle[0] - 50 * math.cos(turn), ink.Y - middle[1] - 42 * math.sin(turn)) - (84 + 9 * (i % 3))) - 0.45
        ink.colour += (np.array((1.0, 0.95, 0.82), np.float32) - ink.colour) * (0.55 * np.clip(0.5 - np.maximum(r, gold) * FACE_INK, 0, 1))[..., None]
    ink.print([box(437, 16, 805, 214, 5)], (0.020, 0.020, 0.021))
    ink.print([box(441, 20, 801, 210, 4)], (0.150, 0.152, 0.158))
    ink.print([poly((441, 180), (801, 180), (801, 210), (441, 210))], (0.225, 0.228, 0.235))
    ink.print([box(464, 42, 784, 186, 2)], (0.050, 0.050, 0.052))
    ink.print([box(469, 47, 780, 181, 2)], (0.004, 0.003, 0.003))
    ink.print([box(24, 636, 1576, 938, 5)], (0.062, 0.060, 0.058))
    ink.print([box(24, 636, 1576, 639, 0)], (0.230, 0.225, 0.220))
    ink.print([box(64, 645, 1538, 850, 4)], (0.930, 0.870, 0.730))
    X = lambda i: 121 + 90.7 * i
    ink.print([box(X(i) - 41, 658, X(i) + 41, 813, 4) for i in range(16) if i % 4], (0.420, 0.430, 0.425))
    ink.print([box(X(i) - 41, 658, X(i) + 41, 813, 4) for i in range(0, 16, 4)], (0.008, 0.008, 0.008))
    front(ink, screws=[(VS_X(x), VR_Y(y)) for x, y in ((55, 55), (1551, 57), (53, 600), (1551, 602))], rough=0.36, metallic=0.12,
          sockets=[(scaled(midi_socket, 1.6), VS_X(1076), VR_Y(140), 40.0)],
          fixtures=[(power_socket, VS_X(249), VR_Y(107)), (dark_power_button, VS_X(128), VR_Y(102))])
    for o in bpy.data.objects:
        if o.type == 'LIGHT': o.data.energy *= 1.3
# The Volca Modular's front (VolcaModularPrint.cpp): brushed steel, blocks of square pin sockets, and dark red and white keys in blue glass.
VD_Y = lambda y: y * 640 / 952
def pin_block(across, down):  # a black strip of square holes, each with a sloping mouth; a cell is 23
    cell, W, H, top = 23.0, across * 11.5 + 1.0, down * 11.5 + 1.0, 4.2
    m = black_plastic(0.62)
    prism('pins', [(-W, -H), (W, -H), (W, H), (-W, H)], -1.0, top - 0.02, m)
    for i in range(across):
        for j in range(down):
            cx, cy = (i - (across - 1) / 2) * cell, (j - (down - 1) / 2) * cell
            ring = lambda r, z: [(cx - r, cy - r, z), (cx + r, cy - r, z), (cx + r, cy + r, z), (cx - r, cy + r, z)]
            quads = [(a, (a + 1) % 4, 4 + (a + 1) % 4, 4 + a) for a in range(4)]
            mesh('cell', ring(11.1, top) + ring(6.6, top + 1.5), quads, m, False)
            mesh('mouth', ring(6.6, top + 1.5) + ring(3.9, top + 0.05), quads, m, False)
            mesh('hole', ring(3.9, top + 0.05), [(0, 1, 2, 3)], dark_hole(), False)
VD_PINS = ((248, 203, 6, 1), (533, 104, 6, 1), (542, 203, 3, 1), (707, 203, 3, 1), (542, 514, 3, 1), (707, 514, 3, 1), (697, 104, 2, 2), (911, 104, 3, 2),
           (1038, 104, 1, 2), (882, 203, 3, 1), (1047, 203, 3, 1), (864, 434, 1, 3), (1063, 420, 1, 2), (1340, 203, 3, 1))
def volcamodular_face():
    ink = Ink((0.012, 0.012, 0.014))
    np = ink.np
    def box(l, t, r, b, corner=4): return ink.box(VS_X(l), VD_Y(t), VS_X(r), VD_Y(b), corner)
    steel = box(20, 18, 1580, 627, 5)
    ink.print([steel], (0.800, 0.805, 0.815))
    rows = np.random.default_rng(11).normal(0.0, 1.0, (ink.X.shape[0], ink.X.shape[1] // 260 + 2)).astype(np.float32)
    at = ink.X[0] / (260.0 / FACE_INK)
    k = np.clip(at.astype(int), 0, rows.shape[1] - 2)
    streak = rows[:, k] + (rows[:, k + 1] - rows[:, k]) * (at - k)
    ink.colour *= 1.0 + (0.022 * streak * np.clip(0.5 - steel * FACE_INK, 0, 1))[..., None]
    ink.print([box(24, 636, 1576, 938, 5)], (0.018, 0.028, 0.110))
    ink.print([box(24, 636, 1576, 640, 0)], (0.090, 0.110, 0.230))
    ink.print([box(24, 856, 1576, 938, 5)], (0.030, 0.042, 0.140))
    ink.print([box(64, 648, 1536, 852, 4)], (0.008, 0.013, 0.050))
    X = lambda i: 117 + 90.7 * i
    white = (1, 4, 6, 9, 11, 13)
    ink.print([box(X(i) - 41, 667, X(i) + 41, 779, 4) for i in range(16) if i not in white], (0.330, 0.010, 0.016))
    ink.print([box(X(i) - 41, 667, X(i) + 41, 768, 4) for i in white], (0.830, 0.835, 0.850))
    front(ink, screws=[(VS_X(x), VD_Y(y)) for x, y in ((53, 58), (1546, 57), (52, 601), (1546, 601))], rough=0.34, metallic=0.10,
          fixtures=[(power_socket, VS_X(248), VD_Y(107)), (blue_power_button, VS_X(126), VD_Y(103))]
                   + [((lambda a=a, d=d: pin_block(a, d)), VS_X(x), VD_Y(y)) for x, y, a, d in VD_PINS])
    for o in bpy.data.objects:
        if o.type == 'LIGHT': o.data.energy *= 1.25
def blue_power_button():  # radius 23: a flat cap of dark blue glass
    lathe('gap', [(24.6, 0.35), (22.0, 0.35)], dark_hole(), 128)
    lathe('cap', [(22.4, -2.0), (22.4, 4.0), (21.6, 5.6), (19.6, 6.4), (0.01, 6.6)], material('blue', (0.010, 0.014, 0.070), 0.0, 0.16, 0.8), 192, None, 50)
def dark_power_button():  # radius 23: a flat black cap in a narrow gap
    lathe('gap', [(24.6, 0.35), (22.0, 0.35)], dark_hole(), 128)
    lathe('cap', [(22.4, -2.0), (22.4, 4.0), (21.6, 5.6), (19.6, 6.4), (0.01, 6.6)], black_plastic(0.30), 192, None, 50)

# The Boom Chick's front (BoomChickEditor.cpp): a satin black plate in a black case, four black screws.
BC_X, BC_Y = (lambda x: 22 + (x - 40) * 1456 / 1695), (lambda y: (y - 45) * 640 / 1085)
def boomchick_face():
    ink = Ink((0.012, 0.012, 0.013))
    def box(l, t, r, b, corner=4): return ink.box(BC_X(l), BC_Y(t), BC_X(r), BC_Y(b), corner)
    ink.print([box(58, 66, 1715, 1112, 6)], (0.022, 0.022, 0.023))
    ink.print([box(61, 70, 1712, 1108, 5)], (0.0145, 0.0145, 0.0155))
    front(ink, screws=[(BC_X(x), BC_Y(y)) for x, y in ((100, 96), (1676, 96), (100, 1084), (1676, 1084))], rough=0.46)

# The SQ-1's front (Sq1Editor.cpp): a satin black plate, four bright screws with a hexagon in each, and a thick black collar
# round every socket.
AB_X, AB_Y = (lambda x: 22 + (x - 6) * 1456 / 1489), (lambda y: (y - 133) * 640 / 639)
def socket_screw():  # radius 15
    lathe('head', [(17.5, 0.0), (17.5, 0.9), (16.0, 1.2), (15.0, 1.0), (15.0, 5.0), (14.2, 6.4), (12.6, 7.0), (8.4, 7.0), (7.4, 6.2)], material('dark-nickel', (0.10, 0.10, 0.105), 1.0, 0.30), 128, None, 50)
    lathe('hole', [(7.6, 6.4), (6.8, 2.0), (0.01, 2.0)], dark_hole(), 6, None, 20)
def jack_collar():  # radius 33, and in the middle of it a wide socket
    lathe('collar', [(33.0, 0.0), (33.0, 2.6), (32.2, 4.2), (30.4, 5.2), (27.4, 5.6), (22.0, 5.0), (18.6, 3.6), (17.6, 0.8), (17.0, 1.8), (16.0, 2.2), (15.2, 1.6), (14.7, 0.2)], black_plastic(0.30), 256, None, 60)
    lathe('hole', [(14.8, 0.6), (0.01, 0.6)], emission('unlit', (0, 0, 0), 1.0), 96)  # so deep that no light comes back
def sq1_face():
    ink = Ink((0.0045, 0.0060, 0.0072))
    jacks = [(jack_collar, AB_X(x), AB_Y(226)) for x in (570, 690, 797, 884, 976, 1062, 1153, 1239)]
    front(ink, screws=(), rough=0.48, shine=0.15, fixtures=jacks + [(socket_screw, AB_X(x), AB_Y(y)) for x, y in ((59, 180), (1443, 179), (59, 727), (1443, 726))])

# The OXI ONE MKII's front (OxiOnePrint.h): a satin blue-black plate with a bright edge, its rubber pads and keys, four turned knobs, a
# dark window; and above it the case's back edge, where the sockets are. The plugin draws only the light in the keys.
QG_X, QG_Y = (lambda x: 22 + (x - 237) * 0.8166), (lambda y: (y - 328.6) * 0.8166)
def rubber(w, h):  # a flat key with round edges
    q = 3.0
    corners = [(-w / 2 + q, -h / 2 + q), (w / 2 - q, -h / 2 + q), (w / 2 - q, h / 2 - q), (-w / 2 + q, h / 2 - q)]
    moulded(corners, q, [(-1.5, 0.05), (-1.5, 0.1)], dark_hole())
    m = material('rubber', (0.0105, 0.0125, 0.0155), 0.0, 0.52, 0.30, bump=('noise', 1.6, 0.16, 0.10))
    moulded(corners, q, [(0.0, 0.0), (0.0, 3.6), (0.35, 4.7), (1.0, 5.3), (1.8, 5.5), (2.6, 5.55), (2.9, 5.6)], m, 60)
def turned_knob():  # radius 29: anodised black, finely toothed round its side, its flat top turned in fine rings
    lathe('gap', [(30.4, 0.1), (27.0, 0.1)], dark_hole(), 128)
    m = material('anodised', (0.020, 0.020, 0.022), 0.85, 0.34)
    lathe('side', [(28.6, 0.6), (28.6, 20.0), (27.8, 21.6)], m, 720, lambda a, r, z: r - 0.9 * (0.5 - 0.5 * math.cos(72 * a)) if 1.0 < z < 21.0 else r, 30)
    lathe('top', [(27.9, 21.5), (26.8, 22.4), (0.01, 22.4)], material('turned', (0.050, 0.050, 0.054), 1.0, 0.30, aniso=0.85, bump=('rings', 1.6, 0.16, 0.10)), 256, None, 50)
def oxione_face():
    ink = Ink((0.0150, 0.0165, 0.0190))
    ink.print([ink.box(0, 131, 1500, 139, 0)], (0.0015, 0.0015, 0.0018))
    ink.print([ink.box(23, 139, 1477, 638, 14)], (0.330, 0.345, 0.360))
    ink.print([ink.box(25.6, 141.6, 1474.4, 635.4, 11.6)], (0.0070, 0.0085, 0.0115))
    ink.print([ink.box(QG_X(385), QG_Y(507), QG_X(633), QG_Y(624), 6)], (0.0012, 0.0012, 0.0014))
    at = lambda model, x, y: (model, QG_X(x), QG_Y(y))
    pads = [((lambda: rubber(41, 41)), 527 + (c + 0.5) * 939 / 16, 155 + (r + 0.5) * 466 / 8) for c in range(16) for r in range(8)]
    keys = [at(lambda: rubber(43, 43), 817, 554 + 71.3 * r) for r in range(8)]
    keys += [at(lambda: rubber(68, 41), x, y) for x in (302, 711) for y in (755, 828, 901, 974, 1052)]
    keys += [at(lambda: rubber(65, 33), x, y) for x in (409, 507, 604) for y in (749, 807, 867, 923)]
    keys += [at(lambda: rubber(43, 27), x, 980) for x in (400, 473, 545, 616)]
    keys += [at(lambda: rubber(65, 43), x, 1050) for x in (411, 507, 604)]
    front(ink, screws=(), rough=0.44, shine=0.22, fixtures=pads + keys + [at(turned_knob, x, 685) for x in (297, 432, 570, 707)])

# The SQ-64's front (Sq64Print.h): a dark grey powder-coated plate, its flat grey rubber keys and pads, a band of black glass with
# six tall grey knobs, clear bars let into its top edge; and above it the case's back edge, where the sockets are. The plugin
# draws only the light.
SQ_X, SQ_Y = (lambda x: 22 + (x - 34) * 1.2873), (lambda y: (y - 101.5) * 1.2873)
def grey_key(w, h):
    q = 3.4
    corners = [(-w / 2 + q, -h / 2 + q), (w / 2 - q, -h / 2 + q), (w / 2 - q, h / 2 - q), (-w / 2 + q, h / 2 - q)]
    moulded(corners, q, [(-2.4, 0.05), (-2.4, 0.1)], dark_hole())
    m = material('grey-rubber', (0.066, 0.070, 0.077), 0.0, 0.58, 0.28, bump=('noise', 1.6, 0.14, 0.08))
    moulded(corners, q, [(0.0, 0.0), (0.0, 4.6), (0.35, 5.6), (1.0, 6.2), (1.8, 6.4), (2.8, 6.45), (3.2, 6.5)], m, 60)
def grey_knob():  # radius 30 at its foot, 28 at its top: soft-touch plastic, quite plain
    lathe('gap', [(32.0, 0.1), (28.0, 0.1)], dark_hole(), 128)
    m = material('soft-grey', (0.062, 0.066, 0.073), 0.0, 0.50, 0.32, bump=('noise', 2.2, 0.08, 0.05))
    lathe('knob', [(30.4, 0.6), (29.4, 23.0), (28.8, 25.0), (27.4, 26.0), (25.0, 26.3), (0.01, 26.3)], m, 256, None, 40)
def black_glass(w, h):
    corners = [(-w / 2 + 1, -h / 2 + 1), (w / 2 - 1, -h / 2 + 1), (w / 2 - 1, h / 2 - 1), (-w / 2 + 1, h / 2 - 1)]
    moulded(corners, 1.0, [(0.0, 0.0), (0.0, 0.25), (0.3, 0.45)], material('glass', (0.0016, 0.0016, 0.0019), 0.0, 0.14, 0.07))
def sq64_face():
    ink = Ink((0.0180, 0.0185, 0.0195))
    np = ink.np
    box = lambda l, t, r, b, corner=2: ink.box(SQ_X(l), SQ_Y(t), SQ_X(r), SQ_Y(b), corner)
    ink.print([ink.box(0, 137.5, 1500, 141.5, 0)], (0.0015, 0.0015, 0.0018))
    ink.print([ink.box(23, 141, 1477, 638, 3)], (0.0640, 0.0660, 0.0690))
    speck = np.random.default_rng(64).normal(0.0, 1.0, (ink.X.shape[0] // 2 + 1, ink.X.shape[1] // 2 + 1)).astype(np.float32)
    ink.colour *= np.clip(1.0 + 0.24 * speck.repeat(2, 0).repeat(2, 1)[:ink.X.shape[0], :ink.X.shape[1]], 0.4, 1.9)[..., None]
    ink.print([box(38.6, 258.6, 1161, 340, 1)], (0.0900, 0.0920, 0.0960))
    bars = [489 + 36.55 * i for i in range(9)] + [818.3 + 36.7 * i for i in range(8)]
    ink.print([box(x - 3.5, 211.3, x + 3.5, 237.2, 1) for x in bars], (0.27, 0.28, 0.30))
    ink.print([box(91.4 - 3.5, 211.3, 91.4 + 3.5, 237.2, 1)], (0.80, 0.80, 0.86))
    at = lambda model, x, y: (model, SQ_X(x), SQ_Y(y))
    column, row = (lambda c: 161 + 63.1 * c), (lambda r: 412 + 46.6 * r)
    keys = [at(lambda: grey_key(65, 42.5), x, row(r)) for r in range(4) for x in [91.5] + [column(c) for c in range(16)]]
    keys += [at(lambda: grey_key(65, 23), x, 364) for x in [91.5] + [column(c) for c in (0, 1, 2, 3, 6, 7, 8, 9, 11, 12, 13, 15)]]
    keys += [at(lambda w=w: grey_key(w, 43.5), x, 300) for x, w in ((91, 65), (343.4, 48.5), (393.5, 48.5), (451, 64.5))]
    knobs = [at(grey_knob, x, 300) for x in (159, 254, 791, 917.5, 1013, 1109)]
    front(ink, screws=[(58, 71.5), (1442, 71.5)], rough=0.50, shine=0.24, fixtures=[at(lambda: black_glass(1120.8 * 1.2873, 79.6 * 1.2873), 599.8, 299.4)] + keys + knobs)

# The walnut ends: a real board, 22 wide, with its outer edge rounded over, lit like everything else.
def wood(left):
    m = material('walnut', (0.2, 0.1, 0.05), 0.0, 0.36, 0.45)
    n, l = m.node_tree.nodes, m.node_tree.links
    p = n['Principled BSDF']
    c, mp = n.new('ShaderNodeTexCoord'), n.new('ShaderNodeMapping')
    mp.inputs['Scale'].default_value = (1.0, 0.030, 1.0)
    mp.inputs['Location'].default_value = (0.0 if left else 71.3, 0.0 if left else 13.7, 0.0)
    l.new(c.outputs['Object'], mp.inputs[0])
    def noise(scale, detail, distortion, vec=mp.outputs[0], rough=0.5):
        t = n.new('ShaderNodeTexNoise')
        t.inputs['Scale'].default_value, t.inputs['Detail'].default_value = scale, detail
        t.inputs['Distortion'].default_value, t.inputs['Roughness'].default_value = distortion, rough
        l.new(vec, t.inputs['Vector'])
        return t.outputs['Fac']
    def ramp(src, stops):
        r = n.new('ShaderNodeValToRGB')
        e = r.color_ramp.elements
        e[0].position, e[0].color = stops[0][0], (*stops[0][1], 1)
        e[1].position, e[1].color = stops[-1][0], (*stops[-1][1], 1)
        for q, col in stops[1:-1]:
            e.new(q).color = (*col, 1)
        l.new(src, r.inputs[0])
        return r.outputs[0]
    def mix(kind, amount, a, b):
        x = n.new('ShaderNodeMixRGB'); x.blend_type = kind
        x.inputs[0].default_value = amount
        l.new(a, x.inputs[1]); l.new(b, x.inputs[2])
        return x.outputs[0]
    figure = ramp(noise(0.16, 5, 1.2), [(0.30, (0.135, 0.047, 0.022)), (0.44, (0.205, 0.075, 0.036)), (0.56, (0.270, 0.104, 0.050)), (0.72, (0.165, 0.058, 0.027))])
    grain = ramp(noise(1.5, 6, 0.5, rough=0.65), [(0.34, (0.60, 0.55, 0.52)), (0.52, (0.92, 0.92, 0.92)), (0.70, (1.12, 1.08, 1.02))])
    pore_map = n.new('ShaderNodeMapping'); pore_map.inputs['Scale'].default_value = (2.6, 0.09, 1.0)
    l.new(c.outputs['Object'], pore_map.inputs[0])
    pore_noise = noise(1.7, 2, 0.0, pore_map.outputs[0])
    pores = ramp(pore_noise, [(0.30, (0.28, 0.24, 0.22)), (0.39, (1, 1, 1))])
    colour = mix('MULTIPLY', 0.85, mix('MULTIPLY', 0.9, figure, grain), pores)
    l.new(colour, p.inputs['Base Color'])
    b = n.new('ShaderNodeBump'); b.inputs['Strength'].default_value, b.inputs['Distance'].default_value = 0.35, 0.25
    l.new(pores, b.inputs['Height'])
    l.new(b.outputs[0], p.inputs['Normal'])

    # Its cross-section: flat on top, a generous round on the outside, a small one against the panel.
    w, h, big, small = 22.0, 14.0, 7.0, 1.4
    prof = [(-w / 2, -40.0)]
    for i in range(13):
        a = PI - PI / 2 * i / 12
        prof.append((-w / 2 + big + big * math.cos(a), h - big + big * math.sin(a)))
    for i in range(7):
        a = PI / 2 - PI / 2 * i / 6
        prof.append((w / 2 - small + small * math.cos(a), h - small + small * math.sin(a)))
    prof.append((w / 2, -40.0))
    if not left:
        prof = [(-x, z) for x, z in reversed(prof)]
    L = WOOD_LENGTH / 2 + 5
    v = [(x, y, z) for y in (-L, L) for x, z in prof]
    k = len(prof)
    mesh('board', v, [(i, i + 1, k + i + 1, k + i) for i in range(k - 1)], m, angle=30)
WOOD_LENGTH = 640

# ------------------------------------------------------------------ the shoot
def sun_like(key=3.0):
    # The boards are long, so they get even light down their whole length instead of the small set's.
    s = bpy.context.scene
    for o in [o for o in bpy.data.objects if o.type == 'LIGHT']:
        bpy.data.objects.remove(o)
    for direction, strength, angle, colour in (((-0.55, 0.62, 1.0), key, 14, (1.0, 0.975, 0.94)), ((1.0, 0.15, 0.6), 0.5, 20, (0.88, 0.94, 1.0))):
        d = bpy.data.lights.new('sun', 'SUN')
        d.energy, d.angle, d.color = strength, math.radians(angle), colour
        o = bpy.data.objects.new('sun', d)
        s.collection.objects.link(o)
        o.rotation_euler = Vector(direction).to_track_quat('Z', 'Y').to_euler()

NUT_TURNS, SCREW_TURNS = (0, 11, 24, 47), (0.32, 0.95, 1.4)

# name, model, half the picture's width and height
parts = [('knob-small', small_knob, 18, 18), ('knob-skirted', skirted_knob, 24, 24)]
parts += [('knob-big-%d' % f, lambda f=f: big_knob(f), 42, 42) for f in range(KNOB_FRAMES)]
parts += [('jack-%d' % i, lambda t=t: jack(t), 19, 19) for i, t in enumerate(NUT_TURNS)]
parts += [('screw-%d' % i, lambda t=t: screw(t), 9, 9) for i, t in enumerate(SCREW_TURNS)]
parts += [('toggle-up', lambda: toggle(1), 15, 18), ('toggle-middle', lambda: toggle(0), 15, 18), ('toggle-down', lambda: toggle(-1), 15, 18),
          ('button-black', black_button, 12, 12), ('fader-across', lambda: fader(False), 9, 14), ('fader-up', lambda: fader(True), 14, 9)]
for name, model, half in (('cap', round_button, 13), ('pad', pad, 25), ('lens', lens, 10), ('plug', plug_cap, 11), ('key', lambda k: key(k, KEY), 13),
                          ('key-left', lambda k: key(k, ARROW), 13), ('key-right', lambda k: key(k, [(-x, -y) for x, y in ARROW]), 13)):
    parts += [(name + '-' + kind, lambda model=model, kind=kind: model(kind), half, half) for kind in ('body', 'shine')]
parts += [('key-wide-' + kind, lambda kind=kind: key(kind, WIDE), 20, 13) for kind in ('body', 'shine')]
FRAMED = {'pad': (58, 58, True), 'square': (58, 58, False), 'small': (42, 27, False), 'mini': (27, 27, False),
          'wide': (73, 27, False), 'broad': (73, 58, False), 'oblong': (90, 50, False, 6.6)}
parts += [('frame-%s-%s' % (name, kind), lambda kind=kind, q=q: framed_key(kind, *q), q[0] / 2 + 2, q[1] / 2 + 2) for name, q in FRAMED.items() for kind in ('body', 'shine')]
parts += [('fader-slim', slim_fader, 6, 12), ('fader-chrome', chrome_fader, 21, 8), ('knob-ringed', ringed_knob, 42, 42), ('socket-midi', midi_socket, 30, 30)]
FLAT = {'tall': (30, 52), 'broad': (52, 30), 'block': (52, 52)}
parts += [('key-%s-%s' % (name, kind), lambda kind=kind, w=w, h=h: flat_key(kind, w, h), w / 2 + 2, h / 2 + 2) for name, (w, h) in FLAT.items() for kind in ('body', 'shine')]
for kind in ('body', 'shine'):
    parts += [('key-step-' + kind, lambda kind=kind: step_key(kind), 23, 31), ('knob-capped-' + kind, lambda kind=kind: capped_knob(kind), 42, 42),
              ('knob-clear-' + kind, lambda kind=kind: clear_knob(kind), 42, 42),
              ('key-lamped-' + kind, lambda kind=kind: lamped_key(kind), 28, 28), ('key-soft-' + kind, lambda kind=kind: soft_key(kind), 31, 30)]
    parts += [('knob-pointer-%d-%s' % (i, kind), lambda i=i, kind=kind: pointer_knob(kind, math.radians(15 * i)), 42, 42) for i in range(24)]
parts += [('knob-drum-grey', grey_drum, 46, 46), ('knob-drum-black', black_drum, 46, 46)]
parts += [('knob-facet-%d' % i, lambda i=i: facet_knob(math.radians(10 * i)), 42, 42) for i in range(36)]
parts += [('knob-bar-%d' % i, lambda i=i: bar_knob(math.radians(15 * i)), 42, 42) for i in range(24)]
parts += [('knob-silver-%d' % i, lambda i=i: facet_knob(math.radians(10 * i), True), 42, 42) for i in range(36)]
parts += [('knob-slab-%d' % i, lambda i=i: bar_knob(math.radians(15 * i), True), 42, 42) for i in range(24)]
parts += [('lever-up', lambda: lever(1), 12, 46), ('lever-down', lambda: lever(-1), 12, 46), ('slide-cap', slide_cap, 12, 14), ('jack-round', round_jack, 18, 18),
          ('knob-dial', dial_knob, 42, 42), ('button-dome', dome_button, 35, 35)]
TOGGLES = {'left': -1, 'middle': 0, 'right': 1}
parts += [('toggle-round-' + side, lambda way=way: round_toggle(way), 17, 15) for side, way in TOGGLES.items()]
parts += [('lever-steel-' + way, lambda q=q: steel_lever(*q), 13 + abs(q[0]), 13 + abs(q[1])) for way, q in STEEL.items()]
parts += [('fader-slot', fader_slot, 7, 30), ('meter-window', meter_window, 11, 31)]
parts += [('plug-collar', plug_collar, 11, 11),
          ('wood-left', lambda: wood(True), 11, WOOD_LENGTH / 2), ('wood-right', lambda: wood(False), 11, WOOD_LENGTH / 2),
          ('face-sds3', sds3_face, FACE_W / 2, FACE_H / 2),
          ('face-lmdrum', lmdrum_face, FACE_W / 2, FACE_H / 2),
          ('face-bmx', bmx_face, FACE_W / 2, FACE_H / 2),
          ('face-rd78', rd78_face, FACE_W / 2, FACE_H / 2),
          ('face-minipops7', minipops7_face, FACE_W / 2, FACE_H / 2),
          ('face-rd6', rd6_face, FACE_W / 2, FACE_H / 2),
          ('face-rd8', rd8_face, FACE_W / 2, FACE_H / 2),
          ('face-rd9', rd9_face, FACE_W / 2, FACE_H / 2),
          ('face-rs9', rs9_face, FACE_W / 2, FACE_H / 2), ('face-monopoly', monopoly_face, FACE_W / 2, FACE_H / 2),
          ('face-td3', td3_face, FACE_W / 2, FACE_H / 2), ('face-td3mo', td3mo_face, FACE_W / 2, FACE_H / 2),
          ('face-grind', grind_face, FACE_W / 2, FACE_H / 2),
          ('face-volcasample', volcasample_face, FACE_W / 2, FACE_H / 2), ('face-volcabeats', volcabeats_face, FACE_W / 2, FACE_H / 2), ('face-volcabass', volcabass_face, FACE_W / 2, FACE_H / 2), ('face-volcanubass', volcanubass_face, FACE_W / 2, FACE_H / 2), ('face-volcakeys', volcakeys_face, FACE_W / 2, FACE_H / 2), ('face-volcafm', volcafm_face, FACE_W / 2, FACE_H / 2), ('face-volcakick', volcakick_face, FACE_W / 2, FACE_H / 2), ('face-volcadrum', volcadrum_face, FACE_W / 2, FACE_H / 2), ('face-volcamodular', volcamodular_face, FACE_W / 2, FACE_H / 2), ('face-boomchick', boomchick_face, FACE_W / 2, FACE_H / 2),
          ('face-sq1', sq1_face, FACE_W / 2, FACE_H / 2), ('face-oxione', oxione_face, FACE_W / 2, FACE_H / 2), ('face-sq64', sq64_face, FACE_W / 2, FACE_H / 2), ('face-tb303', tb303_face, FACE_W / 2, FACE_H / 2), ('face-mc202', mc202_face, FACE_W / 2, FACE_H / 2), ('face-drumtraks', drumtraks_face, FACE_W / 2, FACE_H / 2), ('face-sp12', sp12_face, FACE_W / 2, FACE_H / 2)]
shadows = [('shadow-knob-big', lambda: big_knob(0), 70, 70), ('shadow-knob-small', small_knob, 40, 40),
           ('shadow-knob-skirted', skirted_knob, 58, 58),
           ('shadow-toggle-up', lambda: toggle(1), 36, 40), ('shadow-toggle-middle', lambda: toggle(0), 36, 40),
           ('shadow-toggle-down', lambda: toggle(-1), 36, 40), ('shadow-screw', lambda: screw(0), 16, 16), ('shadow-button-black', black_button, 24, 24),
           ('shadow-fader-across', lambda: fader(False), 26, 30), ('shadow-fader-up', lambda: fader(True), 30, 26),
           ('shadow-cap', lambda: round_button('body'), 24, 24), ('shadow-pad', lambda: pad('body'), 42, 42), ('shadow-lens', lambda: lens('body'), 18, 18),
           ('shadow-key', lambda: key('body', KEY), 24, 24), ('shadow-key-left', lambda: key('body', ARROW), 24, 24),
           ('shadow-key-right', lambda: key('body', [(-x, -y) for x, y in ARROW]), 24, 24), ('shadow-key-wide', lambda: key('body', WIDE), 34, 24),
           ('shadow-knob-ringed', ringed_knob, 70, 70), ('shadow-fader-slim', slim_fader, 22, 28), ('shadow-fader-chrome', chrome_fader, 37, 25),
           ('shadow-knob-facet', lambda: facet_knob(0), 70, 70), ('shadow-lever-up', lambda: lever(1), 40, 62), ('shadow-lever-down', lambda: lever(-1), 40, 62),
           ('shadow-slide-cap', slide_cap, 26, 28), ('shadow-jack-round', round_jack, 28, 28), ('shadow-plug', plug_collar, 34, 34),
           ('shadow-key-step', lambda: step_key('body'), 35, 43), ('shadow-knob-capped', lambda: capped_knob('body'), 70, 70),
           ('shadow-key-lamped', lambda: lamped_key('body'), 40, 40), ('shadow-key-soft', lambda: soft_key('body'), 43, 42), ('shadow-knob-drum', grey_drum, 70, 70),
           ('shadow-knob-dial', dial_knob, 70, 70), ('shadow-button-dome', dome_button, 52, 52)]
shadows += [('shadow-toggle-round-' + side, lambda way=way: round_toggle(way), 32, 32) for side, way in TOGGLES.items()]
shadows += [('shadow-lever-steel-' + way, lambda q=q: steel_lever(*q), 30 + abs(q[0]), 30 + abs(q[1])) for way, q in STEEL.items()]
shadows += [('shadow-key-' + name, lambda w=w, h=h: flat_key('body', w, h), w / 2 + 14, h / 2 + 14) for name, (w, h) in FLAT.items()]
shadows += [('shadow-frame-' + name, lambda q=q: framed_key('body', *q), q[0] / 2 + 14, q[1] / 2 + 14) for name, q in FRAMED.items()]
shadows += [('shadow-jack-%d' % i, lambda t=t: jack(t), 28, 28) for i, t in enumerate(NUT_TURNS)]

for name, build, half_w, half_h in parts + shadows:
    if ONLY and not any(name.startswith(o) for o in ONLY):
        continue
    if os.path.exists(os.path.join(OUT, name + '.png')):
        continue  # done by a run that crashed later (render.ps1)
    studio()
    face = name.startswith('face')
    if name.startswith('wood') or face:
        sun_like(1.75 if face else 3.0)  # a lit panel is far bigger than a board, and black
    if name.startswith('knob') and not name.startswith('knob-drum'):  # which are matt
        windows()
    build()
    shadow = name.startswith('shadow')
    if shadow:
        for o in bpy.data.objects:  # the part still blocks the light, but is not in the picture
            if o.type == 'MESH':
                hide_from(o, 'camera')
            if o.name.startswith('table'):
                bpy.data.objects.remove(o)
        floor()
    shoot(name, half_w, half_h, SHADOW_SCALE if shadow else FACE_SCALE if face else SCALE)
