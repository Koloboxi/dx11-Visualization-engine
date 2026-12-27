"""Generate viz.ico from the reduced words of F_3 in isometric projection."""
from math import sin, cos, pi
from pathlib import Path
from io import BytesIO
from struct import pack
from PIL import Image, ImageDraw

def icon(size):
    scale=4
    image=Image.new("RGBA",(size*scale,)*2)
    draw=ImageDraw.Draw(image)
    unit=size*scale/256
    def box(x,y,r):
        return tuple(round(unit*z) for z in (x-r,y-r,x+r,y+r))
    draw.rounded_rectangle(box(128,128,124),radius=round(56*unit),
                           fill="#101d32",outline="#364860",width=round(3*unit))
    axes=((255,181,86),(46,221,190),(153,149,255))
    # Opposite directions are inverses. Prune immediate cancellations.
    levels=1 if size<20 else 2 if size<64 else 3 if size<192 else 4
    def tree(x,y,prev,depth):
        length=(77,26,9,3.2)[depth]
        for k in range(6):
            if prev is not None and (k-prev)%6==3:
                continue
            a=k*pi/3
            p=x+length*sin(a)
            q=y-length*cos(a)
            color=axes[k%3]
            line=(15,7,3.5,1.6)[depth]
            if size<32:line*=1.6
            draw.line((x*unit,y*unit,p*unit,q*unit),color,width=max(1,round(line*unit)))
            if depth+1<levels:tree(p,q,k,depth+1)
            r=(14,6,2.7,1.3)[depth]*(1.55 if size<32 else 1)
            draw.ellipse(box(p,q,r),fill=color)
            if depth==0 and size>=48:
                draw.ellipse(box(p-2,q-3,r*.4),fill=tuple((255+v)//2 for v in color))
    tree(128,128,None,0)
    draw.ellipse(box(128,128,24),fill="#101d32")
    draw.ellipse(box(128,128,18),fill="#f3fbff")
    return image.resize((size,size),Image.Resampling.LANCZOS)

sizes=(16,20,24,32,40,48,64,96,128,256)
header=pack("<HHH",0,1,len(sizes))
data=b""
for n in sizes:
    image=BytesIO()
    icon(n).save(image,format="PNG")
    header+=pack("<BBBBHHII",n%256,n%256,0,0,1,32,image.tell(),6+16*len(sizes)+len(data))
    data+=image.getvalue()
Path(__file__).with_name("viz.ico").write_bytes(header+data)
