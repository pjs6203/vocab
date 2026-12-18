#ifndef VOCAB_TABLET_LAYOUT
#define VOCAB_TABLET_LAYOUT
#include "QuizLayout.h"
// All dimensions use window points, not screen pixels. A narrow iPad window
// can have a phone-like width and a much taller available height.
typedef struct {
    int pad,bookColumns,split,large,guide;
    double readerX,readerWidth,wordWidth,meaningX,setupX,setupWidth;
    double headerX,headerWidth,promptX,promptWidth,answersX,answersWidth;
} StudySurface;
static inline double padMin(double a,double b){return a<b?a:b;}
static inline double padMax(double a,double b){return a>b?a:b;}
static inline StudySurface studySurface(int pad,double w,double h,double edge,double room){
    StudySurface s={0};s.pad=pad;
    double safe=w-2*edge;
    double normal=padMin(740,safe-32);
    s.bookColumns=pad&&safe>=716;
    s.readerWidth=s.bookColumns?padMin(1280,safe-2*padMax(28,safe*.042)):normal;
    s.readerX=(w-s.readerWidth)/2;
    if(s.bookColumns){
        s.wordWidth=padMin(352,padMax(196,s.readerWidth*.296));
        s.meaningX=s.wordWidth+padMax(28,s.readerWidth*.038);
    }
    s.setupWidth=s.bookColumns?padMin(s.readerWidth,1080):normal;
    s.setupX=(w-s.setupWidth)/2;
    s.split=pad&&w>h&&safe>=716;
    s.large=pad&&safe>=600;
    s.guide=pad&&safe>=492&&room>=566;
    s.headerWidth=s.split?padMin(1240,safe*.9):s.large?padMin(820,safe*.89):normal;
    s.headerX=s.promptX=s.answersX=(w-s.headerWidth)*.5;
    s.promptWidth=s.answersWidth=s.headerWidth;
    if(s.split){
        double gutter=padMax(46,s.headerWidth*.075);
        s.answersWidth=__builtin_floor((s.headerWidth-gutter)*.475);
        s.promptWidth=s.headerWidth-gutter-s.answersWidth;
        s.answersX=s.headerX+s.headerWidth-s.answersWidth;
    }
    return s;
}
// A fixed working area keeps the title and choices in reach. Long explanations
// and oversized choices scroll inside their own viewports, never under buttons.
static inline QuizLayout layoutForSurface(StudySurface s,double top,double bottom,const double text[4]){
    if(!s.pad)return quizLayout(top,bottom,s.answersWidth,text);
    QuizLayout l={0};
    double room=bottom-top;
    int shortWindow=room<560;
    double gap=shortWindow?8:s.large?14:10;
    double start=top+(shortWindow?62:76);
    double available=padMax(100,bottom-start-(s.guide?50:10));
    double space=shortWindow?10:s.large?22:14;
    l.buttonHeight=shortWindow?46:s.large?58:51;
    l.sideWidth=(s.answersWidth-l.buttonHeight-2*gap)*.5;
    l.starX=l.sideWidth+gap;
    l.nextX=l.starX+l.buttonHeight+gap;
    double rows=shortWindow?50:s.large?padMin(86,padMax(66,room*(s.split?.09:.073))):57;
    double reserved=l.buttonHeight+space;
    double cap=available-reserved;
    double prompt=s.split?0:padMin(s.large?264:219,padMax(61,cap*.37));
    double between=s.split?0:gap;
    double listMax=padMax(40,cap-prompt-between);
    // Compact rows first, before resorting to inner scrolling.
    rows=padMin(rows,padMax(48,(listMax-gap*3)/4));
    for(int k=0;k<4;k++){
        l.rowY[k]=l.choicesContent;
        l.rowHeight[k]=padMax(rows,text[k]+(shortWindow?16:s.large?26:22));
        l.choicesContent+=l.rowHeight[k]+(k<3?gap:0);
    }
    l.choicesHeight=padMin(listMax,l.choicesContent);
    double block=prompt+between+l.choicesHeight+reserved;
    double slack=padMax(0,available-block);
    l.promptY=start+slack*.48;
    l.choicesY=l.promptY+prompt+between;
    l.footerY=l.choicesY+l.choicesHeight+space;
    l.promptHeight=s.split?block:prompt;
    return l;
}
#endif
