#ifndef VOCAB_DETAIL_LAYOUT
#define VOCAB_DETAIL_LAYOUT
#include "TabletLayout.h"
#include "PhoneLayout.h"

// Use the actual window's safe area, including during iPad multitasking.
typedef struct { double x,span,first,gap,second; int split; } StudyPanes;
static inline StudyPanes studyPanes(StudySurface s,double window,int settingsPage,int hasCompanion) {
    int split=s.bookColumns&&hasCompanion;
    double span=split?(settingsPage?s.setupWidth:padMin(s.readerWidth,1140)):padMin(s.setupWidth,740);
    double gap=split?padMin(64,padMax(30,span*.055)):0;
    double first=span;
    if(split) first=settingsPage?padMin(318,padMax(248,__builtin_floor(span*.32))):__builtin_floor((span-gap)*.51);
    return (StudyPanes){(window-span)*.5,span,first,gap,split?span-first-gap:0,split};
}
static inline PhoneColumn detailColumn(double width) {
    return (PhoneColumn){0,width,width,width-86,width-42,width-96};
}
typedef struct { double x,wordWidth,meaningX,meaningWidth,arrowX; } RelatedColumns;
static inline RelatedColumns relatedColumns(double width,double longest) {
    double edge=width-21,gap=width<350?12:18;
    double left=padMin((edge-gap)*.45,padMax((edge-gap)*.31,longest+2));
    return (RelatedColumns){0,left,left+gap,edge-left-gap,width-11};
}
typedef struct { double height,wordY,meaningY,meaningX,meaningWidth; int stacked; } RelatedRow;
static inline RelatedRow relatedRow(RelatedColumns c,double wordW,double wordH,double meaningH,int pad) {
    int stacked=wordW>c.wordWidth;
    double needed=stacked?wordH+meaningH+4:padMax(wordH,meaningH);
    double h=padMax(pad?57:49,needed+(pad?23:19));
    return (RelatedRow){h,stacked?(h-needed)*.5:(h-wordH)*.5,
            stacked?(h-needed)*.5+wordH+4:(h-meaningH)*.5,
            stacked?0:c.meaningX,stacked?c.meaningX+c.meaningWidth:c.meaningWidth,stacked};
}
static inline long selectedRelation(long previous,long available) {
    return previous>=0&&previous<available?previous:0;
}
#endif
