"""Generate temporary beta shell logos, using original geometric gel artwork."""
import sys, pathlib, struct, zlib, math
out = pathlib.Path(sys.argv[1])
def chunk(tag,data):
    return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
def icon(n):
    raw=bytearray()
    for y in range(n):
        raw.append(0)
        for x in range(n):
            rgb=[0,0,0]
            for sy in (.25,.75):
                for sx in (.25,.75):
                    u=(x+sx)/n; v=(y+sy)/n
                    c=(27,14,29)
                    for cx,cy,rx,ry,base in ((.62,.63,.27,.23,(115,212,190)),(.40,.43,.27,.24,(249,155,191))):
                        dx=(u-cx)/rx; dy=(v-cy)/ry
                        a=math.atan2(dy,dx)
                        if dx*dx+dy*dy < (1+.07*math.sin(5*a)+.04*math.cos(3*a))**2:
                            h=max(0,1-((dx+.3)**2+(dy+.45)**2)*5)
                            c=tuple(round(k+(255-k)*h*.55) for k in base)
                    for i in range(3): rgb[i]+=c[i]
            raw.extend(round(k/4) for k in rgb)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack(">IIBBBBB",n,n,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
for name,n in (("StoreLogo.png",100),("Logo.png",150),("SmallLogo.png",44),("LargeLogo.png",480)):
    (out/name).write_bytes(icon(n))
