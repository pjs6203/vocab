#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "InkBlur.h"

enum { W=257,H=177 };
static InkPixel px[H*W],temp[H*W];
static int alpha(int x,int y){return px[y*W+x].ch[3];}
int main(void){
    assert(sizeof(InkPixel)==4);
    for(int size=10;size<=46;size++){
        int r=inkRadius(size),pad=inkMargin(r);
        assert(r>=3&&r<=7&&pad>3*r);
        memset(px,0,sizeof px);
        inkSoften(px,temp,W,H,r);
        for(int i=0;i<W*H;i++)for(int c=0;c<4;c++)assert(!px[i].ch[c]);
        // A glyph-like vertical stroke on a transparent backing.
        int mid=W/2,cy=H/2;
        for(int y=cy-20;y<=cy+20;y++)for(int x=mid-2;x<=mid+2;x++)
            px[y*W+x]=(InkPixel){{230,185,110,255}};
        inkSoften(px,temp,W,H,r);
        assert(alpha(mid,cy)>0&&alpha(mid,cy)<255&&alpha(mid+3,cy)>0);
        for(int x=1;x<mid;x++){
            assert(alpha(mid-x,cy)==alpha(mid+x,cy));
            assert(alpha(mid+x,cy)<=alpha(mid+x-1,cy));
        }
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            InkPixel p=px[y*W+x];
            for(int c=0;c<3;c++)assert(p.ch[c]<=p.ch[3]);
            if(x<mid-2-3*r||x>mid+2+3*r||y<cy-20-3*r||y>cy+20+3*r)assert(p.ch[3]==0);
        }
        // Equivalent strokes at the two line edges and at the center must
        // have identical output, down to their last nonzero alpha sample.
        memset(px,0,sizeof px);
        int xs[]={pad,mid-2,W-pad-5};
        for(int n=0;n<3;n++)for(int y=cy-20;y<=cy+20;y++)
            for(int x=xs[n];x<xs[n]+5;x++)px[y*W+x]=(InkPixel){{230,185,110,255}};
        inkSoften(px,temp,W,H,r);
        assert(alpha(pad-1,cy)>0 && alpha(W-pad,cy)>0);
        assert(alpha(pad-r,cy)>0 && alpha(W-1-pad+r,cy)>0);
        for(int y=0;y<H;y++){
            for(int dx=-3*r;dx<=4+3*r;dx++)for(int n=0;n<3;n++)
                assert(!memcmp(&px[y*W+xs[1]+dx],&px[y*W+xs[n]+dx],sizeof(InkPixel)));
            assert(!alpha(0,y)&&!alpha(W-1,y));
            for(int x=1;x<=pad;x++){
                assert(alpha(x-1,y)<=alpha(x,y));
                assert(alpha(x,y)==alpha(W-1-x,y));
            }
        }
        for(int x=0;x<W;x++)assert(!alpha(x,0)&&!alpha(x,H-1));
    }
    puts("Transparent blur passed for 37 type sizes: empty surface, stroke falloff, symmetry, premultiplied colors and identical left/center/right diffusion.");
}
