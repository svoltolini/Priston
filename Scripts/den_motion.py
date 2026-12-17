"""Windbell v2. Open one checkpointed Blender master and supply an output directory.
Rest axes are kept intact. World space directions and distances are in model cm.
"""
import sys,json
from pathlib import Path
from math import pi,sin,cos,sqrt,radians
import bpy,numpy as np
from mathutils import Vector,Euler,Quaternion
sys.path.insert(0,str(Path(__file__).resolve().parent))
from den_layout import clips,profiles,contact,end

scene=bpy.context.scene
out=Path(sys.argv[sys.argv.index('--')+1])
out.mkdir(parents=True,exist_ok=True)
name=Path(bpy.data.filepath).stem
assert (out/(name+'.blend')).resolve()!=Path(bpy.data.filepath).resolve()
walk,run,angle,period,reach,anchor=profiles[name]
kind=list(profiles).index(name)+1
wyrm=kind==9
thief=kind==10
knave=kind==1
rig,=[o for o in scene.objects if o.type=='ARMATURE']
mesh,=[o for o in scene.objects if o.type=='MESH' and o.find_armature()==rig]
bones=rig.data.bones
rest={b.name:b.head_local*100 for b in bones}
axes={b.name:b.matrix_local.to_quaternion() for b in bones}
names=list(rest)
assert anchor in names
V=Vector
def rot(x=0,y=0,z=0):
    return Euler(tuple(map(radians,(x,y,z)))).to_quaternion()
def smooth(x):
    x=min(1.,max(0.,x))
    return x*x*(3-2*x)
def pulse(t,a,b,c):
    return smooth((t-a)/(b-a))-smooth((t-b)/(c-b))

