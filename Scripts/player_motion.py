"""Shared foot placement, gait timing and spell release for the Priston player rigs."""
from math import cos, sin, pi, sqrt, radians

import bpy
from player_clips import clips as timeline
from player_fit import finish_skin
from mathutils import Euler, Quaternion, Vector


def cm(x,y,z):
    return Vector((x*.01,y*.01,z*.01))


def export_player(hero,out,rig,body,objects):
    scene = bpy.context.scene
    finish_skin(hero,rig,body)
    # Forward pitch, shoulder rhythm, breath, cloth drag and ready crouch.
    pitch,rhythm,breath,drag,depth = {
        'SunwellMage':(0, .82,1.,1.,2.5), 'Knight':(-1,.69,.75,1.22,3.2),
        'CourtMage':(1,.91,.95,1.28,2.5), 'Archer':(3,1.12,.83,1.34,4.5),
        'Cleric':(-1,.74,.85,.7,2.3), 'Orc':(4,.96,1.62,.64,5.6),
        'Berserker':(6,1.16,1.34,.77,4.2)
    }[hero]
    mage = hero in ('SunwellMage','CourtMage')
    bpy.context.view_layer.objects.active = rig
    scene.render.fps = 30
    hips_base = rig.data.bones['pelvis'].head_local.copy()
    spread = 14 if hero in ('Orc','Berserker') else 11
    centre_y = 0 if hero=='SunwellMage' else hips_base.y*100
    turn_foot = dict(l=0,r={'SunwellMage':37,'Archer':29,'Knight':24}.get(hero,0))
    # The legs solve to a planted sole during stance. In swing the boot rolls
    # forward from the toe, folds under the body, then leads with the heel.
    rest = {b.name:b.head_local.copy() for b in rig.data.bones}
    axes = {b.name:b.matrix_local.to_quaternion() for b in rig.data.bones}
    soles = {}
    for side,s in [('l',1),('r',-1)]:
        vertices = [v.co-rest['foot_'+side] for v in body.data.vertices
                    if v.co.z<.085 and v.co.x*s>0 and abs(v.co.x)<.35 and any(body.vertex_groups[g.group].name=="foot_"+side and g.weight>.45 for g in v.groups)]
        soles[side] = vertices

    def rot(x=0,y=0,z=0):
        return Euler(tuple(map(radians,(x,y,z)))).to_quaternion()

    def smooth(x):
        x = min(1,max(0,x))
        return x*x*(3-2*x)

    def sample(keys,t):
        for (a,x),(b,y) in zip(keys,keys[1:]):
            if t<=b:
                return x+(y-x)*smooth((t-a)/(b-a))
        return keys[-1][1]

    def pose(name,t):
        sprint = name=='Sprint'
        run = name=='Run' or sprint
        basic = name in ('BasicA','BasicB')
        alt = name=='BasicB'
        ready = name=='Ready' or basic
        # Times in seconds. The original magical flight starts at .19, contact
        # accents land on .42. Poses settle before the next .72 repeat.
        sec = t*.8
        peak = .2 if mage or hero=='Archer' else .42
        lead = peak*(.62 if alt else .5)
        load = sample([(0,0),(lead,1),(peak,0)],sec) if basic else 0
        reach = sample([(0,0),(lead,0),(peak,1),(max(.45,peak+.04),.94),(.72,0)],sec) if basic else 0
        echo = sample([(0,0),(peak,0),(peak+.105,1),(.76,0)],sec) if basic else 0
        flinch = sample([(0,0),(.17,1),(.33,.82),(.72,-.15),(1,0)],t) if name=='React' else 0
        rise = sample([(0,1),(.2,1),(.77,-.05),(1,0)],t) if name=='Recover' else 0
        # Shoulder arc and distribution over the supporting leg, in model space.
        arc,transfer,dip = {
            'SunwellMage':(16,5,4),'CourtMage':(21,5,4),'Knight':(-24,7,5),
            'Archer':(23,4,3),'Cleric':(-14,4,4),'Orc':(31,9,7),'Berserker':(-32,8,6)
        }[hero]
        sign = -1 if alt else 1
        accent = reach-.88*load
        turn_body = -arc*sign*accent
        brace = (1 if ready else 0)
        energy = (1.26 if sprint else 1)*rhythm
        travel = run or name=='Walk'
        cast = name=='Cast'
        a = t*2*pi
        wave = sin(a)
        swing = cos(a) if travel else 0
        breathe = (wave+.18*sin(2*a))*breath if name in ('Idle','Ready') else 0
        draw = sample([(0,0),(.16,1),(.32,0)],t) if cast else 0
        throw = sample([(0,0),(.12,0),(.355,1),(.49,.95),(.95,0)],t) if cast else 0
        hips = rest['pelvis'].copy()
        if travel:
            hips += cm((2.05+.32*breath)*wave, centre_y-hips_base.y*100,
                       (-8-4.3*sin(2*a)) if sprint else (-6-3.6*sin(2*a)) if run else -4.6-1.7*cos(2*a))
        else:
            hips += cm(.55*breathe,-1.5*throw,-.6+.32*breathe-1.1*draw)
            hips += cm(sign*(.52*transfer*accent)+2.4*flinch,-transfer*accent+2*flinch+3*rise,
                       -depth*brace-dip*load-(.26 if mage else .57)*dip*reach-2.3*flinch-14*rise)
        belt = rot(0,2*wave if travel else -1.8*accent*sign,-4*swing+.45*turn_body)
        def foot(side,s):
            if not travel:
                return rest['foot_'+side],Quaternion()
            p = (t+(0 if s==1 else .5))%1
            stance = .25 if sprint else .29 if run else .54
            speed = 481.25*16/30 if sprint else 385*19/30 if run else 190*24/30
            step = speed*stance
            if p<stance:
                u = p/stance
                forward = step*(.5-u)
                angle = sample([(0,-9),(.22,0),(.59,0),(1,38 if run else 26)],u)
                lift = 0
            else:
                u = (p-stance)/(1-stance)
                forward = sample([(0,-step*.5),(.19,-55 if run else -45),
                                  (.51,-13 if run else 0),(.88,step*.5+4),(1,step*.5)],u)
                angle = sample([(0,38 if run else 26),(.23,63 if run else 34),
                                (.64,3),(.9,-11),(1,-9)],u)
                lift = sample([(0,0),(.28,30 if sprint else 22 if run else 6),(.68,10 if run else 5),(1,0)],u)
            q = rot(angle,0,0) @ rot(0,0,turn_foot[side])
            ground = -min((q@v).z for v in soles[side])
            return cm(hips_base.x*100+spread*s,-forward+centre_y,100*ground+lift),q
        targets = {side:foot(side,s) for side,s in [('l',1),('r',-1)]}
        for side,(ankle,q) in targets.items():
            offset = belt@(rest['thigh_'+side]-rest['pelvis'])
            delta = ankle-hips-offset
            max_leg = sum(rig.data.bones[n+side].length for n in ['thigh_','shin_'])-.00045
            hips.z = min(hips.z,ankle.z-offset.z+sqrt(max(.1,max_leg**2-delta.x**2-delta.y**2)))
        # Desired model-space rotations, converted into parent-relative keys below.
        rotation = {'root':Quaternion(),'pelvis':belt}
        for side,(ankle,q) in targets.items():
            thigh,shin,boot = [n+side for n in ('thigh_','shin_','foot_')]
            hip = hips+belt@(rest[thigh]-rest['pelvis'])
            ray = ankle-hip
            n = ray.normalized()
            pole = Vector((.08 if side=='l' else -.18,-1,0))
            pole = (pole-n*pole.dot(n)).normalized()
            h,k = rest[shin]-rest[thigh],rest[boot]-rest[shin]
            along = (h.length_squared-k.length_squared+ray.length_squared)/(2*ray.length)
            knee = hip+n*along+pole*sqrt(max(0,h.length_squared-along**2))
            rotation[thigh] = h.rotation_difference(knee-hip)
            rotation[shin] = k.rotation_difference(ankle-knee)
            rotation[boot] = q
        lean = (10 if run else 3 if travel else 0)+breathe-4*draw+5*throw
        turn = (6 if run else 4)*swing-9*draw+13*throw
        if not cast:
            lean += pitch + 6*sprint + 3*brace + (3 if mage else 8)*reach - 4*load - 11*flinch + 24*rise
            turn = turn*energy+turn_body + 9*flinch - 8*rise + (1.7*breathe if not travel else 0)
        rotation['spine'] = rot(lean*.52,0,turn*.36)
        rotation['chest'] = rot(lean,-1.5*wave if travel else 0,turn)
        rotation['head'] = rot(lean*.22+.8*breathe,-.4*wave,turn*.18+2*breathe)
        if not cast:
            glance = (6 if hero=='Archer' else 3.2)*sin(a)*(.5-.5*cos(a)) if name=='Idle' else 0
            rotation['head'] = rot(.23*lean+.82*breathe+3*load-6*flinch+12*rise,-.7*wave+6*flinch,
                                   .23*turn+glance-.65*wave)
        trail = (18 if sprint else 12 if run else 6 if travel else 1.3)*(1 if cast else drag)
        trail += 5*echo+3*load
        rotation['cloak'] = rot(trail*.44,1.4*wave,turn*.3)
        rotation['hem'] = rot(trail+(.19*trail+1)*sin(2*a-.8),-2*wave,turn*.42)
        rotation['upperarm_r'] = rot(-(19 if run else 13)*swing+12*throw,6+4*throw,turn)
        rotation['lowerarm_r'] = rot(-(19 if run else 14)*swing-(26 if run else 6 if travel else 0)+breathe-16*draw,6,turn)
        rotation['hand_r'] = rotation['lowerarm_r']@rot(-2+3*wave)
        rotation['upperarm_l'] = rot((13 if run else 8)*swing+2*breathe+12*draw-55*throw,-8*draw,turn*.42)
        rotation['lowerarm_l'] = rot(-3*breathe-7*swing-29*draw+12*throw,0,turn-21*throw)
        rotation['hand_l'] = rot(-3*breathe-6*swing-16*draw+5*throw,0,-11*throw)
        if hero!='SunwellMage':
            # A long robe, a satchel or a rigid side attachment limits the swing.
            amplitude = 7 if hero in ('Knight','Berserker','Cleric') else 15
            for side,sign in [('r',-1),('l',1)]:
                active = side=='l'
                gesture = 1 if active else -.24
                extension = {'Knight':10,'Cleric':25,'Archer':32,'Orc':37}.get(hero,48)*throw
                arm = amplitude*swing*sign + breathe*1.4
                elbow = arm-(12 if run else 4 if travel else 0)
                rotation['upperarm_'+side] = rot(arm+gesture*(8*draw-extension),-sign*2,turn*.46)
                rotation['lowerarm_'+side] = rot(elbow-gesture*((7 if hero=='Knight' else 19)*draw+extension*1.45),-sign*2,turn*.38)
                rotation['hand_'+side] = rotation['lowerarm_'+side]
                if hero=='Knight':
                    rotation['hand_'+side] = rot(arm-extension*.5 if active else arm-24,0,turn*.25)
        if not cast:
            # Independent arcs, counter-motion and wrist timing. Keep the solid
            # props on their hand transforms, with smaller swing on the guard side.
            swing_l,swing_r = {
                'SunwellMage':(8,19),'CourtMage':(15,18),'Knight':(7,10),
                'Archer':(10,17),'Cleric':(12,9),'Orc':(19,17),'Berserker':(19,8)
            }[hero]
            for side,d,amp in [('l',1,swing_l),('r',-1,swing_r)]:
                left = side=='l'
                arm = d*amp*energy*(.77*cos(a)+.23*cos(a-.55)) if travel else 1.55*breathe
                elbow = arm-(24 if sprint else 16 if run else 5 if travel else 0)+2*breathe
                away = -d*(3+brace*3+rise*5)
                yaw = .62*turn
                wrist = 0
                v = reach*(1 if not alt else .8)
                if hero=='SunwellMage' and left:
                    elbow = -2*breathe-6*swing -17*load+15*reach
                    arm += -9*brace+12*load-(41 if alt else 51)*reach
                    away += (-14 if alt else 4)*reach
                    yaw = -9*reach+6*load
                    wrist = -10*load+8*echo
                elif hero=='CourtMage' and left:
                    arm += -16*brace+8*load-46*v
                    elbow += -31*brace-33*load-64*v
                    away -= 13*reach*alt
                    yaw = -.18*turn
                elif mage:
                    arm += -8*brace-18*load+(11-24*alt)*reach
                    elbow += -15*brace-32*load+(7-31*alt)*reach
                elif hero=='Knight':
                    if left:
                        arm += -9*brace-18*load+7*reach
                        elbow += -14*brace-15*load+6*reach
                        away -= 8*reach
                        yaw = .22*turn
                        wrist = -elbow*.55
                    else:
                        arm += -5-12*brace+24*load-37*v
                        elbow += -9-25*brace-14*load-35*v+12*echo
                        away += 13*load+6*v
                        wrist = -6-27*load+24*echo-8*alt*reach
                elif hero=='Archer':
                    if left:
                        arm += -26*brace-30*load-39*v
                        elbow += -34*brace-32*load-44*v
                        yaw = -5*reach
                        wrist = -arm*.73
                    else:
                        arm += -11*brace-14*load+22*reach
                        elbow += -42*brace-64*load-42*reach+27*echo
                        away += 23*load+17*reach
                elif hero=='Cleric':
                    arm += -10*brace-19*load-(22 if left else 42)*v
                    elbow += -18*brace-42*load-(36 if left else 52)*v
                    away += d*(6*load-(6+11*alt)*v)
                    wrist = 16*echo if left else -elbow*.38
                elif hero=='Orc':
                    strong = left!=alt
                    arm += -13*brace+(25 if strong else -21)*load+(-62 if strong else 18)*reach
                    elbow += -21*brace-(27 if strong else 35)*load+(-57 if strong else 9)*reach+12*echo
                    away -= d*(17*load+6*reach)
                elif hero=='Berserker':
                    arm += -9*brace+(-32 if left else 18)*load+(24 if left else -46)*v
                    elbow += -17*brace+(-53 if left else -22)*load+(13 if left else -39)*v
                    away -= d*(19*load+10*v)
                    wrist = 0 if left else -elbow*.44+20*echo
                arm += 8*flinch-24*rise
                elbow += -16*flinch-18*rise
                rotation['upperarm_'+side] = rot(arm,away,yaw)
                rotation['lowerarm_'+side] = rot(elbow,away*.68,yaw)
                rotation['hand_'+side] = rot(elbow+wrist,away*.68,yaw)
        rotation['waystone'] = rot(10*wave,12*throw,-40*wave)
        rotation['meridian'] = rot(24*wave+55*throw,12*wave,26*wave+90*throw)
        if hero!='SunwellMage':
            rotation['waystone'] = rotation['hand_l']
            rotation['meridian'] = rotation['hand_l']
        for b in rig.pose.bones:
            n = b.name
            parent = rotation[b.parent.name] if b.parent else Quaternion()
            axis = axes[n]
            b.rotation_quaternion = (axis.inverted()@parent.inverted()@rotation[n]@axis).normalized()
            b.keyframe_insert(data_path='rotation_quaternion')
            if n in ('pelvis','waystone'):
                shift = hips-rest[n] if n=='pelvis' else cm(0,0,1.65*wave+3*throw)
                b.location = axis.inverted()@parent.inverted()@shift
                b.keyframe_insert(data_path='location')

    clips = list(timeline.items())
    scene.frame_start = 0
    for label,end in clips:
        if rig.animation_data:
            rig.animation_data.action = None
        scene.frame_end = end
        for frame in range(end+1):
            scene.frame_set(frame)
            pose(label,frame/end)
        action = rig.animation_data.action
        action.name = label
        action.use_fake_user = True

    def play(label,end):
        rig.animation_data.action = bpy.data.actions[label]
        scene.frame_end = end
        scene.frame_set(0)

    play(*clips[0])
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(hero+'_Rigged.blend')))
    bpy.ops.export_scene.gltf(filepath=str(out/(hero+'_Rigged.glb')),use_selection=True,
        export_format='GLB',export_animation_mode='ACTIONS',export_rest_position_armature=True)

    # Collapse the accessory surfaces to one vertex-coloured draw per material in UE.
    trim = bpy.data.materials.new('Inlay')
    stone = bpy.data.materials.new('Crystal')
    for obj in objects:
        if obj==body:
            for mat,label in zip(obj.data.materials,('Leather','Skin','Wool','Boots') if hero=='SunwellMage' else ('Garb',)):
                mat.name = label
        else:
            mesh = obj.data
            colours = mesh.color_attributes.new(name='Tint',type='BYTE_COLOR',domain='CORNER')
            for f in mesh.polygons:
                dye = mesh.materials[f.material_index]
                bsdf = dye.node_tree.nodes.get('Principled BSDF') if dye.node_tree else None
                for idx in f.loop_indices:
                    colours.data[idx].color = bsdf.inputs['Base Color'].default_value if bsdf else dye.diffuse_color
            mesh.materials.clear()
            mesh.materials.append(stone if obj.name=='Waystone' else trim)
    bpy.context.view_layer.objects.active = body
    rig.select_set(False)
    bpy.ops.object.join()
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)

    # A single 30 Hz strip avoids per-clip import settings drifting between characters.
    # The runtime samples only within the inclusive ranges, never across boundaries.
    rig.animation_data.action = None
    scene.frame_end = sum(count+1 for _,count in clips)-1
    start = 0
    for label,end in clips:
        for i in range(end+1):
            scene.frame_set(start+i)
            pose(label,i/end)
        start += end+1
    scene.frame_set(0)
    rig.animation_data.action.name = 'A_'+hero
    # Unreal drops an FBX node literally named Armature, including the metre
    # to centimetre transform on its animation. Keep the scaled parent.
    rig.name = 'PlayerRoot'
    bpy.ops.export_scene.fbx(filepath=str(out/('SK_'+hero+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},add_leaf_bones=False,mesh_smooth_type='FACE',
        bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0,
        axis_forward='-Y',axis_up='Z',path_mode='STRIP')
