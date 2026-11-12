import bpy, math, os, random
from mathutils import Vector

# Casa na Árvore — Amazônia | 60s | 30 FPS | Blender 4.x
random.seed(12)
ROOT=os.path.dirname(os.path.abspath(__file__))
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
for datablocks in (bpy.data.materials, bpy.data.curves, bpy.data.meshes, bpy.data.cameras, bpy.data.lights):
    pass

def material(name, color, rough=0.82, emission=0.0):
    m=bpy.data.materials.new(name); m.diffuse_color=(*color,1); m.use_nodes=True
    bs=m.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Base Color"].default_value=(*color,1); bs.inputs["Roughness"].default_value=rough
    if emission:
        bs.inputs["Emission Color"].default_value=(*color,1); bs.inputs["Emission Strength"].default_value=emission
    return m
wood=material("Madeira quente",(0.34,0.16,0.065)); wood2=material("Madeira clara",(0.58,0.32,0.12))
bark=material("Casca da árvore",(0.20,0.085,0.035)); leaf=material("Folhas tropicais",(0.035,0.28,0.095))
leaf2=material("Folhas iluminadas",(0.12,0.43,0.12)); water=material("Rio amazônico",(0.025,0.24,0.28),0.24)
ground=material("Solo da floresta",(0.10,0.20,0.075)); skin=material("Pele do construtor",(0.62,0.36,0.21))
shirt=material("Camisa laranja",(0.95,0.25,0.045)); pants=material("Calça azul",(0.035,0.09,0.24))
roofmat=material("Cobertura de palha",(0.42,0.25,0.095)); glass=material("Luz da janela",(1.0,0.62,0.20),0.3,0.4)
dark=material("Detalhes escuros",(0.025,0.025,0.02))

def cube(name, loc, scale, mat, bevel=0.025):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc); o=bpy.context.object; o.name=name
    o.dimensions=scale; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:o.data.materials.append(mat)
    if bevel:
        mod=o.modifiers.new("Bordas suaves","BEVEL"); mod.width=bevel; mod.segments=2
        o.modifiers.new("Normais","WEIGHTED_NORMAL")
    return o
def cylinder(name, loc, radius, depth, mat, vertices=8, direction=None):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=loc)
    o=bpy.context.object; o.name=name
    if direction: o.rotation_euler=Vector(direction).to_track_quat('Z','Y').to_euler()
    if mat:o.data.materials.append(mat)
    return o
def ico(name, loc, scale, mat, subdivisions=1):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=subdivisions, radius=1, location=loc)
    o=bpy.context.object; o.name=name; o.scale=scale
    if mat:o.data.materials.append(mat)
    return o
def animate_pop(o, start, end, delay=0):
    final=o.scale.copy()
    o.scale=(0.001,0.001,0.001); o.keyframe_insert(data_path="scale",frame=max(1,int(start*30)+1))
    o.scale=final; o.keyframe_insert(data_path="scale",frame=int(end*30)+1)
    for fc in o.animation_data.action.fcurves:
        for kp in fc.keyframe_points: kp.interpolation='BACK' if kp.co.x==int(end*30)+1 else 'BEZIER'
def key_loc(o, keys):
    for sec,loc in keys:
        o.location=loc; o.keyframe_insert(data_path="location",frame=int(sec*30)+1)

# Jungle floor, winding river and distant forest
cube("Chão da floresta",(0,0,-0.35),(34,34,0.5),ground,0.08)
cube("Rio ao fundo",(0,10,-0.05),(30,3.2,0.08),water,0.08)
for i in range(34):
    x=random.uniform(-15,15); y=random.uniform(-14,15)
    if abs(y-10)<2.2: continue
    trunk=cylinder("Tronco distante",(x,y,1.2),random.uniform(.18,.32),2.4,bark)
    crown=ico("Copa distante",(x,y,3.0),(random.uniform(1.1,1.8),random.uniform(1.0,1.7),random.uniform(1.0,1.6)),leaf if i%2 else leaf2)
    for obj in (trunk,crown):
        obj.keyframe_insert(data_path="rotation_euler",frame=1)
        obj.rotation_euler.z+=0.035; obj.keyframe_insert(data_path="rotation_euler",frame=1800)

# Hero tree and branches
trunk=cylinder("Árvore gigante",(0,0,4.4),1.0,8.8,bark,12)
for angle in (0.2,2.0,4.1):
    branch=cylinder("Galho principal",(math.cos(angle)*1.1,math.sin(angle)*1.1,6.8),.34,4.0,bark,8,(math.cos(angle),math.sin(angle),.55))
