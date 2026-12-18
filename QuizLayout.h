#ifndef VOCAB_QUIZ_LAYOUT
#define VOCAB_QUIZ_LAYOUT
// Heights and offsets in points. Only the available space and four measured
// answer strings enter this calculation. Grading cannot shift the buttons.
typedef struct {
    double promptY, promptHeight, choicesY, choicesHeight, choicesContent;
    double rowY[4], rowHeight[4], footerY, buttonHeight, sideWidth, starX, nextX;
} QuizLayout;
static inline QuizLayout quizLayout(double topInset,double safeBottom,double availableWidth,const double textHeight[4]){
    QuizLayout l={0};
    double safeHeight=safeBottom-topInset;
    int compact=safeHeight<610;
    double gap=compact?7:10;
    double minRow=compact?50:57;
    double gutter=compact?9:14;
    l.buttonHeight=compact?48:51;
    l.footerY=safeBottom-l.buttonHeight-(compact?6:9);
    l.sideWidth=(availableWidth-l.buttonHeight-2*gap)*.5;
    l.starX=l.sideWidth+gap;
    l.nextX=l.starX+l.buttonHeight+gap;
    l.promptY=topInset+60;
    double available=l.footerY-gutter-l.promptY;
    double reserve=available*.36;
    if(reserve>248)reserve=248;
    if(reserve<110)reserve=available<260?available*.42:110;
    double maxChoices=available-reserve-gap;
    for(int k=0;k<4;k++){
        double h=textHeight[k]+(compact?18:23);
        l.rowY[k]=l.choicesContent;
        l.rowHeight[k]=h<minRow?minRow:h;
        l.choicesContent+=l.rowHeight[k]+(k<3?gap:0);
    }
    l.choicesHeight=l.choicesContent<maxChoices?l.choicesContent:maxChoices;
    l.choicesY=l.footerY-gutter-l.choicesHeight;
    l.promptHeight=l.choicesY-gap-l.promptY;
    return l;
}
// A delayed test never discloses the grade during play.
enum { QNeutral, QSelected, QRight, QWrong };
static inline int choiceAppearance(int visible,int instant,long selected,long key,long index){
    if(!visible||selected<0)return QNeutral;
    if(!instant)return index==selected?QSelected:QNeutral;
    if(index==key)return QRight;
    return index==selected?QWrong:QNeutral;
}
static inline int showAnswer(int instant,long selected){return instant&&selected>=0;}
#endif
