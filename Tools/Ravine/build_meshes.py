"""Bake the NOCK static props into Saved/ArtPass. Coordinates are Unreal cm."""
import json
from math import cos, sin, tau
from pathlib import Path
import random
import struct
import numpy as np

root = Path(__file__).resolve().parents[2] / "Saved/ArtPass"
root.mkdir(exist_ok=True, parents=True)
rng = random.Random(217)
rand = rng.uniform
V = np.array
up = V([0., 0., 1.])
verts, colors = [], []

def rgb(hexcode):
    return (V(list(bytes.fromhex(hexcode))) / 255.) ** 2.2

def flat(a,b,c,col):
    verts.extend([a,b,c])
    colors.extend([col]*3)

def quad(a,b,c,d,col):
    flat(a,b,c,col)
    flat(a,c,d,col)

def polar(t):
    return V([cos(t),sin(t),0.])

def save(name, smooth_deg=0.0):
    points = np.asarray(verts,dtype=float)[:,[0,2,1]]*.01
    points = points.reshape((-1,3,3))[:,[0,2,1]]
    color = np.asarray(colors).reshape((-1,3,3))[:,[0,2,1]]
    n = np.cross(points[:,1]-points[:,0],points[:,2]-points[:,0])
    lens = np.linalg.norm(n,axis=1)
    ok = lens>1e-9
    points = points[ok]
    color = color[ok]
    fnorm = n[ok]/lens[ok,None]
    area = lens[ok]
    if smooth_deg > 0.0 and len(points) > 0:
        cos_thresh = cos(smooth_deg * tau / 360.0)
        flat_p = points.reshape((-1,3))
        keys = [tuple(np.round(p * 2000.0).astype(int)) for p in flat_p]
        buckets = {}
        for idx, k in enumerate(keys):
            buckets.setdefault(k, []).append(idx // 3)
        vnorm = np.empty_like(flat_p)
        for idx, k in enumerate(keys):
            f_i = idx // 3
            nf = fnorm[f_i]
            acc_n = np.zeros(3, dtype=float)
            for g in buckets[k]:
                if float(np.dot(nf, fnorm[g])) >= cos_thresh:
                    acc_n += fnorm[g] * area[g]
            ln = np.linalg.norm(acc_n)
            vnorm[idx] = acc_n / ln if ln > 1e-9 else nf
        normals = vnorm
    else:
        normals = fnorm.repeat(3,axis=0)
    data = bytearray()
    acc,views = [],[]
    for block in [points,normals,np.clip(color,0,1)]:
        block = block.astype('<f4').reshape((-1,3))
        views.append(dict(buffer=0,byteOffset=len(data),byteLength=block.nbytes))
        acc.append(dict(bufferView=len(acc),componentType=5126,count=len(block),type='VEC3',
                        min=block.min(axis=0).tolist(),max=block.max(axis=0).tolist()))
        data.extend(block.tobytes())
    j = dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(mesh=0,name=name)],
             meshes=[dict(name=name,primitives=[dict(attributes=dict(POSITION=0,NORMAL=1,COLOR_0=2))])],
             accessors=acc,bufferViews=views,buffers=[dict(byteLength=len(data))])
    header=json.dumps(j).encode()
    header+=b' '*(-len(header)%4)
    (root/(name+'.glb')).write_bytes(struct.pack('<4sIIII',b'glTF',2,len(header)+len(data)+28,len(header),0x4E4F534A)+header+struct.pack('<II',len(data),0x004E4942)+data)
    print(name,len(normals)//3)
    verts.clear()
    colors.clear()

def unit(d):
    return d / np.linalg.norm(d)

def tube(a,b,r,s,col,sides=7):
    a,b=V(a),V(b)
    axis=unit(b-a)
    x=unit(np.cross(axis,up if abs(axis[2])<.9 else V([1,0,0])))
    y=np.cross(axis,x)
    ring=[x*cos(i*tau/sides)+y*sin(i*tau/sides) for i in range(sides)]
    for i,u in enumerate(ring):
        v=ring[(i+1)%sides]
        quad(a+r*u,a+r*v,b+s*v,b+s*u,col*rand(.88,1.08))
        flat(a,a+r*v,a+r*u,col)
        flat(b,b+s*u,b+s*v,col)

def loft(rings,col,sides=12,ripple=0):
    last=None
    for x,y,z,w,d in rings:
        row=[V([x+cos(t)*w,y+sin(t)*d,z+ripple*sin(3*t)]) for t in (i*tau/sides for i in range(sides))]
        for i,q in enumerate(row):
            if last is not None:
                quad(last[i-1],last[i],q,row[i-1],col*rand(.92,1.06))
            else:
                flat(V([x,y,z]),q,row[i-1],col)
        last=row
    for i,q in enumerate(last):flat(V([x,y,z]),last[i-1],q,col)

def oval(x,y,z,w,d,h,col,sides=12):
    loft([(x,y,z+k*h,w*f,d*f) for k,f in [(-.99,.22),(-.68,.74),(-.24,.96),(.24,.96),(.68,.74),(.99,.22)]],col,sides)

# A single broken crown per tree. Narrow cut edges keep the sky visible between fans.
bark=rgb('584337')
for i in range(82):
    t=i/82
    angle=i*2.399+rand(-.33,.33)
    d=polar(angle)
    side=polar(angle+tau/4)
    a=up*(225+755*t+rand(-19,19))
    length=rand(128,222)*(1-t)**.62
    dip=rand(28,100)*(1-t)
    b=a+length*d-up*dip
    tube(a,b,4-3*t,.7,bark,4)
    color=rgb(rng.choice(['344D3B','4B673C','416048','365645','597144']))*rand(.76,1.22)
    for j in range(9):
        v=.09+j*.10
        p=a+(b-a)*v
        for sign in [-1,1]:
            axis=unit(d*.75+side*sign*rand(.46,1.45))
            reach=length*rand(.25,.55)*(1-v*.6)
            end=p+axis*reach+up*reach*rand(-.68,.17)
            mid=(p+end)*.5+up*reach*.12
            width=side*reach*.27
            flat(p,mid-width,end,color*.8)
            flat(p,end,mid+width,color)
            for tip in range(3):
                e=mid+width*(tip-1)*.85
                flat(e-width*.44,end+width*(tip-1)*1.24-up*rand(6,26),e+width*.45,color*rand(.86,1.45))
save('SM_NockFir')

for i in range(16):
    d=polar(i*2.4)
    x=polar(i*2.4+tau/4)
    a=d*rand(0,7)
    length=rand(30,72)
    def frond(t):
        return a+d*t*length+up*length*(1.9*t-1.55*t*t)
    for j in range(10):
        p=frond(j/10)
        q=frond((j+1)/10)
        quad(p-x*.35,q-x*.35,q+x*.35,p+x*.35,rgb('909747'))
        for sign in [-1,1]:
            w=length*.23*(1-j/12)*sign
            end=q+x*w+d*4-up*abs(w)*.16
            flat(p,end,q,rgb(rng.choice(['758748','6B823F','8EA04F']))*(.4+j*.089))
save('SM_NockFern')

for i in range(56):
    d=polar(i*2.4)
    x=polar(i*2.4+tau/4)
    p=rand(0,49)*d
    h=rand(12,49)
    q=p+up*h*.57+d*h*.12
    tip=q+up*h*.46+d*h*rand(.18,.77)
    width=x*rand(.5,1.55)
    c=rgb(rng.choice(['A39854','917C42','82914C','AAA15E','597144']))*rand(.62,1.22)
    quad(p-width,p+width,q+width*.7,q-width*.7,c*.52)
    flat(q-width*.7,q+width*.7,tip,c)
save('SM_NockSedge')

for i in range(12):
    a=polar(i*2.4)*rand(5,74)
    col=rgb(rng.choice(['986F35','B48642','866131','AD6039']))
    d=polar(rand(0,tau))
    side=np.cross(up,d)*rand(1.3,3.2)
    end=a+d*rand(6,13)+up*rand(1,4)
    flat(a,(a+end)*.5-side+up,end,col)
    flat(a,end,(a+end)*.5+side,col*.78)
save('SM_NockLitter')


# Ranger. The chest, hip, legs and bow hand track the existing hit zones.
# Muted tactical woodland palette for grounded bodycam realism.
charcoal=rgb('242422')
wool=rgb('3E4039')
coat=rgb('5A5447')
wax=rgb('3F3025')
hide=rgb('281F1A')
edge=rgb('75624E')
brass=rgb('9A7A4A')
linen=rgb('9A917D')
clay=rgb('7A3E2A')
fold=rgb('50281C')
black=rgb('141413')
loft([(0,0,-21,17,24),(0,0,2,14,18),(0,0,19,13,18),(0,0,38,15,23),
      (0,0,45,12,24),(0,0,51,9,13)],coat,28,2)
loft([(0,0,-19,17.6,25),(0,0,-16,17,24.5)],hide,28,2)
loft([(0,0,3,15,20),(0,0,10,15.3,20)],hide,24,.6)
oval(15.5,0,6.5,1,5,3,brass,16)
oval(16,0,6.5,1,3.6,2,hide,16)
for sign in [-1,1]:
    oval(4,18*sign,4,8,6,9,wax,16)
    oval(5,19*sign,8,8.4,6.3,4,hide,16)
    oval(13,18*sign,7,1,1,1,brass,12)
    oval(0,20*sign,41,11,9,10,wool,16)
    oval(0,21*sign,44,11,10,7,linen,16)
    tube((11,sign*15,11),(13,-sign*13,48),2.4,2.7,hide,12)
    tube((12,sign*15,11),(14,-sign*13,48),1.85,2,edge,12)
# Hood has a dark inset face, cowl, stitched hem and long muted scarf.
loft([(-3,0,46,19,25),(-5,0,55,16,16),(-3,0,69,16,14),
      (0,0,77,15,13),(-2,0,83,13,10),(-6,0,87,5,5)],wool,28,1.3)
oval(9,0,68,6,11.4,14.5,linen,20)
oval(10,0,67,6.4,10,13,black,20)
oval(15,0,68,1.8,8,3,rgb('6B523E'),14)
for sign in [-1,1]:oval(16.6,sign*4,68,.48,2,.85,black,10)
oval(14,0,62,4,9,6,hide,16)
loft([(0,0,42,18,28),(2,0,47,19,26),(3,0,54,17,18),(3,0,58,15,15)],clay,28,2)
loft([(2,0,50,19.3,23),(2,0,53,18.8,21)],fold,28,2.4)
for y in [-10,-5]:
    tube((17,y,48),(15,y-3,23+y),3.8,2.3,clay,12)
tube((-16,-3,8),(-20,21,60),6,8,wax,16)
tube((-20,19,56),(-20,21,61),8.5,8.5,edge,16)
for i in range(7):
    a=V([-20+rand(-5,5),21+rand(-4,4),58])
    b=a+V([rand(-4,4),rand(7,14),rand(16,32)])
    tube(a,b,.52,.52,edge,6)
    tube(b-up*8,b,1.3,.72,linen,6)
save('SM_NockRanger', 58.0)

loft([(0,0,-71,6,6),(2,0,-49,8,7),(4,0,-36,8,7),(0,0,-16,11,9),(0,0,2,11,10)],wool,20)
loft([(0,0,-74,8,7),(0,0,-61,7,6),(3,0,-45,9,8)],hide,20)
oval(10,0,-36,3,7,8,wax,16)
for z in [-65,-48,-44]:
    tube((2,0,z),(2,0,z+2),8.9,9,edge,18)
oval(5,0,-71,14,8,6,hide,18)
oval(6,0,-75,15,8.3,2,black,18)
save('SM_NockBoot', 58.0)

# 50 cm sleeve from shoulder to palm along +X.
tube((0,0,0),(24,0,-4),9,7.2,wool,24)
tube((23,0,-4),(47,0,0),7.3,4.3,wax,24)
for x in [24,31,42]:
    r=7.9-(x-24)*.114
    tube((x,0,(x-47)/6),(x+2.3,0,(x-45)/6),r,r-.2,hide,24)
oval(49,0,0,6.8,5.5,5.9,hide,24)
save('SM_NockSleeve', 58.0)

# First-person gloves. Separate fingers curl back to meet the leather grip.
def glove(side):
    oval(-2.2,side*2.45,-.5,5.7,2.95,5.4,hide,28)
    oval(-4.7,side*1.1,-1,4.8,3.6,4.65,charcoal,28)
    for i,z in enumerate([3.25,1.03,-1.15,-3.23]):
        h=1.18-i*.035
        x=2.4-i*.24
        a=(.4,side*3.2,z)
        b=(x,side*1.5,z-.2)
        d=(x,-side*1.36,z-.38)
        e=(.2,-side*2.4,z-.52)
        for j,k in [(a,b),(b,d),(d,e)]:
            tube(j,k,h,h*.95,wax,18)
            oval(*j,h,h,h,wax,16)
        oval(*e,h,h,h,hide,16)
        oval(-.8,side*4.38,z,2.2,.68,.96,charcoal,16)
    tube((-5,-side*1.3,1.6),(-2,-side*2.7,3.3),2.1,1.55,wax,20)
    oval(-1,-side*2.85,3.45,2.9,1.54,1.5,wax,22)
    for i in range(13):oval(-5,side*4.7,-3+i*.45,.16,.14,.12,edge,8)

glove(-1)
save('SM_NockDrawGlove', 62.0)
glove(1)
save('SM_NockKnifeGlove', 62.0)

# Bracer runs from the wrist toward the elbow on local +X.
def band(a,b,r,s,c):
    tube((a,0,0),(b,0,0),r,s,c,36)
band(-2,36,4.2,7.1,wool)
band(-1,3,4.8,5.1,charcoal)
band(3,25,5.1,6.95,wax)
for x in [3,12,22]:
    r=5.44+.087*x
    band(x,x+2.6,r,r+.17,hide)
    band(x+.25,x+.45,r+.04,r+.08,edge)
    for i in range(8):
        a=i*tau/8
        oval(x+1.3,r*cos(a),r*sin(a),.33,.33,.33,brass,12)
for z in [-1,1]:
    for j in range(24):
        x=4+j*.85
        tube((x,5.07+.083*x,z),(x+.5,5.11+.083*x,z),.072,.072,edge,6)
for i in range(9):
    x=25+i*2.45
    band(x,x+3,7.3+i*.24,8.5+i*.21,wool*rand(.78,1.06))
save('SM_NockBracer', 62.0)

# Angular fractured cliff boulder (deep base so it stays grounded on steep ravine slopes).
rock_col=rgb('5A5D57')
dirs=[]
for lat_i in range(7):
    theta=(lat_i/6)*3.14159265
    n_lon=1 if lat_i in (0,6) else 10
    for lon_i in range(n_lon):
        phi=lon_i*tau/n_lon + lat_i*0.37
        d=V([np.sin(theta)*cos(phi), np.sin(theta)*np.sin(phi), cos(theta)])
        dirs.append(d)
# Build a warped icosahedron-style rock by subdividing a sphere grid with planar cuts.
planes=[(unit(V([rand(-1,1),rand(-1,1),rand(-0.5,1.0)])), rand(0.68,1.05)) for _ in range(11)]
def rock_pt(d):
    r=1.0
    for pn,pd in planes:
        dotp=float(np.dot(d,pn))
        if dotp>0.15:
            r=min(r, pd/dotp)
    r *= 0.88 + 0.16*cos(d[0]*3.1+d[1]*2.4)*np.sin(d[2]*2.8+0.7)
    return V([d[0]*r*128., d[1]*r*108., (d[2]*r*86.) + 32.])
rings_n, segs_n = 7, 14
grid=[]
for i in range(rings_n+1):
    th = max(0.03, min(3.11, (i/rings_n)*3.14159265))
    row=[]
    for j in range(segs_n):
        ph = j*tau/segs_n
        d = V([np.sin(th)*cos(ph), np.sin(th)*np.sin(ph), cos(th)])
        row.append(rock_pt(d))
    grid.append(row)
for i in range(rings_n):
    for j in range(segs_n):
        j2=(j+1)%segs_n
        a,b,c,d = grid[i][j], grid[i][j2], grid[i+1][j2], grid[i+1][j]
        quad(a,d,c,b, rock_col*rand(.88,1.12))
save('SM_NockBoulder', 24.0)

