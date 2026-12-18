#ifndef VOCAB_PHONE_LAYOUT
#define VOCAB_PHONE_LAYOUT
// Pure geometry shared by row measurement, display and the standalone tests.
// A tablet in a compact window is still a tablet.
typedef struct { double word,meaning,example,translation; } ReadingType;
static inline int legacyType(long word,long meaning,long example){
    return word==28&&meaning==16&&example==14;
}
static inline ReadingType readingType(int pad,int explicitSize,long word,long meaning,long example){
    if(!pad&&!explicitSize&&legacyType(word,meaning,example))
        return (ReadingType){23,15,13.5,13};
    return (ReadingType){word,meaning,example+(!pad&&example==13?.5:0),example};
}
typedef struct {
    double start,end,span,soundX,starX,titleWidth;
} PhoneColumn;
static inline PhoneColumn phoneColumn(double screen,double inset){
    double x=inset+2,end=screen-x;
    double star=end-33;
    if(star+40>screen)star=screen-40;
    return (PhoneColumn){x,end,end-x,star-42,star,star-48-x};
}
typedef struct {
    double wordY,wordH,posX,posY,actionY,bodyY;
    int below;
} PhoneTitle;
static inline double phoneMax(double a,double b){return a>b?a:b;}
static inline PhoneTitle phoneTitle(PhoneColumn c,int tight,double wordW,double wordH,
        double firstHeight,double posW,double posH){
    PhoneTitle t={0};
    t.wordY=tight?9:16;t.wordH=wordH;
    double center=phoneMax(21,t.wordY+firstHeight*.5);
    t.actionY=center-21;
    double end=t.wordY+wordH;
    if(posW>0){
        t.below=wordH>firstHeight+1||wordW+9+posW>c.titleWidth;
        t.posX=t.below?c.start:c.start+wordW+9;
        t.posY=t.below?end+1:center-posH*.5+(firstHeight-posH)*.27;
        end=phoneMax(end,t.posY+posH);
    }
    t.bodyY=phoneMax(t.actionY+42,end+(tight?2:5));
    return t;
}
// A group stays intact if it fits anywhere on a fresh line. Only the second
// term in an oversized group can wrap to the next line, aligned to the first.
typedef struct {double x,y,w,h;} PhoneSlot;
typedef struct {
    PhoneSlot caption,term[2];
    double endX,endY;
    int continued;
} PhoneGroup;
static inline PhoneGroup phoneGroup(double width,double baseY,double previousEnd,
        double caption,int count,const double termW[2],const double termH[2],double minimum){
    PhoneGroup g={0};
    double total=caption+termW[0]+(count>1?16+termW[1]:0);
    double start=previousEnd>0&&previousEnd+20+total<=width?previousEnd+20:0;
    g.continued=start>0;
    double y=baseY+(previousEnd>0&&!g.continued?minimum:0);
    double x=start+caption,h=minimum;
    g.caption=(PhoneSlot){start,y,caption,minimum};
    for(int i=0;i<count;i++){
        if(i&&x+16+termW[i]>width+.001){
            y+=h;x=caption;h=minimum;
        }else if(i)x+=16;
        h=phoneMax(h,termH[i]);
        g.term[i]=(PhoneSlot){x,y,termW[i],termH[i]};
        x+=termW[i];
    }
    g.endX=x;g.endY=y+h;
    return g;
}
#endif
