import struct, sys, json
def parse(path):
    d = open(path,'rb').read()
    assert d[:4]==b'RSY\0'
    ver, tool, _, ntr, rev = struct.unpack_from('<HHHBB', d, 4)
    pos = 16; tracks=[]
    for _ in range(ntr):
        rsize, fuzz, nsec, flags, tlen, tnum, ttype = struct.unpack_from('<IIHHHBB', d, pos)
        t = dict(track=tnum&0x7f, side=tnum>>7, nsec=nsec, flags=flags, tlen=tlen, fuzzy=fuzz, sectors=[])
        p = pos+16
        if flags & 1:
            descs=[]
            for i in range(nsec):
                off,bitpos,rtime,it,isd,ino,isz,crc,fdc,_ = struct.unpack_from('<IHHBBBBHBB', d, p); p+=16
                descs.append((off,bitpos,rtime,it,isd,ino,isz,crc,fdc))
            p += fuzz
            base = p
            if flags & 0x40:
                if flags & 0x80: t['sync']=struct.unpack_from('<H',d,p)[0]; p+=2
                isz2 = struct.unpack_from('<H',d,p)[0]; p+=2
                t['image']=d[p:p+isz2]
            for (off,bitpos,rtime,it,isd,ino,isz,crc,fdc) in descs:
                size = 128<<(isz&3)
                t['sectors'].append(dict(id_track=it,id_side=isd,num=ino,size=size,fdc=fdc,rtime=rtime,data=d[base+off:base+off+size]))
        else:
            for i in range(nsec):
                t['sectors'].append(dict(id_track=t['track'],id_side=t['side'],num=i+1,size=512,fdc=0,rtime=0,data=d[p+i*512:p+(i+1)*512]))
        tracks.append(t); pos += rsize
    return dict(version=ver,tool=tool,rev=rev,tracks=tracks)
if __name__=='__main__':
    r=parse(sys.argv[1])
    print('ver',r['version'],'tool',r['tool'],'rev',r['rev'],'tracks',len(r['tracks']))
    for t in r['tracks']:
        secs=' '.join(f"{s['id_track']}/{s['id_side']}/{s['num']}:{s['size']}{'!%02x'%s['fdc'] if s['fdc'] else ''}" for s in t['sectors'])
        print(f"T{t['track']:02d}S{t['side']} fl={t['flags']:02x} len={t['tlen']} fz={t['fuzzy']} img={len(t.get('image',b''))} n={t['nsec']} | {secs}")