# Keep a compact planted sole and avoid dragging sleeves, ears and the brow
# through the torso. Shape narrow toes and shoulders with a tapered profile.
def dress():
    groups=mesh.vertex_groups
    xyz=np.array([v.co[:] for v in mesh.data.vertices])*100
    vnames=[g.name for g in groups]
    weights=np.zeros((len(xyz),len(groups)))
    for vertex in mesh.data.vertices:
        for g in vertex.groups: weights[vertex.index,g.group]=g.weight
    primary=np.array(vnames)[weights.argmax(1)]
    soles={}
    for foot in names:
        if 'Foot' not in foot or 'Toe' in foot: continue
        part=primary==foot
        if thief: part|=np.char.startswith(primary,foot[:-4]+'Toe')
        soles[foot]=float(xyz[part,2].min())
        for idx in np.flatnonzero(part & (xyz[:,2]<soles[foot]+3.1)):
            weights[idx,:]=0
            weights[idx,vnames.index(foot)]=1
    # Pin low tail sections to the closest link. The side of the folded tail
    # has vertices close to the hind paw that were spread along three bones.
    if wyrm:
        # Resolve folded wing tips and rear toes that overlap the tail in plan.
        for idx,(x,y,z) in enumerate(xyz):
            if z>22: continue
            if x<-28 or (x>42 and y<10):
                weights[idx,:]=0
                weights[idx,vnames.index('TipR' if x<0 else 'TipL')]=1.
            elif 8<y<30 and abs(x)<22 and z<7:
                weights[idx,:]=0
                weights[idx,vnames.index('HindFootR' if x<0 else 'HindFootL')]=1.
        primary=np.array(vnames)[weights.argmax(1)]
        for i in np.flatnonzero(np.char.startswith(primary,'Tail')):
            p=V(xyz[i])
            if p.z>17: continue
            distances=[]
            for j in range(4):
                b=bones['Tail'+str(j)]
                delta=b.tail_local*100-rest[b.name]
                q=p-rest[b.name]
                distances.append((q-delta*min(1,max(0,q.dot(delta)/delta.length_squared))).length)
            att=np.exp(-.48*np.array(distances))
            weights[i,:]=0
            for j,w in enumerate(att/att.sum()): weights[i,vnames.index('Tail'+str(j))]=w
    if kind in (6,7):
        # Free the tapered end of the tail and the apron from the shins.
        for i,(x,y,z) in enumerate(xyz):
            if kind==7 and x>25 and y>7 and z<28:
                weights[i,:]=0
                weights[i,vnames.index('Tail2')]=1
            elif kind==7 and abs(x)<7 and y<-6 and 11<z<28:
                weights[i,:]=0
                weights[i,vnames.index('Hips')]=1
            elif kind==6 and y>22 and z<31:
                weights[i,:]=0
                weights[i,vnames.index('Tail2' if y>39 else 'Tail1')]=1
        primary=np.array(vnames)[weights.argmax(1)]
    if not (thief or knave):
        edges=np.array([e.vertices[:] for e in mesh.data.edges])
        neighbours=[[] for _ in xyz]
        for a,b in edges:
            neighbours[a].append(b)
            neighbours[b].append(a)
        def island(mask,seed):
            start=np.linalg.norm(xyz-seed,axis=1)+10000*~mask
            active=mask.copy()
            queue=[int(start.argmin())]
            active[queue[0]]=False
            for i in queue:
                for j in neighbours[i]:
                    if active[j]:
                        active[j]=False
                        queue.append(j)
            return np.array(queue)
        x,y,z=xyz.T
        if wyrm:
            for sign,label in [(-1,'R'),(1,'L')]:
                for part in ('Hind','Front'):
                    leg=part+'Foot'+label
                    idx=island(z<23,rest[leg])
                    weights[idx,:]=0
                    f=np.clip((10-z[idx])*.22,0,1)
                    weights[idx,vnames.index(leg)]=f
                    upper=np.clip((z[idx]-11)/9,0,1) if part=='Hind' else np.clip((z[idx]-17)/7,0,1)
                    weights[idx,vnames.index(part+'Shin'+label)]=(1-f)*(1-upper)
                    weights[idx,vnames.index(part+label)]=upper
        elif kind in (2,3,6,7,8):
            for sign,label in [(-1,'R'),(1,'L')]:
                boundary=2 if kind==7 else 10
                mask=(x*sign>boundary)&(z<(56 if kind==7 else 58))
                seed=rest['Hand'+label]
                if kind==7: seed=(-22,12,32) if sign<0 else (17,-19,44)
                idx=island(mask,seed)
                if kind==6 and sign<0: idx=island(mask,(-25,-23,33))
                # Keep a continuous cuff on each hand across UV islands.
                if len(idx)>65 and (z[idx].min()>8 or kind==7 and len(idx)<2700):
                    weights[idx,:]=0
                    level=44 if kind==7 else rest['Hand'+label].z
                    t=np.clip((z[idx]-level+1)/10,0,1)
                    if kind==7:
                        t*=np.clip((19-abs(y[idx]))/9,0,1)
                    if kind==2: t*=np.clip((14-abs(y[idx]))/7,0,1)
                    if kind==6 and sign<0: t*=0
                    weights[idx,vnames.index('Hand'+label)]=1-t
                    weights[idx,vnames.index('Fore'+label)]=t
                if kind==7:
                    body=island(mask,rest['Foot'+label])
                    for j in body:
                        a,b,c=xyz[j]
                        if a>12 and b>5 and c>6:
                            weights[j,:]=0
                            u=smooth((a-13)/21)
                            weights[j,vnames.index('Tail1')]=1-u
                            weights[j,vnames.index('Tail2')]=u
                        elif c>7:
                            weights[j,:]=0
                            knee=smooth((c-14)/16)
                            skirt=smooth((c-25)/13)
                            weights[j,vnames.index('Shin'+label)]=1-knee
                            weights[j,vnames.index('Thigh'+label)]=knee*(1-skirt)
                            weights[j,vnames.index('Hips')]=knee*skirt
        # Smooth only along connected edges. A joint near a different shell
        # cannot pull it towards itself. Preserve locked soles and painted trim.
        src,dst=np.concatenate((edges,edges[:,::-1])).T
        count=np.bincount(src,minlength=len(xyz))
        mobile=(z>4)&(count>0)&(z<rest['Head'].z+3)
        for _ in range(9):
            w=np.stack([np.bincount(src,weights[dst,j],minlength=len(xyz))
                        for j in range(weights.shape[1])],axis=1)
            weights[mobile]=weights[mobile]*.46+w[mobile]*.54/count[mobile,None]
        primary=np.array(vnames)[weights.argmax(1)]
        for foot in soles:
            soles[foot]=float(z[primary==foot].min())
    center=rest['Head']
    scale=[1.015,1.028,1.012,1.016,1.034,1.018,1.025,1.033,1.014,1.01][kind-1]
    z=xyz[:,2]
    for i,v in enumerate(mesh.data.vertices):
        p=primary[i]
        if p=='Head':
            t=smooth((z[i]-center.z+1)/11)
            xyz[i,0]=center.x+(xyz[i,0]-center.x)*(1+(scale-1)*t)
            if not thief and not knave and weights[i,vnames.index('Head')]>.81:
                weights[i,:]*=1-t
                weights[i,vnames.index('Head')]+=t
        if p.startswith(('Arm','Chest','Wing','Spine')) and not thief and not knave:
            breadth={2:1.05,3:.962,4:.985,7:1.036,8:1.052,9:1.018}.get(kind,1)
            xyz[i,0]*=1+(breadth-1)*pulse(z[i],rest['Chest'].z-6,rest['Head'].z-6,rest['Head'].z+5)
        if kind==7:
            # Shorten the lower point of the hanging apron in the deep stance.
            x,y,zz=xyz[i]
            xyz[i,2]+=7*smooth((11-abs(x))/6)*smooth((-y-4)/4)*pulse(zz,8,16,34)
        v.co=xyz[i]*.01
        if not thief and not knave:
            # Reduce stray influences across overlapping surfaces. Preserve
            # the soft elbow and shoulder gradients of the original bind.
            weights[i,weights[i]<.026]=0
        weights[i]/=max(1e-7,weights[i].sum())
        prev={g.group:g.weight for g in v.groups}
        for j in set(prev)|set(np.flatnonzero(weights[i])):
            if abs(prev.get(j,0)-weights[i,j])<.00001: continue
            if weights[i,j]<.00001: groups[int(j)].remove([i])
            else: groups[int(j)].add([i],float(weights[i,j]),'REPLACE')
    # Custom attribute for the surface shader. Detail breaks on the face
    # stay small and the dyed trim uses the existing painted loop colours.
    attr=mesh.data.color_attributes[0]
    vals=np.empty(4*len(attr.data),'f')
    attr.data.foreach_get('color',vals)
    rgb=vals.reshape(-1,4)
    if attr.domain=='CORNER':
        for poly in mesh.data.polygons:
            if poly.material_index: continue
            for j in poly.loop_indices:
                idx=mesh.data.loops[j].vertex_index
                part=primary[idx]
                face=part.startswith(('Head','Neck','Ear'))
                hard=part.startswith(('Hand','Foot','Wing','Front','Hind','Chime')) or 'Foot' in part
                rgb[j]=[1 if face else .15,1 if hard else .10,.82 if part.startswith(('Tail','Wing')) else .24,1]
    attr.data.foreach_set('color',vals)
    mesh.data.update()
    return soles

