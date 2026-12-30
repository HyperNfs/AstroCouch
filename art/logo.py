# The logo after HyperNfs' own drawing: a splat of space with the four buttons drawn by hand. The space is made here, no photo.
from PIL import Image, ImageDraw, ImageChops, ImageFilter
import random, math, sys
R=random.Random(7); N=2048; U=N/1024
def noise(cells):
    m=Image.new('L',(cells,cells)); m.putdata([R.randrange(256) for _ in range(cells*cells)]); return m.resize((N,N),Image.BICUBIC)
def cloud(lo,hi):                                     # soft fog, only where the noise is high
    m=noise(4)
    for c,share in ((7,.4),(14,.22),(28,.12),(56,.07)): m=Image.blend(m,noise(c),share)
    return m.point([int(255*min(max((v-lo)/(hi-lo),0),1)**1.4) for v in range(256)])
def tint(im,color,m,strength): return ImageChops.add(im,Image.merge('RGB',[m.point([int(v*c/255*strength) for v in range(256)]) for c in color]))
sky=Image.new('RGB',(N,N),(6,10,30))
sky=tint(sky,(40,86,190),cloud(85,205),.8); sky=tint(sky,(96,60,190),cloud(108,205),.75); sky=tint(sky,(60,170,230),cloud(130,220),.42)
stars=Image.new('RGB',(N,N)); d=ImageDraw.Draw(stars)
for _ in range(5200):
    x,y=R.random()*N,R.random()*N; b=int(60+195*R.random()**3); r=.6+1.5*R.random()**4
    d.ellipse((x-r,y-r,x+r,y+r),fill=R.choice(((b,b,b),(b*3//4,b*7//8,b),(b,b*7//8,b*3//4))))
glow=Image.new('RGB',(N,N)); g=ImageDraw.Draw(glow); d=ImageDraw.Draw(stars)
for x,y,r,c in ((300,300,8,(170,215,255)),(655,668,13,(70,150,255)),(478,500,7,(90,165,255)),(560,462,5,(220,235,255)),(716,318,7,(200,225,255)),(320,700,9,(190,225,255)),(836,480,8,(90,165,255)),(500,812,6,(220,235,255)),(610,214,5,(120,180,255)),(752,742,7,(255,225,180)),(196,500,5,(210,230,255)),(400,216,6,(220,235,255))):
    x*=U; y*=U; r*=U
    g.ellipse((x-r*2.6,y-r*2.6,x+r*2.6,y+r*2.6),fill=c); d.ellipse((x-r*.55,y-r*.55,x+r*.55,y+r*.55),fill=(255,255,255))
    for l,w in ((5.5,.10),(3,.2)): d.polygon([(x-r*l,y),(x,y-r*w),(x+r*l,y),(x,y+r*w)],fill=c); d.polygon([(x,y-r*l),(x-r*w,y),(x,y+r*l),(x+r*w,y)],fill=c)
sky=ImageChops.add(ImageChops.add(sky,glow.filter(ImageFilter.GaussianBlur(9*U))),stars)
# the splat: an uneven middle, arms that end in drops, and loose drops thrown further out
a=Image.new('L',(N,N),0); d=ImageDraw.Draw(a); CX,CY=512,512
def round_(x,y,r): d.ellipse([v*U for v in (x-r,y-r,x+r,y+r)],fill=255)
def out_(deg,far): w=math.radians(deg); return CX+far*math.cos(w),CY+far*math.sin(w)
d.polygon([tuple(v*U for v in out_(k,348+17*math.sin(math.radians(2*k+70))+12*math.sin(math.radians(5*k+20))+7*math.sin(math.radians(9*k)))) for k in range(360)],fill=255)
# direction, how far, width where it starts, at its neck, the drop at its end; thick throws, thin ones and mere bulges, in no order
for deg,far,w0,w1,drop in ((-128,470,118,30,45),(-112,452,54,13,21),(-79,412,96,44,48),(-47,478,128,26,40),(-34,440,50,12,19),(-8,404,80,40,44),(17,474,112,24,37),(47,418,92,44,50),(66,480,96,17,29),
                            (74,428,50,14,20),(101,408,84,40,42),(127,474,122,30,44),(141,440,46,12,18),(168,414,88,42,46),(190,476,92,16,27),(214,410,70,36,40)):
    for i in range(121):
        u=i/120; r=w1+(w0-w1)*(1-u)**2.6; round_(*out_(deg+4*math.sin(u*2.4+deg)-4*math.sin(deg),250+(far-250)*u),r)
    round_(*out_(deg+4*math.sin(2.4+deg)-4*math.sin(deg),far),drop)
a=a.filter(ImageFilter.GaussianBlur(11*U)).point([0 if v<118 else 255 if v>138 else (v-118)*255//20 for v in range(256)])  # flows together like paint
b=Image.new('L',(N,N),0); d=ImageDraw.Draw(b)
for deg,far,r in ((-62,470,20),(-66,498,9),(-95,486,13),(-143,480,16),(-20,482,17),(-23,450,8),(4,488,11),(30,480,22),(34,500,8),(56,492,9),(84,486,15),(89,462,8),(112,488,19),(154,484,13),(158,502,7),(178,478,10),(202,486,17),(206,460,8)): round_(*out_(deg,far),r)
a=ImageChops.lighter(a,b.filter(ImageFilter.GaussianBlur(1.5)))
# the buttons, by a hand that is not quite steady
ink=Image.new('L',(N,N),0); d=ImageDraw.Draw(ink)
def draw(p,seed):
    q=random.Random(seed); f=[q.uniform(0,6.3) for _ in range(5)]; t=0
    for (ax,ay),(bx,by) in zip(p,p[1:]):
        n=max(int(math.hypot(bx-ax,by-ay)),1)
        for i in range(n):
            u=i/n; x=ax+(bx-ax)*u; y=ay+(by-ay)*u; t+=1
            x=CX+(x-514)*.8; y=CY+(y-528)*.8
            x+=3.5*math.sin(t/47+f[0])+1.6*math.sin(t/19+f[1]); y+=3.5*math.sin(t/53+f[2])+1.6*math.sin(t/23+f[3]); r=21+2.2*math.sin(t/61+f[4])
            d.ellipse([v*U for v in (x-r,y-r,x+r,y+r)],fill=255)
def color(c):                                         # what was drawn last, with a soft glow of its own colour around it
    global sky
    soft=ink.filter(ImageFilter.GaussianBlur(13*U)); sky=tint(sky,c,soft,.55); sky.paste(c,(0,0),ink); ink.paste(0,(0,0,N,N))
draw(((516,196),(612,360),(412,368),(512,192)),3); color((64,226,160))
draw([(756+94*math.cos(k/40*6.283-1.7),532+93*math.sin(k/40*6.283-1.7)) for k in range(42)],5); color((255,92,96))
draw(((192,450),(344,438),(364,610),(212,626),(196,444)),8); color((255,140,214))
draw(((434,704),(594,858)),11); draw(((600,698),(428,864)),13); color((120,178,255))
sky.putalpha(a)
out=sky.resize((1024,1024),Image.LANCZOS); out.save(sys.argv[1]+'/logo.png')
sh=Image.new('RGB',(1500,1000),(255,255,255)); sh.paste((24,26,31),(750,0,1500,1000))
for x in (0,750):
    t=out.resize((740,740),Image.LANCZOS); sh.paste(t,(x+5,5),t); p=x+60
    for n in (160,96,48,32): t=out.resize((n,n),Image.LANCZOS); sh.paste(t,(p,790),t); p+=n+50
sh.save(sys.argv[1]+'/splat-sheet.png')  # a preview on white and dark, not kept here