for i in range(20):
    a=random.random()*math.tau; z=random.uniform(6.0,10.0); r=random.uniform(1.4,3.0)
    l=ico("Copa viva",(math.cos(a)*r,math.sin(a)*r,z),(random.uniform(.8,1.5),random.uniform(.8,1.5),random.uniform(.7,1.3)),leaf if i%3 else leaf2)
    l.rotation_euler=(random.random(),random.random(),random.random())
    l.keyframe_insert(data_path="rotation_euler",frame=1); l.rotation_euler.x+=.04; l.rotation_euler.y+=.035; l.keyframe_insert(data_path="rotation_euler",frame=1800)

# Build components appear in chronological order: platform, cabin, roof, ladder, railings, furniture
parts=[]
def part(name,loc,scale,mat,start,end):
    o=cube(name,loc,scale,mat); animate_pop(o,start,end); parts.append(o); return o
# platform frame and decking
for x in (-1.8,1.8):
    part("Viga estrutural",(x,0,5.25),(.22,4.7,.25),wood,8,9)
for y in (-2.15,2.15):
    part("Viga transversal",(0,y,5.25),(4.0,.22,.25),wood,9,10)
for i in range(9):
    x=-1.75+i*.44
    part("Tábua do piso",(x,0,5.43),(.39,4.1,.13),wood2,10+i*.18,12+i*.18)
# cabin frame and wall panels
for x in (-1.15,1.15):
    for y in (-.95,.95):
        part("Pilar da cabana",(x,y,6.55),(.16,.16,2.2),wood,16,18)
for z in (5.55,7.55):
    part("Travessa frontal",(0,-1.0,z),(2.5,.15,.14),wood,18,19)
    part("Travessa traseira",(0,1.0,z),(2.5,.15,.14),wood,18,19)
for x in (-1.2,1.2):
    part("Parede lateral",(x,0,6.55),(.12,1.95,1.9),wood2,20,22)
part("Parede do fundo",(0,.98,6.55),(2.4,.12,1.9),wood2,21,23)
# roof sloped panels
for side in (-1,1):
    roof=part("Água do telhado",(0,side*.55,7.72),(3.0,1.35,.16),roofmat,24,27)
    roof.rotation_euler.x=side*.42
# window glow and door
part("Janela iluminada",(0,-1.085,6.75),(.85,.035,.62),glass,26,28)
part("Porta",(0,-1.10,6.05),(.58,.07,1.05),wood,27,29)
# ladder with two rails and rungs
for x in (-.62,.62):
    rail=cylinder("Lateral da escada",(x,-2.9,2.8),.075,5.3,wood,8,(0,.45,1))
    animate_pop(rail,28,31)
for i in range(11):
    rung=cylinder("Degrau da escada",(0,-2.9+i*.19,.55+i*.42),.07,1.3,wood2,8,(1,0,0))
    animate_pop(rung,29+i*.22,32+i*.22)
# guard rails
for x in (-1.9,1.9):
    part("Corrimão lateral",(x,0,6.0),(.12,4.2,.12),wood,32,35)
    for y in (-1.7,-.6,.6,1.7): part("Balaústre",(x,y,5.75),(.10,.10,.55),wood2,33,35)
for y in (-2.0,2.0):
    part("Corrimão frente e trás",(0,y,6.0),(3.8,.12,.12),wood,34,36)
# interior furniture
part("Cama",(0,.25,5.75),(1.15,.65,.28),wood2,36,38)
part("Colchão",(0,.25,5.94),(1.12,.62,.12),glass,37,39)
part("Mesa",(0,-.55,6.0),(.65,.45,.12),wood,38,40)
part("Luminária",(0,-.55,6.38),(.18,.18,.45),glass,39,41)

# Blocky builder character with animated body and arms
root=bpy.data.objects.new("Construtor",None); bpy.context.collection.objects.link(root)
root.location=(0,-3.7,0)
def bodypart(name,loc,scale,mat):
    o=cube(name,loc,scale,mat); o.parent=root; return o