soles=dress()
assert len(soles)==(4 if wyrm else 2),soles
if thief:
    original=[]
    for i in range(221):
        scene.frame_set(i)
        original.append({b.name:b.matrix.to_quaternion()@axes[b.name].inverted() for b in rig.pose.bones})
if not knave:
    rig.animation_data_clear()
    for action in list(bpy.data.actions): bpy.data.actions.remove(action)
    scene.timeline_markers.clear()
    rig.animation_data_create()
    for p in rig.pose.bones:
        p.matrix_basis.identity()
        p.rotation_mode='QUATERNION'

def solve(a,b,c,target,pole):
    upper=rest[b]-rest[a]
    lower=rest[c]-rest[b]
    axis=target.normalized()
    d=max(abs(upper.length-lower.length)+.1,min(upper.length+lower.length-.015,target.length))
    along=(upper.length_squared-lower.length_squared+d*d)/(2*d)
    knee=axis*along+(pole-axis*pole.dot(axis)).normalized()*sqrt(max(0,upper.length_squared-along**2))
    return upper.rotation_difference(knee),lower.rotation_difference(axis*d-knee)

def limbs():
    for s,label in [(-1,'R'),(1,'L')]:
        if wyrm:
            for part in ['Hind','Front']:
                yield s,part+label,part+'Shin'+label,part+'Foot'+label
        elif thief:
            side='Right' if s<0 else 'Left'
            yield s,side+'UpLeg',side+'Leg',side+'Foot'
        else:
            yield s,'Thigh'+label,'Shin'+label,'Foot'+label
legs=list(limbs())

