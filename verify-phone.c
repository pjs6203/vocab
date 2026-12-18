#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "PhoneLayout.h"
#include "TabletLayout.h"

static int headers,groups,fonts;
static void checkType(void){
    for(long w=16;w<=46;w++)for(long d=10;d<=28;d++)for(long e=10;e<=26;e++){
        for(int explicitlyChosen=0;explicitlyChosen<=1;explicitlyChosen++){
            ReadingType pad=readingType(1,explicitlyChosen,w,d,e);
            assert(pad.word==w&&pad.meaning==d&&pad.example==e&&pad.translation==e);
            ReadingType r=readingType(0,explicitlyChosen,w,d,e);
            if(!explicitlyChosen&&w==28&&d==16&&e==14){
                assert(r.word==23&&r.meaning==15&&r.example==13.5&&r.translation==13);
            }else{
                assert(r.word==w&&r.meaning==d&&r.translation==e);
                assert(r.example==e+(e==13?.5:0));
            }
            fonts++;
        }
    }
}
static void header(PhoneColumn c,int tight,double w,double h,double first,double pos){
    PhoneTitle t=phoneTitle(c,tight,w,h,first,pos,pos>0?16:0);
    assert(c.titleWidth+c.start<=c.soundX-6);
    assert(c.soundX+40<c.starX);
    assert(t.actionY>=0&&t.actionY+42<=t.bodyY);
    assert(t.wordY+t.wordH<=t.bodyY&&t.wordH>=first);
    if(pos>0){
        assert(t.posX>=c.start&&t.posX+pos<=c.start+c.titleWidth);
        assert(t.posY>=0&&t.posY+16<=t.bodyY);
        if(t.below)assert(t.posY>=t.wordY+t.wordH&&t.posX==c.start);
        else assert(t.posX>=c.start+w+9&&h==first);
    }
    headers++;
}
static void validate(PhoneGroup g,int count,double span){
    assert(g.caption.x>=0&&g.caption.x+g.caption.w<=g.term[0].x);
    for(int k=0;k<count;k++){
        PhoneSlot s=g.term[k];
        assert(s.x>=g.caption.w&&s.x+s.w<=span+.001&&s.y+s.h<=g.endY);
        if(k)assert(s.x-5>=g.term[0].x+g.term[0].w+5||s.y>=g.term[0].y+g.term[0].h);
    }
}
static void checkLinks(double span,double minH){
    double samples[]={36,57,79,112,span-40};
    for(int i=0;i<5;i++)for(int j=0;j<5;j++)for(int k=0;k<5;k++){
        double widths[2]={samples[i],samples[j]},heights[2]={i==4?56:minH,j==4?61:minH};
        PhoneGroup a=phoneGroup(span,7,0,40,2,widths,heights,minH);
        validate(a,2,span);
        int simple=a.endY==a.caption.y+minH;
        widths[0]=samples[k];heights[0]=k==4?60:minH;
        PhoneGroup b=phoneGroup(span,simple?a.endY-minH:a.endY,simple?a.endX:0,40,1,widths,heights,minH);
        validate(b,1,span);
        if(b.continued)assert(simple&&b.caption.x>=a.endX+20&&b.caption.y==a.caption.y);
        else assert(b.caption.y>=a.endY);
        if(simple&&a.endX+20+40+widths[0]<=span)assert(b.continued);
        groups++;
    }
}
int main(void){
    checkType();
    int widths[]={320,360,375,390,393,402,414,428,430,440};
    for(int i=0;i<10;i++){
        double w=widths[i];
        StudySurface phone=studySurface(0,w,874,0,760);
        for(int detail=0;detail<2;detail++){
            double screen=detail?phone.readerWidth:w;
            PhoneColumn c=phoneColumn(screen,detail?0:phone.readerX);
            assert(c.start== (detail?2:18)&&c.starX+40<=screen);
            if(!detail)assert(c.starX+20==w-31&&c.soundX+20==w-73);
            for(int tight=0;tight<2;tight++){
                checkLinks(c.span,tight?24:28);
                for(int pt=16;pt<=46;pt++){
                    double line=ceil(pt*1.2);
                    double pos[]={0,14,25,36};
                    for(int n=0;n<4;n++){
                        for(double span=18;span<c.titleWidth;span+=11)header(c,tight,span,line,line,pos[n]);
                        for(int rows=1;rows<=8;rows++)header(c,tight,c.titleWidth,rows*line,line,pos[n]);
                    }
                }
            }
        }
    }
    PhoneColumn c=phoneColumn(402,16);
    assert(c.span==366&&c.starX+20==371&&c.soundX+20==329);
    PhoneTitle b=phoneTitle(c,0,98,28,28,22,16);
    assert(!b.below&&b.posX==125&&b.bodyY>=48&&b.bodyY<=52);
    double w[]={63,57},h[]={28,28};
    PhoneGroup synonyms=phoneGroup(366,0,0,40,2,w,h,28);
    PhoneGroup confused=phoneGroup(366,0,synonyms.endX,40,1,w,h,28);
    assert(confused.continued&&synonyms.caption.y==confused.caption.y);
    printf("Phone B – %d header layouts, %d related-word groups and %d phone/tablet type profiles passed.\n",headers,groups,fonts);
}
