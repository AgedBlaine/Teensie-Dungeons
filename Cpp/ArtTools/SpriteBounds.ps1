function Read-Rgba($bitmap) {
    $lock=$bitmap.LockBits([Drawing.Rectangle]::new(0,0,$bitmap.Width,$bitmap.Height),'ReadOnly','Format32bppArgb')
    $bytes=[byte[]]::new($lock.Stride*$lock.Height)
    [Runtime.InteropServices.Marshal]::Copy($lock.Scan0,$bytes,0,$bytes.Length)
    $bitmap.UnlockBits($lock)
    return ,$bytes
}
if(!('SpriteBounds' -as [type])){
Add-Type -TypeDefinition @'
using System;
public static class SpriteBounds {
    public static int[] Find(byte[] p,int w,int x0,int y0,int x1,int y1) {
        int l=x1,r=x0,t=y1,b=y0;
        for(int y=y0;y<y1;y++) for(int x=x0;x<x1;x++){
            if(p[4*(x+y*w)+3]<70) continue;
            l=Math.Min(l,x);r=Math.Max(r,x);t=Math.Min(t,y);b=Math.Max(b,y);
        }
        return new[]{l,t,r+1,b+1};
    }
    public static void Verify(byte[] a,byte[] b,int w,int x0,int y0,int x1,int y1) {
        for(int y=y0;y<y1;y++) for(int x=x0;x<x1;x++)
            for(int c=0;c<4;c++) {
                int i=4*(x+y*w)+c;
                if(a[i]!=b[i]) throw new Exception("Unexpected pixel change "+x+","+y);
            }
    }
}
'@
}
