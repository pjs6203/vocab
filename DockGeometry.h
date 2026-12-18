// All positions use UIKit points. Remain continuous between integral tab indices.
typedef struct { double x,y,w,h,slot,foot; } DockMetrics;
typedef struct { double x,y,w,h; } LensMetrics;
static inline double clampTab(double x){return x<0?0:x>3?3:x;}
static inline long nearestTab(double p){return (long)(clampTab(p)+.5);}
static inline DockMetrics dockMetrics(double width,double usable,double top,double bottom){
    double w=usable>432?432:usable-(usable>=340?12:0), h=bottom-top<510?56:66;
    double y=bottom-h-3;
    return (DockMetrics){(width-w)*.5,y,w,h,(w-10)*.25,bottom-y+10};
}
static inline LensMetrics lensMetrics(DockMetrics d,double pos){
    double p=clampTab(pos),frac=p-(long)p;
    double stretch=4*frac*(1-frac)*d.slot*.14;
    return (LensMetrics){5+d.slot*p-stretch*.5,5,d.slot+stretch,d.h-10};
}
static inline double trackTab(DockMetrics d,double x){return clampTab((x-5)/d.slot-.5);}
// For a distant button tap, show exactly one neighboring page. The original
// index of that page is restored after UIKit stops scrolling.
typedef struct {long from,adjacent,to;} TabFlight;
static inline TabFlight flightFor(long from,long to) {
    long d=to-from;
    return (TabFlight){from,from+(d>0?1:d<0?-1:0),to};
}
static inline long tabAtSlot(TabFlight f,long slot) {
    return slot==f.adjacent?f.to:slot==f.to?f.adjacent:slot;
}
static inline double displayPosition(TabFlight f,double offset) {
    double p=clampTab(offset);long n=(long)p;
    long a=tabAtSlot(f,n),b=tabAtSlot(f,n+1);
    return a+(p-n)*(b-a);
}

// Independent of display refresh, including variable refresh and dropped frames.
// x and v are measured in page widths and page widths per second.
typedef struct {double x,v,goal,age;} PageSpring;
static inline PageSpring pageSpring(double from,double to,double speed){
    const double gap=to-from;
    // A reversal may initially continue in the old direction. Slow it enough
    // to keep the old pane onscreen until the spring reverses.
    double limit=__builtin_fabs(gap)*26;
    if(limit>10)limit=10;
    if(speed>limit)speed=limit;
    if(speed< -limit)speed=-limit;
    return (PageSpring){from,speed,to,0};
}
static inline int stepPage(PageSpring *s,double dt){
    if(dt<0)dt=0;
    s->age+=dt;
    const double rate=26,delta=s->x-s->goal,b=s->v+rate*delta,f=__builtin_exp(-rate*dt);
    s->x=clampTab(s->goal+(delta+b*dt)*f);
    s->v=(s->v-rate*b*dt)*f;
    if(s->age>.42||(__builtin_fabs(s->x-s->goal)<.0007&&__builtin_fabs(s->v)<.025)){
        s->x=s->goal;s->v=0;return 1;
    }
    return 0;
}
static inline double tabBlend(TabFlight route,double slot,long tab){
    double u=1-__builtin_fabs(clampTab(slot)-tabAtSlot(route,tab));
    if(u<=0)return 0;
    return u*u*(3-2*u);
}
// A jump over multiple tabs produces a single expanding then contracting
// highlight. Only the two visible pages participate in the color transition.
static inline LensMetrics travelLens(DockMetrics d,double p,double physical,double speed){
    double frac=physical-(long)physical;
    double travel=4*frac*(1-frac);
    double width=d.slot*(.18*travel+.025*__builtin_fmin(4.,__builtin_fabs(speed))*travel);
    double mid=5+d.slot*(clampTab(p)+.5);
    double delta=__builtin_fmin(width,2*d.slot*__builtin_fmin(p,3-p));
    double h=d.h-10-2.4*travel;
    return (LensMetrics){mid-.5*(d.slot+delta),(d.h-h)*.5,d.slot+delta,h};
}