bodypart("Calças",(0,0,.65),(.55,.32,.75),pants)
bodypart("Tronco",(0,0,1.35),(.68,.38,.75),shirt)
bodypart("Cabeça",(0,0,1.95),(.55,.48,.55),skin)
bodypart("Cabelo",(0,.02,2.22),(.58,.5,.18),dark)
for x in (-.13,.13): bodypart("Olho",(x,-.245,2.0),(.055,.025,.07),dark)
armL=bodypart("Braço esquerdo",(-.43,0,1.38),(.19,.28,.72),skin)
armR=bodypart("Braço direito",(.43,0,1.38),(.19,.28,.72),skin)
for x in (-.16,.16): bodypart("Perna",(x,0,.18),(.22,.3,.4),pants)
key_loc(root,[(0,(0,-3.7,0)),(5,(0,-3.1,0)),(12,(0,-2.9,0)),(20,(0,-2.9,0)),(30,(0,-2.5,0)),(36,(0,-2.0,0)),(44,(0,-1.8,0)),(52,(0,-1.6,0)),(60,(0,-1.6,0))])
for arm in (armL,armR):
    for sec,rot in ((0,0),(8,.6),(13,-.45),(20,.55),(28,-.5),(36,.45),(44,-.4),(52,.35),(60,0)):
        arm.rotation_euler.x=rot; arm.keyframe_insert(data_path="rotation_euler",frame=int(sec*30)+1)

# Animated leaves/canopy sway and simple birds
for i in range(6):
    bird=ico("Ave distante",(random.uniform(-8,8),random.uniform(4,8),random.uniform(7,10)),(.13,.06,.07),dark)
    key_loc(bird,[(0,bird.location.copy()),(30,(bird.location.x+random.uniform(-2,2),bird.location.y,bird.location.z+.4)),(60,(bird.location.x+random.uniform(-4,4),bird.location.y,bird.location.z))])

# Camera and lighting
bpy.ops.object.camera_add(location=(9,-17,9)); cam=bpy.context.object; cam.data.lens=42
scene=bpy.context.scene; scene.camera=cam
def aim_camera(loc,target):
    cam.location=loc; cam.rotation_euler=(Vector(target)-cam.location).to_track_quat('-Z','Y').to_euler()
camera_keys=[
 (0,(9,-17,10),(0,0,4.8),38),(4,(5,-13,8),(0,0,5.2),43),
 (8,(7,-12,7),(0,0,5.8),48),(12,(4,-10,7),(0,0,5.4),50),
 (16,(6,-11,8),(0,0,6),48),(20,(4,-9,8),(0,0,6.3),50),
 (24,(5,-10,10),(0,0,6.7),46),(28,(7,-11,8),(0,-1,5.5),48),
 (32,(5,-10,7),(0,-1,5.6),50),(36,(4,-9,8),(0,0,6),48),
 (40,(3,-11,9),(0,0,6.4),44),(44,(7,-12,10),(0,0,6),43),
 (48,(8,-14,11),(0,0,5.7),40),(52,(9,-16,12),(0,0,5.5),38),
 (56,(6,-13,9),(0,0,5.8),42),(60,(9,-17,10),(0,0,4.8),38)]
for sec,loc,target,lens in camera_keys:
    aim_camera(loc,target); cam.data.lens=lens
    cam.keyframe_insert(data_path="location",frame=int(sec*30)+1)
    cam.keyframe_insert(data_path="rotation_euler",frame=int(sec*30)+1)
    cam.data.keyframe_insert(data_path="lens",frame=int(sec*30)+1)
bpy.ops.object.light_add(type='AREA',location=(-7,-9,14)); key=bpy.context.object
key.data.energy=2100; key.data.shape='DISK'; key.data.size=8
bpy.ops.object.light_add(type='AREA',location=(7,5,11)); fill=bpy.context.object
fill.data.energy=1300; fill.data.size=7
world=bpy.data.worlds.new("Céu amazônico") if not bpy.data.worlds else bpy.data.worlds[0]
scene.world=world; world.use_nodes=True; world.node_tree.nodes["Background"].inputs[0].default_value=(0.12,0.24,0.32,1)
world.node_tree.nodes["Background"].inputs[1].default_value=.65

scene.render.engine='BLENDER_EEVEE_NEXT'
scene.render.resolution_x=720; scene.render.resolution_y=1280; scene.render.resolution_percentage=100
scene.render.fps=30; scene.frame_start=1; scene.frame_end=1800
scene.render.image_settings.file_format='FFMPEG'; scene.render.ffmpeg.format='MPEG4'; scene.render.ffmpeg.codec='H264'
scene.render.ffmpeg.constant_rate_factor='MEDIUM'; scene.render.ffmpeg.ffmpeg_preset='GOOD'
scene.render.filepath=os.path.join(ROOT,"casa-arvore-amazonia-raw.mp4")
scene.view_settings.view_transform='Standard'
scene.view_settings.look='Medium High Contrast'
scene.render.image_settings.color_mode='RGB'
scene.eevee.taa_render_samples=16
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(ROOT,"casa-arvore-amazonia.blend"))
bpy.ops.render.render(animation=True)
