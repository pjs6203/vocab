#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "DockGeometry.h"
#include "MenuMetrics.h"
static int equal(double a,double b){return fabs(a-b)<1e-7;}
int main(void){
    const double screens[][5]={
        {320,568,20,0,0},{375,667,20,0,0},{375,812,44,34,0},
        {390,844,47,34,0},{393,852,59,34,0},{402,874,62,34,0},
        {414,896,48,34,0},{428,926,47,34,0},{430,932,59,34,0},{440,956,62,34,0},
        {768,1024,24,20,0},{834,1194,24,20,0},{1024,768,24,20,0},
        {1366,1024,24,20,0},{852,393,0,21,59},{350,510,24,20,0}
    };
    int count=sizeof(screens)/sizeof(*screens);
    for(int k=0;k<count;k++){
        const double *s=screens[k];
        double w=s[0],h=s[1],top=s[2],bottom=h-fmax(6,s[3]);
        double usable=w-2*fmax(16+s[4],(w-740)*.5);
        DockMetrics d=dockMetrics(w,usable,top,bottom);
        assert(equal(d.x*2+d.w,w)&&d.w<=usable&&d.w<=476);
        assert(d.x>=s[4]+16&&d.y+d.h<bottom&&d.h>=44&&d.slot>=44);
        double quizY=bottom-60-d.foot;
        assert(quizY+51+10<=d.y&&quizY>top+56+72);
        assert(equal(h-(h-d.y+12),d.y-12));
        double lastLeft=-1,lastRight=-1;
        for(int n=0;n<=3000;n++){
            double p=n*.001;
            LensMetrics l=lensMetrics(d,p);
            assert(l.x>=4.999&&l.x+l.w<=d.w-4.999);
            assert(l.x>lastLeft&&l.x+l.w>lastRight);
            lastLeft=l.x;lastRight=l.x+l.w;
            assert(equal(l.y*2+l.h,d.h)&&l.h>=44&&equal(trackTab(d,l.x+l.w*.5),p));
            assert(nearestTab(p)>=0&&nearestTab(p)<4);
        }
        assert(equal(trackTab(d,-100),0)&&equal(trackTab(d,w+100),3));
        for(int icon=0;icon<=38;icon+=38)for(int name=10;name<900;name+=55)for(int value=0;value<650;value+=32){
            RowPlan layout=planRow(usable,16,icon,name,value,1);
            assert(layout.titleW>0&&layout.titleX+layout.titleW<=layout.arrowX-7.99);
            assert(layout.valueW>=0&&layout.valueX+layout.valueW<=layout.arrowX-7.99);
            if(layout.stacked)assert(layout.titleX==layout.valueX);
            else if(value)assert(layout.titleX+layout.titleW+10<=layout.valueX+.001);
        }
        for(int i=0;i<4;i++)for(int j=0;j<4;j++){
            TabFlight f=flightFor(i,j);
            assert(f.from==i&&f.to==j&&fabs(f.adjacent-i)<=1);
            assert(tabAtSlot(f,f.adjacent)==j);
            for(int n=0;n<4;n++)assert(tabAtSlot(f,tabAtSlot(f,n))==n);
            for(int freq=0;freq<4;freq++){
                PageSpring s=pageSpring(i,f.adjacent,0);
                int frame=0,done=0;
                while(!done){
                    double dt=freq==0?1./60:freq==1?1./120:freq==2?1./30:(frame%3==2?.026:.009);
                    double before=s.x;done=stepPage(&s,dt);
                    assert(s.x>=0&&s.x<=3&&frame++<70);
                    assert(fabs(s.x-s.goal)<=fabs(before-s.goal)+1.e-8);
                    double p=displayPosition(f,s.x);
                    LensMetrics l=travelLens(d,p,s.x,s.v);
                    assert(l.x>=4.999&&l.x+l.w<=d.w-4.999&&l.h>41);
                    double sum=0;
                    for(int tab=0;tab<4;tab++){
                        double weight=tabBlend(f,s.x,tab);sum+=weight;
                        if(tab!=i&&tab!=j)assert(weight==0);
                    }
                    assert(equal(sum,1));
                    if(frame==3){
                        PageSpring reverse=pageSpring(s.x,i,s.v);
                        int n=0;while(!stepPage(&reverse,dt)){assert(++n<65&&reverse.x>=0&&reverse.x<=3);}
                        assert(equal(reverse.x,i));
                    }
                }
                assert(s.age<=.46&&equal(displayPosition(f,s.x),j)&&equal(s.v,0));
            }
            for(int n=0;n<=100;n++){
                double t=n*.01;
                assert(equal(displayPosition(f,i+t*(f.adjacent-i)),i+t*(j-i)));
            }
        }
    }
    for(int n=0;n<300;n++)for(int speed=-35;speed<=35;speed+=5){
        double x=n*.01;PageSpring s=pageSpring(x,nearestTab(x),speed);
        while(!stepPage(&s,1./120))assert(s.x>=0&&s.x<=3);
        assert(equal(s.x,nearestTab(x)));
    }
    puts("Tab dynamics at 30/60/120 Hz and variable frame times passed. No inactive tab receives transient selection. 4500 release velocities and adaptive row columns checked.");
    printf("Checked %d viewport and safe-area combinations, lens continuity, edge clamping, quiz clearance and all 16 tab routes.\n",count);
}
