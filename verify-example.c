#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ExampleLayout.h"
#include "InkBlur.h"
#include "TabletLayout.h"
#include "PhoneLayout.h"

static long tested;
static void check(double x,double start,double span,double height,int wide){
    ExampleLayout r=exampleLayout(x,start,span,height,wide);
    assert(r.ruleWidth==2&&r.ruleX==x&&r.ruleY==start+3);
    assert(fabs(r.textX+r.textWidth-(x+span))<.0001);
    assert(r.textWidth>0&&r.textX-r.ruleX==(wide?18:14));
    assert(r.ruleHeight>=0&&r.ruleX+r.ruleWidth<r.textX);
    if(height>6)assert(fabs(r.ruleY+r.ruleHeight-(start+height-3))<.0001);
    else assert(!r.ruleHeight);
    tested++;
}
static void checkBlur(void){
    enum {W=120,H=200};
    static InkPixel pixels[W*H],temp[W*H];
    for(int size=10;size<=46;size++){
        int radius=inkRadius(size),padding=inkMargin(radius);
        memset(pixels,0,sizeof pixels);
        for(int v=45;v<149;v++)for(int u=padding;u<padding+2;u++)
            pixels[v*W+u]=(InkPixel){{166,109,77,166}};
        inkSoften(pixels,temp,W,H,radius);
        // A covered sample diffuses outside the stripe, without a hard
        // boundary at the left edge of the transparent backing image.
        int peak=pixels[95*W+padding].ch[3];
        assert(peak>0&&peak<55&&pixels[95*W+padding-1].ch[3]>0);
        assert(!pixels[95*W].ch[3]&&!pixels[95*W+padding+2+3*radius].ch[3]);
    }
}
int main(void){
    const int widths[]={320,375,393,402,430,440,600,715,716,768,834,970,1024,1194,1366,1389};
    for(int n=0;n<16;n++)for(int pad=0;pad<2;pad++){
        int w=widths[n];
        StudySurface s=studySurface(pad,w,970,0,918);
        double reader=pad?s.readerWidth-s.meaningX:phoneColumn(w,16).span;
        double choices[4]={22,22,22,22};
        QuizLayout quiz=layoutForSurface(s,24,944,choices);
        for(int size=10;size<=26;size++)for(int en=1;en<=7;en++)for(int ko=0;ko<=5;ko++){
            double h=en*ceil(size*1.25)+2+(ko?ko*ceil(size*1.25)+7:0);
            check(0,31,reader,h,s.bookColumns);
            check(0,0,s.promptWidth,h,s.bookColumns);
            check(0,95.5,fmin(740,w-32),h,s.bookColumns);
            check(17,108.5,fmin(740,w-32)-34,h,s.bookColumns);
            check(0,20,reader,0,s.bookColumns);
            QuizLayout after=layoutForSurface(s,24,944,choices);
            assert(after.footerY==quiz.footerY&&after.choicesY==quiz.choicesY);
            for(int i=0;i<4;i++)assert(after.rowY[i]==quiz.rowY[i]);
        }
    }
    checkBlur();
    printf("Example geometry: %ld reader, quiz, preview and empty cases. 37 blur sizes checked.\n",tested);
}