def travel(u,length,stance,height):
    # t=0 is mid stance. A cubic swing matches the stance velocity at both ends.
    p=(u+stance/2)%1
    if p<=stance: return length*(p-stance/2),0,0
    t=(p-stance)/(1-stance)
    return length*(p-stance/2-smooth(t)),height*sin(pi*t)**2,17*sin(2*pi*t)*sin(pi*t)

# Lean, step height, sway, scan angle, gather peak, reach, strike height,
# secondary strike height, shoulder twist, head delay, drop side.
styles={
 2:(6,7,3.2,26,.33,44,55,42,22,.045,-1),
 3:(15,10,3.4,33,.29,39,39,56,34,.02,1),
 4:(2,8,2.2,38,.40,39,70,51,24,.018,1),
 5:(9,6,2.1,17,.37,34,38,51,17,.088,-1),
 6:(13,8,2.9,34,.30,41,61,44,32,.025,-1),
 7:(17,7,3.8,21,.36,44,56,41,27,.045,1),
 8:(10,9,4.2,23,.38,49,72,42,39,.066,-1),
 9:(0,5,1.6,19,.34,46,50,37,14,.05,1),
 10:(8,7,3.1,38,.32,41,61,45,27,.035,1)}

def sample(clip,k):
    n=clips[clip][1]
    t=k/n
    lean,h,sway,scan,peak,extent,high,low,twist,delay,side=styles[kind]
    stride=clip in ('Patrol','Chase')
    sprint=clip=='Chase'
    watch=clip=='Watch'
    ready=clip=='Ready'
    hit=clip in ('Strike','Shift')
    cast=clip=='Cast'
    death=clip=='Fall'
    shift=clip=='Shift'
    sign=-1 if shift else 1
    turning=clip in ('Left','Right')
    turn=(1 if clip=='Left' else -1)*angle if turning else 0
    phase=t*2*pi
    step=cos(phase) if stride else 0
    swing=sin(phase) if stride else 0
    bounce=sin(phase)**2 if stride else 0
    brace=pulse(t,0,.36,1) if clip=='Brake' else 0
    readying=int(ready or cast or hit)
    # Two glances and an asymmetrical return, with different timing by den type.
    look=scan*(pulse(t,.045,.14+.014*kind,.45)-.72*pulse(t,.51,.71+.009*kind,.95)) if watch else 0
    look+=sin(t*pi)*turn*.34
    breathe=sin(phase*(2 if watch else 1)) if watch or ready else 0
    alert=pulse(t,.49,.57+.014*kind,.83) if watch else 0
    load=pulse(t,0,peak-(.07 if shift else 0),.5) if hit else 0
    drive=pulse(t,.29 if shift else .34,.5,.91) if hit else 0
    follow=pulse(t,.48,.66,.94) if hit else 0
    guard=pulse(t,0,.27 if kind==5 else .34,.52) if cast else 0
    release=pulse(t,.35,.5,.94) if cast else 0
    hurt=pulse(t,0,.24,1) if clip=='Recoil' else 0
    jolt=pulse(t,0,.16,.41) if death else 0
    fold=smooth((t-.13)/.45) if death else 0
    topple=smooth((t-.25)/.46)-.072*pulse(t,.71,.79,.91) if death else 0
    settle=smooth((t-.46)/.47) if death else 0
    blade=sign*(drive-load)
    dip=1.2*alert+2.3*readying+4*load+3*guard+5*brace+1.4*hurt+3.2*follow
    lean+=4*readying+9*sprint-9*brace+8*load+13*drive+6*follow-12*guard+10*release-17*hurt-25*jolt
    roll=side*(11*fold+13*topple)
    hips=rest['Hips']+V((-sway*step+1.7*sign*load+side*4*topple,
       2.6*load-4*drive+2*brace+2.8*hurt+2*jolt-5*fold,
       -3.3+.7*breathe-dip+((6 if sprint else 2.0)*bounce if stride else 0)-1.8*stride-23*fold-5*settle))
    q={'Hips':rot(2-6*jolt+18*fold,1.8*step+roll*.38,6*swing+twist*.33*blade)}
    q['Chest']=rot(lean+2*breathe+66*topple,roll-3*step+sign*(-7*load+8*drive),
                   -8*swing+.21*look+twist*blade+sign*16*follow+8*guard-12*release+roll)
    residual=pulse(t,.04+delay,.19+delay,.47+delay) if watch else 0
    q['Head']=rot(.38*lean-3*breathe-5*alert+4*follow+72*settle-14*hurt,
        -look*.22+roll*.7+(7*residual if kind==5 else 0),look+8*blade-4*step+29*side*settle)
    if wyrm:
        # Neck and folded wings overlap the shoulders in time. Counter-rotate
        # the tail base as the body settles. Ground support never uses the tail.
        hips=rest['Hips']+V((-step*1.45+3*side*topple,2*load-4*drive+3*hurt,-4-1.1*step**2+.35*breathe-2*load-1.1*drive-15*fold-4*settle))
        q['Hips']=rot(3*load-2*drive+6*topple,step*2+5*topple,step*2+5*blade)
        q['Chest']=rot(1.5*breathe-6*guard+6*release+7*drive-6*jolt+12*fold,
                         1.5*step+3*fold,.18*look+9*blade)
        q['Neck']=rot(-3*breathe-18*load+drive*(25 if shift else 15)-17*guard+9*release-9*hurt+34*topple,
                      3*step+4*guard+12*settle,.6*look+sign*(11*load-13*drive)+13*settle)
        q['Head']=rot(4*breathe-10*load+18*drive-6*guard+14*release-13*hurt+45*settle,
                      -.42*look+14*settle+sign*12*follow,look+sign*(18*load-10*drive-26*follow)+17*settle)
        for s,l in [(-1,'R'),(1,'L')]:
            adjust=pulse(t,.39+.075*s,.57+.075*s,.89) if watch else 0
            q['Wing'+l]=rot(5*load-4*drive+7*fold,s*(-11+2*breathe+3*swing-5*adjust-7*guard-6*load-34*fold),s*(6*drive+8*settle))
            q['Tip'+l]=rot(2*step,s*(-8+3*breathe-8*adjust-9*guard+5*release-5*load+5*follow-12*fold),s*11*fold)
    elif thief:
        # Preserve the original Listen, Swipe and Chime performance.
        a,b={'Watch':(0,120),'Patrol':(121,24),'Strike':(146,36),'Fall':(193,27),'Recoil':(183,9)}.get(clip,(0,0))
        u=(t*40 if t<=.5 else 20+(t-.5)*32) if clip=='Strike' else b*t
        j=int(u)
        for bone in names:
            if bone!='Hips':
                q[bone]=original[a+j][bone].slerp(original[min(a+j+1,220)][bone],u-j)
        if not a and not watch or shift:
            q['Spine']=rot(lean*.6,3-4*step,-8*swing+.32*look+twist*.7*blade)
            q['Head']=rot(-5+3*breathe,look*.15,look+12*blade)
            q['LeftArm']=rot(-24-49*drive+33*load,-14*load,29*drive)
            q['LeftForeArm']=rot(-29-20*load,14,-10*drive)
            q['RightArm']=rot(-20+46*drive-19*load)
        if hit:
            # Preserve the lift and clapper lag of the supplied Swipe. Bring
            # the leading wrist across the centreline on the contact sample.
            prefix='Left' if shift else 'Right'
            arm,fore,hand=[prefix+part for part in ('Arm','ForeArm','Hand')]
            def position(b):
                if b=='Hips':return hips
                parent=bones[b].parent.name
                return position(parent)+q[parent]@(rest[b]-rest[parent])
            s=1 if shift else -1
            arc=pulse(t,.20,.45,.79)
            goal=V((s*(20-19*drive-17*follow),-13-26*drive,(49 if shift else 60)+9*load-8*follow))
            a,b=solve(arm,fore,hand,goal-position(arm),V((s*.61,.24,-1.)))
            change=q[fore].slerp(b,arc)@q[fore].inverted()
            q[arm]=q[arm].slerp(a,arc)
            q[fore]=change@q[fore]
            for child in list(bones[hand].children_recursive)+[bones[hand]]:
                q[child.name]=change@q[child.name]
        q['Chime']=q['Chime']@rot(-9*brace+10*breathe-15*load-25*drive+33*follow,9*swing+9*follow,6*step)
    else:
        # Direct the active wrist through a three-dimensional arc. The free
        # hand braces or counterbalances. Protect long accessories from the floor.
        for s,l in [(-1,'R'),(1,'L')]:
            arm,fore,hand='Arm'+l,'Fore'+l,'Hand'+l
            active=s*sign<0
            readybend=readying*(11 if kind==4 else 15)
            swingArm=(22 if sprint else 11)*s*swing
            a=rot(swingArm-readybend-8*brace+13*hurt-25*fold, -s*(4+4*alert+4*load+13*fold),5*step)
            b=rot(.82*swingArm-readybend-6-19*sprint+8*hurt-45*fold-22*settle,-4*s,7*step)
            chest=hips+q['Hips']@(rest['Chest']-rest['Hips'])
            socket=chest+q['Chest']@(rest[arm]-rest['Chest'])
            def aim(goal,weight):
                nonlocal a,b
                u,v=solve(arm,fore,hand,V(goal)-socket,V((s*.86,.87,-.74)))
                a=a.slerp(u,weight)
                b=b.slerp(v,weight)
            if hit:
                if active:
                    x=s*(24+14*load-21*drive-18*follow)
                    y=-15+23*load-(extent-14)*drive-11*follow
                    z=(low if shift else high)+((4 if shift else 16)*load)+(-12 if not shift else 9)*follow
                    aim((x,y,z),pulse(t,.02,.36,.99) if t<.36 else 1-smooth((t-.66)/.32))
                else:
                    aim((s*(22+15*drive),-19-13*load+38*drive,high-6+8*load),max(load,drive))
            elif cast:
                inward=guard*(13 if kind==5 else 10)
                aim((s*(19-inward-9*release),-22+8*guard-(extent-21)*release,
                    high+9+12*guard+(13 if kind==3 else -4)*release+s*7*(kind==6)),min(1,guard+release))
            if kind==7 and s<0 and not death:
                aim((-26+14*drive,-8-30*drive,53+8*load+4*step),.9 if sprint else .54)
            if kind==4 and s<0 and not death:
                aim((-23+12*drive,-14-26*drive,64+6*load+2*step),.86)
            grip=b@rot(5*drive-8*load-3*breathe,s*3,4*follow)
            if s<0 and kind in (3,4,6,7):
                grip=grip.slerp(rot((4*step-9*drive) if kind!=4 else 10+8*load-14*drive,6*load,-6*follow),.85 if not death else 1)
                if kind==7: grip=rot(30+17*sprint+10*drive+7*step,-14,-7*step)
                if death: grip=grip.slerp(rot(0,-82 if kind in (3,7) else 82,-12),fold)
            q.update({arm:a,fore:b,hand:grip})
    # The quick species push off on 7, absorb landings on 15 and 29.
    # Heavier creatures traverse on alternating feet (diagonals on Wyrm).
    bound=hit and kind in (3,5,6,10)
    jump=0
    if bound:
        for a,b,amount in [(7,15,1.08),(20,29,.73)]:
            u=max(0,min(1,(k-a)/(b-a)))
            jump+=4*u*(1-u)*h*amount
        hips.z+=jump-2.3*(pulse(k,4,6,8)+pulse(k,15,17,19)+pulse(k,28,30,32))
    requests=[]
    for i,(s,top,shin,foot) in enumerate(legs):
        p=bones[top].parent.name
        joint=hips+q['Hips']@(rest[p]-rest['Hips'])+q[p]@(rest[top]-rest[p])
        target=rest[foot].copy()
        target.z-=soles[foot]
        if kind==7: target.y*=.40
        pitch=yaw=0
        if stride:
            offset=(.5 if s>0 else 0)+(.57 if top.startswith('Hind') else 0)
            length=100*(run if sprint else walk)
            dy,lift,pitch=travel(t+offset,length,.65 if wyrm else .40 if sprint else .56,h*(1.6 if sprint else 1))
            target.y+=dy
            target.z+=lift
            pitch*=.46
        if bound:
            target.z+=jump*(1.1 if s==sign else 1.29)
            target.y+=s*jump*.45*sign
        elif hit:
            late=(s>0)^top.startswith('Hind')^shift
            # Store the vertical step. The runtime fits fore-aft placement
            # to the actual gap so a short strike does not imply a fixed dash.
            out=smooth((k-(11 if late else 5))/6)
            back=smooth((k-(19 if late else 25))/6)
            target.z+=h*(.82 if wyrm else 1.08)*(sin(pi*out)+sin(pi*back))
        if turning:
            # Move one diagonal at a time with both ends planted. The game
            # supplies the matching yaw. Follow-through is carried by the head.
            late=(s>0)^top.startswith('Hind')^(turn<0)
            phaseTurn=t*2
            start=.5 if late else 0
            p1=smooth((phaseTurn-start)*2)
            p2=smooth((phaseTurn-start-1)*2)
            yaw=turn*((p1+p2)*.5-smooth(t))
            target=rot(z=yaw) @ target
            target.z+=h*.92*sin(pi*(p1+p2))**2
        if death:
            target.y+=(-6 if top.startswith('Front') else 4)*fold
            target.x+=s*(6 if wyrm else 4)*fold
            pitch=-(14 if wyrm else 31)*settle
            target.z+=settle*4
        # The available leg length determines maximum pelvis height. Compute
        # it for each planted limb first, then solve everyone from the same hip.
        d=target-joint
        length=(rest[shin]-rest[top]).length+(rest[foot]-rest[shin]).length-.045
        limit=sqrt(max(.1,length*length-d.x*d.x-d.y*d.y))+d.z
        requests.append((top,shin,foot,target,joint,s,pitch,yaw,limit))
    drop=min(0,min(row[-1] for row in requests))
    hips.z+=drop
    for top,shin,foot,target,joint,s,pitch,yaw,_ in requests:
        joint.z+=drop
        pole=V((s*.24,1 if wyrm else -1,.05))
        q[top],q[shin]=solve(top,shin,foot,target-joint,pole)
        q[foot]=rot(pitch,0,yaw)
    for i in range(4):
        if 'Tail'+str(i) not in rest: break
        wave=sin(phase-.48*i) if watch or stride or ready else sin(-.48*i)
        if wyrm:
            # Support the long returned tip independently of the lowest foot.
            q['Tail'+str(i)]=rot((19,13,-2,-1)[i]+(2*breathe+2*step+(31,17,-3,0)[i]*fold if i<2 else 0),
                (-10,-14,0,0)[i]-(16 if i<2 else 0)*fold,4*wave+3*load-6*drive-.23*look)
            continue
        base=11
        q['Tail'+str(i)]=rot(base+3*breathe+3*step+(18 if wyrm else 22)*fold,
                             -base*.94-3*drive-13*fold,(5 if wyrm else 9)*wave+5*load-9*drive-.36*look+5*settle)
    return q,hips

