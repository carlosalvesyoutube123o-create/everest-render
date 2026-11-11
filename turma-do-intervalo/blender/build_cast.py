# Blender 4.x — procedural character/blockout generator for Turma do Intervalo
# Run: blender -b -P turma-do-intervalo/blender/build_cast.py
import bpy, math
from mathutils import Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
for m in list(bpy.data.materials): bpy.data.materials.remove(m)

def mat(name, color, rough=0.72):
    m=bpy.data.materials.new(name); m.diffuse_color=(*color,1); m.use_nodes=True
    m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value=(*color,1)
    m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value=rough
    return m

navy=mat("Uniforme azul-marinho",(0.035,0.09,0.23)); white=mat("Camisa branca",(0.88,0.92,1))
skin1=mat("Pele caramelo",(0.58,0.32,0.19)); skin2=mat("Pele clara",(0.86,0.62,0.43))
skin3=mat("Pele escura",(0.28,0.13,0.08)); hair1=mat("Cabelo castanho",(0.055,0.025,0.018))
hair2=mat("Cabelo preto",(0.012,0.012,0.018)); hair3=mat("Cabelo ruivo",(0.55,0.055,0.018))
purple=mat("Acessório lilás",(0.55,0.25,0.8)); green=mat("Acessório verde",(0.08,0.42,0.18))
yellow=mat("Tênis amarelos",(1.0,0.58,0.02)); floor=mat("Piso da escola",(0.48,0.52,0.57))
wall=mat("Parede clara",(0.78,0.82,0.86)); board=mat("Quadro verde",(0.025,0.16,0.12))
deskmat=mat("Carteiras",(0.38,0.22,0.12)); black=mat("Olhos",(0.008,0.008,0.01))

def cube(name, loc, scale, material, bevel=0.04):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc); o=bpy.context.object; o.name=name
    o.dimensions=scale; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if material:o.data.materials.append(material)
    if bevel:
        mod=o.modifiers.new("Arestas suaves","BEVEL"); mod.width=bevel; mod.segments=2
        o.modifiers.new("Normais","WEIGHTED_NORMAL")
    return o

def character(name,x,y,skin,hair,accent,shirt=white,teacher=False):
    # Distinctive silhouettes/accessories per cast member; all body parts remain parented to a named empty.
    root=bpy.data.objects.new(name,None); bpy.context.collection.objects.link(root); root.location=(x,y,0)
    def part(n,loc,sc,ma,b=.035):
        o=cube(name+" | "+n,(x+loc[0],y+loc[1],loc[2]),sc,ma,b); o.parent=root; return o
    part("calças",(0,0,0.55),(0.52,0.34,0.58),navy)
    part("camisa",(0,0,1.18),(0.62,0.38,0.68),shirt)
    part("cabeça",(0,-0.015,1.88),(0.56,0.48,0.58),skin)
    part("cabelo",(0,0.015,2.18),(0.60,0.50,0.22),hair)
    part("olho esquerdo",(-0.13,-0.26,1.94),(0.055,0.025,0.07),black,0.01)
    part("olho direito",(0.13,-0.26,1.94),(0.055,0.025,0.07),black,0.01)
    part("braço esquerdo",(-0.40,0,1.20),(0.20,0.28,0.65),skin)
    part("braço direito",(0.40,0,1.20),(0.20,0.28,0.65),skin)
    part("perna esquerda",(-0.15,0,0.18),(0.22,0.30,0.48),navy)
    part("perna direita",(0.15,0,0.18),(0.22,0.30,0.48),navy)
    part("detalhe único",(0,-0.25,1.38),(0.18,0.035,0.12),accent,0.015)
    # accessory placed above/aside head varies by character
    if accent==purple: part("fone esquerdo",(-0.33,0,1.91),(0.10,0.16,0.35),purple)
    if accent==green: part("boné",(0,0,2.34),(0.62,0.52,0.10),green)
    if accent==yellow:
        part("tênis esquerdo",(-0.15,-0.08,-0.07),(0.28,0.40,0.14),yellow)
        part("tênis direito",(0.15,-0.08,-0.07),(0.28,0.40,0.14),yellow)
    return root

# School classroom blockout
cube("Piso",(0,0,-0.18),(15,12,0.25),floor,0.02)
cube("Parede fundo",(0,5.7,2.5),(15,0.25,5),wall,0.02)
cube("Quadro",(0,5.52,3.0),(5.2,0.08,1.7),board,0.04)
# desks
for row in range(2):
    for col in range(4):
        xx=-4.2+col*2.8; yy=1.0-row*2.2
        cube("Carteira",(xx,yy,0.9),(1.25,0.75,0.12),deskmat)
        cube("Pé carteira",(xx,yy,0.48),(0.10,0.10,0.82),navy,0.01)

# Cast: Lucas, Biel, Júlia, Kauan, Mariana, Pedro, Ryan, Duda, Samuel, Professora Márcia
cast=[
 ("Lucas",-4.3,-1.0,skin1,hair1,navy,white),
 ("Biel",-1.5,-1.0,skin2,hair1,yellow,white),
 ("Júlia",1.3,-1.0,skin3,hair2,purple,white),
 ("Kauan",4.1,-1.0,skin1,hair2,green,white),
 ("Mariana",-4.3,2.2,skin2,hair2,green,white),
 ("Pedro",-1.5,2.2,skin1,hair1,yellow,white),
 ("Ryan",1.3,2.2,skin2,hair3,green,white),
 ("Duda",4.1,2.2,skin3,hair2,purple,white),
 ("Samuel",-1.2,4.0,skin1,hair2,navy,white),
 ("Professora Márcia",1.3,4.0,skin2,hair1,navy,navy),
]
for item in cast: character(*item)

# Camera: vertical portrait master framing
bpy.ops.object.camera_add(location=(0,-13,7.0)); cam=bpy.context.object
target=Vector((0,1.0,1.1)); direction=target-cam.location
cam.rotation_euler=direction.to_track_quat('-Z','Y').to_euler(); cam.data.lens=45
bpy.context.scene.camera=cam

# Lighting/world
bpy.ops.object.light_add(type='AREA', location=(-5,-7,9)); key=bpy.context.object
key.data.energy=1700; key.data.shape='DISK'; key.data.size=7
bpy.ops.object.light_add(type='AREA', location=(6,2,6)); fill=bpy.context.object
fill.data.energy=900; fill.data.size=5
world=bpy.context.scene.world; world.color=(0.22,0.22,0.22)

scene=bpy.context.scene
scene.render.engine='BLENDER_EEVEE_NEXT'
scene.eevee.taa_render_samples=32
scene.render.resolution_x=1080; scene.render.resolution_y=1920; scene.render.resolution_percentage=50
scene.render.image_settings.file_format='PNG'
scene.render.filepath='//turma-do-intervalo-cast-preview.png'
scene.camera.data.lens=45
scene.view_settings.view_transform='Standard'
scene.render.film_transparent=False
# Save native editable scene; render a lightweight vertical cast/classroom preview.
bpy.ops.wm.save_as_mainfile(filepath='//turma-do-intervalo-blockout.blend')
bpy.ops.render.render(write_still=True)
