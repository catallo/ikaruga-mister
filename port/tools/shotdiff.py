import sys,struct
def load(f):
    b=open(f,'rb').read(); off=struct.unpack_from('<I',b,10)[0]; w,h=struct.unpack_from('<ii',b,18); bpp=struct.unpack_from('<H',b,28)[0]
    return w,abs(h),bpp//8,b[off:]
for n in sys.argv[3:]:
    w,h,bp,a=load('%s/shot_%s.bmp'%(sys.argv[1],n)); w2,h2,bp2,b=load('%s/shot_%s.bmp'%(sys.argv[2],n))
    diff=0; big=0; mx=0; rows=set(); cols=[w,0]
    for i in range(0,w*h*bp,bp):
        d=max(abs(a[i]-b[i]),abs(a[i+1]-b[i+1]),abs(a[i+2]-b[i+2]))
        if d:
            diff+=1; mx=max(mx,d)
            if d>16:
                big+=1; p=i//bp; rows.add(p//w); x=p%w; cols[0]=min(cols[0],x); cols[1]=max(cols[1],x)
    print('frame %s: %d of %d pixels differ (%.2f%%), %d by more than 16 levels, largest difference %d%s'%(n,diff,w*h,100.0*diff/(w*h),big,mx,
          '; the big ones in rows %d-%d, columns %d-%d'%(min(rows),max(rows),cols[0],cols[1]) if rows else ''))