def keyframe(rotations,loc,frame):
    for bone in rig.pose.bones:
        bone.rotation_quaternion=rotations[bone.name]
        bone.keyframe_insert('rotation_quaternion',frame=frame,group=bone.name)
    bone=rig.pose.bones['Hips']
    bone.location=loc
    bone.keyframe_insert('location',frame=frame,group='Hips')

def points():
    bpy.context.view_layer.update()
    data=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    arr=np.empty((len(data.vertices),3),'f')
    data.vertices.foreach_get('co',arr.ravel())
    return arr*100

frames=[]
scene.frame_start=0
if not knave:
    scene.frame_end=end
    vertices=mesh.data.vertices
    ng=[g.name for g in mesh.vertex_groups]
    primary=np.array([ng[max(v.groups,key=lambda g:g.weight).group] for v in vertices])
    tail=np.char.startswith(primary,'Tail')
    feet=np.isin(primary,list(soles))
    for clip,(start,length) in clips.items():
        scene.timeline_markers.new(('Swipe' if thief and clip=='Strike' else clip),frame=start)
        if clip in ('Strike','Shift','Cast'):
            scene.timeline_markers.new(clip+(' release' if clip=='Cast' else ' contact'),frame=start+contact)
        if clip in ('Patrol','Chase'):
            for _,top,shin,foot in legs:
                u=(.5 if foot.endswith('L') or foot.startswith('Left') else 0)+(.57 if top.startswith('Hind') else 0)
                at=((-.325 if wyrm else -.2 if clip=='Chase' else -.28)-u)%1
                scene.timeline_markers.new(foot+' plant',frame=start+round(length*at))
        prev={}
        samples=[sample(clip,j) for j in range(length+1)]
        gap=[];penetration=[];height=[];path=[]
        for k,(pose,hips) in enumerate(samples):
            # Smooth elbows through the IK pole without blurring the feet.
            q=pose.copy()
            for m,mid in pose.items():
                if not (m.startswith(('Arm','Fore','Hand')) and 1<k<length-1 and clip in ('Strike','Shift','Cast')):continue
                total=np.zeros(4)
                for offset,w in enumerate((1,3,5,3,1),-2):
                    r=samples[k+offset][0][m]
                    total+=np.array(r)*(w if r.dot(mid)>0 else -w)
                q[m]=Quaternion(total).normalized()
            for b in rig.pose.bones:
                m=b.name
                r=q[m] if b.parent is None else q[b.parent.name].inverted()@q[m]
                r=axes[m].inverted()@r@axes[m]
                if m in prev: r.make_compatible(prev[m])
                prev[m]=r.copy()
                b.rotation_quaternion=r
            root=rig.pose.bones['Hips']
            loc=axes['Hips'].inverted()@((hips-rest['Hips'])*.01)
            root.location=loc
            v=points()
            if clip=='Fall':
                # Transfer support to knees, chest or shoulder once they touch.
                dz=max(0.,-float(v[~tail,2].min()))
                loc+=axes['Hips'].inverted()@V((0,0,.01*dz))
                v[:,2]+=dz
            if v[:,2].min() < -0.01:
                j=int(v[:,2].argmin())
                print('BELOW',name,clip,k,primary[j], round(float(v[j,2]),2),np.round(np.array(vertices[j].co)*100,1))
            gap.append(float(v[feet,2].min()))
            penetration.append(float(v[:,2].min()))
            height.append(float(v[:,2].max()))
            if clip in ('Patrol','Chase'): path.append(v)
            frames.append((prev.copy(),loc))
        print('CLIP',name,clip,'floor %.2f gap %.2f lastHeight %.1f'%(min(penetration),max(gap),height[-1]),flush=True)
        if path:
            for s,top,shin,foot in legs:
                u=(.5 if s>0 else 0)+(.57 if top.startswith('Hind') else 0)
                center=round(length*(-u))
                r=length//8
                low=np.flatnonzero((primary==foot)&(path[center%length][:,2]<1.1))
                frameset=np.array([path[j%length][low] for j in range(center-r,center+r+1)])
                diff=frameset[-1,:,1]-frameset[0,:,1]-100*(run if clip=='Chase' else walk)*2*r/length
                print('PLANT',name,clip,foot,len(low),round(float(abs(diff).max()),4),round(float(abs(frameset[:,:,2].min(1)).max()),4))
    for j,(q,l) in enumerate(frames): keyframe(q,l,j)
    rig.animation_data.action.name=name+' 2'
