import bpy, math, sys
from mathutils import Vector
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
def mat(name,c):
 m=bpy.data.materials.new(name);m.diffuse_color=(*c,1);return m
skin=mat('Skin',(.65,.39,.22)); shirt=mat('Teal',(.025,.35,.42)); dark=mat('Dark',(.025,.04,.07)); wood=mat('Desk',(.24,.12,.06)); green=mat('Code',(.1,.95,.45)); wall=mat('Wall',(.08,.12,.2))
def cube(name,loc,scale,m):
 bpy.ops.mesh.primitive_cube_add(size=1,location=loc);o=bpy.context.object;o.name=name;o.dimensions=scale;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.data.materials.append(m);return o
cube('Floor',(0,0,-.15),(12,12,.3),wall)
cube('Back wall',(0,3,3),(12,.2,6),wall)
cube('Desk',(0,0,1.15),(3,1.3,.18),wood)
for x in [-1.25,1.25]:cube('Leg',(x,0,.55),(.18,.8,1.1),dark)
cube('Monitor',(0,.43,1.95),(1.8,.16,1.05),dark)
cube('Screen',(0,.335,1.95),(1.65,.025,.9),wall)
for i in range(7):
 cube('Code line',(-.7+(.45+(i%3)*.2)/2,.31,2.29-i*.1),(.45+(i%3)*.2,.025,.035),green)
cube('Stand',(0,.43,1.35),(.2,.2,.4),dark)
cube('Keyboard',(0,-.36,1.28),(1.2,.35,.06),dark)
cube('Body',(0,-1.15,1.25),(.65,.4,.75),shirt)
head=cube('Head',(0,-1.15,1.98),(.65,.65,.65),skin)
cube('Hair',(0,-1.15,2.28),(.67,.67,.15),dark)
for x in [-.2,.2]:cube('Leg',(x,-1.12,.55),(.27,.3,.7),dark)
for x in [-.47,.47]:
 a=cube('Arm',(x,-.91,1.36),(.23,.65,.23),shirt)
 a.keyframe_insert(data_path='location',frame=1);a.location.z+=.08;a.keyframe_insert(data_path='location',frame=15);a.location.z-=.08;a.keyframe_insert(data_path='location',frame=30)
 a.animation_data.action.fcurves[0].modifiers.new('CYCLES') if False else None
for loc,power,color in [((3,-3,5),900,(.45,.75,1)),((-3,1,4),1100,(1,.55,.25)),((0,0,5),500,(.6,1,.8))]:
 bpy.ops.object.light_add(type='AREA',location=loc);o=bpy.context.object;o.data.energy=power;o.data.color=color;o.data.shape='DISK';o.data.size=4;o.rotation_euler=(Vector((0,0,1.4))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(4,-5,3.3));cam=bpy.context.object
def pose(frame,loc):
 cam.location=loc;cam.rotation_euler=(Vector((0,-.25,1.4))-cam.location).to_track_quat('-Z','Y').to_euler();cam.keyframe_insert(data_path='location',frame=frame);cam.keyframe_insert(data_path='rotation_euler',frame=frame)
pose(1,(4,-5,3.3));pose(300,(3,-4.8,2.9))
s=bpy.context.scene;s.camera=cam;s.render.engine='BLENDER_EEVEE';s.render.resolution_x=540;s.render.resolution_y=960;s.render.resolution_percentage=100;s.render.fps=60;s.frame_start=1;s.frame_end=300
s.render.image_settings.file_format='PNG';s.render.filepath='//frames/frame_'
bpy.ops.render.render(animation=True)
