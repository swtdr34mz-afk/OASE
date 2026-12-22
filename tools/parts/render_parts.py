#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""OASE's parts as real objects: modelled here, lit by one studio lamp at the upper left, rendered with Blender's Cycles.
   pip install bpy;  python3 render_parts.py ../../res/parts [small|big|key|led|shadow ...]
   Lengths are panel units. The camera looks down on the panel from the player's side, tilted a little (TILT), so that a
   knob shows the front of its body under the cap; the picture is stretched by 1/cos so that round stays round. The
   picture's middle is the middle of the part's foot; the shadows are pictures of their own, laid on the panel."""
import bpy, math, sys, os, random
from mathutils import Vector
OUT = sys.argv[1]; WHAT = sys.argv[2:] or ["small", "big", "key", "led", "shadow"]
TILT = math.radians(15)
PPU = float(os.environ.get("PPU", "0"))
SAMPLES = int(os.environ.get("SAMPLES", "128"))
os.makedirs(OUT, exist_ok=True)

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = "CYCLES"; s.cycles.device = "CPU"; s.cycles.samples = SAMPLES
    s.cycles.use_denoising = True; s.cycles.denoiser = "OPENIMAGEDENOISE"
    s.cycles.max_bounces = 8; s.render.film_transparent = True
    s.view_settings.view_transform = "Standard"
    s.render.image_settings.file_format = "PNG"; s.render.image_settings.color_mode = "RGBA"
    w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.9, 0.95, 1.0, 1); w.node_tree.nodes["Background"].inputs[1].default_value = 0.42
    def area(loc, size, power, col=(1, 1, 1), sy=None):
        l = bpy.data.lights.new("a", "AREA"); l.energy = power; l.size = size; l.color = col
        if sy: l.shape = "RECTANGLE"; l.size_y = sy
        o = bpy.data.objects.new("a", l); s.collection.objects.link(o); o.location = loc
        o.rotation_euler = (Vector((0, 0, 0)) - Vector(loc)).to_track_quat("-Z", "Y").to_euler(); return o
    area((-215, 245, 420), 190, 3.0e6, (1.0, 0.985, 0.96))            # the lamp: upper left, a softbox
    area((60, -420, 260), 420, 5.0e5, (0.93, 0.96, 1.0), 60)          # the room in front: lets the near edge glint
    return s

def camera(s, w, h, cx, cy, ppu):
    c = bpy.data.cameras.new("c"); c.type = "ORTHO"; c.clip_end = 5000
    hh = h * math.cos(TILT)
    c.sensor_fit = "HORIZONTAL"; c.ortho_scale = w
    o = bpy.data.objects.new("c", c); s.collection.objects.link(o); s.camera = o
    o.rotation_euler = (TILT, 0, 0)
    d = Vector((0, -math.sin(TILT), math.cos(TILT))) * 1000
    o.location = Vector((cx, cy, 0)) + d
    s.render.resolution_x = round(w * ppu); s.render.resolution_y = round(hh * ppu); s.render.resolution_percentage = 100

def mat(name, col, rough, metal=0.0, spec=0.5, bump=0.0, bscale=3.0, aniso=0.0, emit=None, power=0.0, trans=0.0, rvar=0.0, stretch=(1, 1, 1)):
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; p = nt.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*col, 1); p.inputs["Roughness"].default_value = rough; p.inputs["Metallic"].default_value = metal
    p.inputs["Specular IOR Level"].default_value = spec; p.inputs["Anisotropic"].default_value = aniso
    p.inputs["Transmission Weight"].default_value = trans
    if emit: p.inputs["Emission Color"].default_value = (*emit, 1); p.inputs["Emission Strength"].default_value = power
    if bump or rvar:
        t = nt.nodes.new("ShaderNodeTexCoord"); mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = stretch
        nt.links.new(t.outputs["Object"], mp.inputs[0])
        n = nt.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = bscale; n.inputs["Detail"].default_value = 6
        nt.links.new(mp.outputs[0], n.inputs["Vector"])
        if bump:
            b = nt.nodes.new("ShaderNodeBump"); b.inputs["Strength"].default_value = bump; b.inputs["Distance"].default_value = 0.25
            nt.links.new(n.outputs[0], b.inputs["Height"]); nt.links.new(b.outputs[0], p.inputs["Normal"])
        if rvar:
            n2 = nt.nodes.new("ShaderNodeTexNoise"); n2.inputs["Scale"].default_value = 0.06; n2.inputs["Detail"].default_value = 3
            nt.links.new(mp.outputs[0], n2.inputs["Vector"])
            r = nt.nodes.new("ShaderNodeMapRange"); r.inputs[3].default_value = rough - rvar; r.inputs[4].default_value = rough + rvar; r.inputs[1].default_value = 0.3; r.inputs[2].default_value = 0.7
            nt.links.new(n2.outputs[0], r.inputs[0]); nt.links.new(r.outputs[0], p.inputs["Roughness"])
    return m

def lathe(s, prof, mats, seg=256, name="l"):
    """prof: [(r, z, material of the ring up to the next point)]"""
    v, f, mi = [], [], []
    for r, z, _ in prof:
        for i in range(seg):
            a = 2 * math.pi * i / seg; v.append((r * math.cos(a), r * math.sin(a), z))
    for k in range(len(prof) - 1):
        for i in range(seg):
            j = (i + 1) % seg; f.append((k * seg + i, k * seg + j, (k + 1) * seg + j, (k + 1) * seg + i)); mi.append(prof[k][2])
    me = bpy.data.meshes.new(name); me.from_pydata(v, [], f)
    for m in mats: me.materials.append(m)
    for i, p in enumerate(me.polygons): p.material_index = mi[i]; p.use_smooth = True
    me.update(); o = bpy.data.objects.new(name, me); s.collection.objects.link(o)
    try: me.set_sharp_from_angle(angle=math.radians(24))
    except Exception: pass
    return o

def table(s, catch):
    """the light panel under a part: it catches the shadow (catch), or only throws its light back up at the part"""
    bpy.ops.mesh.primitive_plane_add(size=1200); o = bpy.context.object
    o.data.materials.append(mat("panel", (0.42, 0.43, 0.43), 0.5))
    if catch: o.is_shadow_catcher = True
    else: o.visible_camera = False
    return o

def render(s, name):
    f = os.path.join(OUT, name + ".png"); s.render.filepath = f; bpy.ops.render.render(write_still=True)
    # upright again (1/cos), and the shadow's last breath fades out before the picture's edge: no box round a part
    import numpy as np
    from PIL import Image
    im = Image.open(f).convert("RGBA"); im = im.resize((im.size[0], round(im.size[1] / math.cos(TILT))), Image.LANCZOS)
    a = np.asarray(im).astype(np.float32); h, w = a.shape[:2]; m = 0.10
    ex = np.clip(np.minimum(np.arange(w) + 0.5, w - 0.5 - np.arange(w)) / (m * w), 0, 1); ey = np.clip(np.minimum(np.arange(h) + 0.5, h - 0.5 - np.arange(h)) / (m * h), 0, 1)
    e = ex[None, :] * ey[:, None]; e = e * e * (3 - 2 * e); al = a[..., 3] / 255
    al = np.where(al < 0.97, np.clip((al - 0.02) / 0.98, 0, 1) * e, al); a[..., 3] = al * 255; a[al <= 0] = 0
    Image.fromarray(np.clip(a + 0.5, 0, 255).astype(np.uint8)).save(f)


FL = 9                                   # the flutes: a knob looks the same again after 360 / 9 = 40 degrees, so STEPS pictures turn it
STEPS = 10

def fluted(s, R, H, mats, turn, wide):
    """the knob: a round foot, a fluted body leaning in, a rounded shoulder, the cream cap let into its top"""
    N = 360
    rows = [(1.00, 0.00, 0, 0), (1.00, 0.055, 0, 0), (0.985, 0.075, 0, 0), (0.945, 0.085, 0, 0), (0.935, 0.10, 0.35, 0), (0.93, 0.16, 0.9, 0), (0.905, 0.45, 1, 0), (0.875, 0.80, 1, 0),
            (0.865, 0.895, 1, 0), (0.85, 0.945, 1, 0), (0.82, 0.978, 0.9, 0), (0.78, 0.992, 0.7, 0), (0.72, 0.997, 0.35, 0), (wide + 0.035, 1.0, 0, 0), (wide + 0.022, 0.995, 0, 0), (wide + 0.015, 0.975, 0, 0),
            (wide, 0.975, 0, 1), (wide - 0.002, 1.000, 0, 1), (wide - 0.012, 1.016, 0, 1), (wide - 0.035, 1.026, 0, 1), (wide * 0.75, 1.036, 0, 1), (wide * 0.4, 1.042, 0, 1), (0.0005, 1.044, 0, 1)]
    v, f, mi = [], [], []
    for r, z, k, _ in rows:
        for i in range(N):
            a = 2 * math.pi * i / N; q = 0.5 - 0.5 * math.cos(FL * a)
            rr = R * (r - 0.078 * k * (q ** 0.85)); b = a + turn; v.append((rr * math.cos(b), rr * math.sin(b), z * H))
    for k in range(len(rows) - 1):
        for i in range(N):
            j = (i + 1) % N; f.append((k * N + i, k * N + j, (k + 1) * N + j, (k + 1) * N + i)); mi.append(rows[k + 1][3])
    me = bpy.data.meshes.new("k"); me.from_pydata(v, [], f)
    for m in mats: me.materials.append(m)
    for i, p in enumerate(me.polygons): p.material_index = mi[i]; p.use_smooth = True
    me.update(); o = bpy.data.objects.new("k", me); s.collection.objects.link(o)
    try: me.set_sharp_from_angle(angle=math.radians(50))
    except Exception: pass
    return o

def knob_mats():
    return [mat("abs", (0.0040, 0.0040, 0.0044), 0.27, 0.0, 0.42, bump=0.05, bscale=1.6, rvar=0.05), mat("cream", (0.62, 0.59, 0.535), 0.36, 0.0, 0.45, bump=0.02, bscale=0.7, rvar=0.05)]

def knob(name, R, H, wide, ppu, step):
    s = reset(); s.cycles.seed = 5; table(s, False); fluted(s, R, H, knob_mats(), math.radians(90 - 40.0 * step / STEPS), wide)
    camera(s, R * 3.0, R * 3.0, 0, 0, ppu); render(s, name)

def button(s, col):
    lathe(s, [(16.6, 0.02, 0), (15.6, 0.06, 0), (0.001, 0.06, 0)], [mat("gap", (0.002, 0.002, 0.002), 0.8)], 128)
    H = 7.0; e = [(15.0, 0.0, 0), (15.0, H - 2.0, 0)] + [(15.0 - 2.0 + 2.0 * math.cos(a * math.pi / 16), H - 2.0 + 2.0 * math.sin(a * math.pi / 16), 0) for a in range(1, 7)]
    r1, z1 = e[-1][0], e[-1][1]
    e += [(r1 * (1 - k / 10), z1 + 1.1 * (1 - (1 - k / 10) ** 2), 0) for k in range(1, 10)] + [(0.001, z1 + 1.1, 0)]
    return lathe(s, e, [mat("cap", col, 0.38, 0.0, 0.5, bump=0.06, bscale=2.2, rvar=0.06)], 160)

def key(name, col, ppu):
    s = reset(); s.cycles.seed = 9; table(s, False); button(s, col); camera(s, 46, 46, 0, 0, ppu); render(s, name)

def led(name, on, ppu):
    s = reset(); table(s, False)
    lathe(s, [(6.6, 0.0, 0), (6.5, 0.5, 0), (5.9, 0.6, 0), (5.6, 0.1, 0), (0.001, 0.1, 0)], [mat("ring", (0.02, 0.02, 0.02), 0.4)], 96)
    m = mat("lens", (0.16, 0.175, 0.15) if not on else (0.55, 0.95, 0.25), 0.22, 0.0, 0.6, emit=(0.22, 0.80, 0.03) if on else None, power=0.75)
    lathe(s, [(5.3, 0.1, 0), (5.3, 0.6, 0)] + [(5.3 * math.cos(a * math.pi / 24), 0.6 + 2.0 * math.sin(a * math.pi / 24), 0) for a in range(1, 12)] + [(0.001, 2.6, 0)], [m], 96)
    camera(s, 24, 24, 0, 0, ppu); render(s, name)

def shadow(name, make, span, ppu):
    s = reset(); table(s, True); o = make(s); o.visible_camera = False
    for q in s.collection.objects:
        if q.type == "MESH" and not q.is_shadow_catcher: q.visible_camera = False
    camera(s, span, span, 0, 0, ppu); render(s, name)

S = (30.0, 33.0, 0.56); B = (60.0, 58.0, 0.565)
if "small" in WHAT:
    for i in range(STEPS): knob(f"small{i}", *S, PPU or 3.2, i)
if "big" in WHAT:
    for i in range(STEPS): knob(f"big{i}", *B, PPU or 2.4, i)
if "key" in WHAT:
    key("key", (0.0055, 0.0055, 0.006), PPU or 4); key("keygrey", (0.085, 0.088, 0.094), PPU or 4); key("keyred", (0.30, 0.010, 0.008), PPU or 4)
if "led" in WHAT:
    led("led0", False, PPU or 7); led("led1", True, PPU or 7)
if "shadow" in WHAT:
    shadow("shsmall", lambda s: fluted(s, S[0], S[1], knob_mats(), 0, S[2]), S[0] * 6.4, PPU or 1.2)
    shadow("shbig", lambda s: fluted(s, B[0], B[1], knob_mats(), 0, B[2]), B[0] * 6.0, PPU or 0.8)
    shadow("shkey", lambda s: button(s, (0.02, 0.02, 0.02)), 84, PPU or 2)
if "test" in WHAT:
    knob("small0", *S, 6, 0); knob("big3", *B, 4, 3); key("key", (0.0055, 0.0055, 0.006), 8); key("keygrey", (0.085, 0.088, 0.094), 8); led("led1", True, 12); led("led0", False, 12)
    shadow("shsmall", lambda s: fluted(s, S[0], S[1], knob_mats(), 0, S[2]), S[0] * 6.4, 2.5)