else:
    # Reuse the already retargeted Mixamo actions and keep the original markers.
    clips=dict(Watch=(0,120),Patrol=(121,32),Pivot=(154,30),Guard=(185,48),Rake=(234,36),Scoop=(271,36),Stagger=(308,12),Fall=(321,54))
    for j in range(376):
        scene.frame_set(j)
        frames.append(({b.name:b.rotation_quaternion.copy() for b in rig.pose.bones},rig.pose.bones['Hips'].location.copy()))
scene.frame_set(0)
bpy.ops.object.select_all(action='DESELECT')
mesh.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active=rig
bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')))
if '--probe' in sys.argv: sys.exit(0)
bpy.ops.export_scene.fbx(filepath=str(out/('SK_'+('Knave' if knave else name)+'.fbx')),use_selection=True,
    object_types={'ARMATURE','MESH'},add_leaf_bones=False,mesh_smooth_type='FACE',
    bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0,
    axis_forward='-Y',axis_up='Z',path_mode='STRIP')
for act in list(bpy.data.actions): bpy.data.actions.remove(act)
for index,(clip,(start,n)) in enumerate(clips.items(),1):
    rig.animation_data.action=None
    for k in range(n+1): keyframe(*frames[start+k],k)
    a=rig.animation_data.action
    a.name=f'{index:02} '+('Swipe' if thief and clip=='Strike' else clip)
    a.use_fake_user=True
scene.frame_set(0)
bpy.ops.export_scene.gltf(filepath=str(out/(name+'.glb')),use_selection=True,
    export_format='GLB',export_animation_mode='ACTIONS',export_rest_position_armature=True)
print('DEN_OK',name,len(frames))
