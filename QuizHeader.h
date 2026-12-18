#ifndef VOCAB_QUIZ_HEADER
#define VOCAB_QUIZ_HEADER
// Relative to the reading column and the top safe area. The end controls
// keep 44 pt targets, independent of the question, grade and scroll offset.
typedef struct {
    double closeX,gridX,eyeX,voiceX;
    double countX,countY,countW,countH;
    double timerX,timerY,timerW,timerH;
    int stacked;
} QuizHeader;
static inline QuizHeader quizHeader(double width,int mask,int timed,long totalCount){
    QuizHeader h={0};
    h.closeX=-9;
    h.gridX=width-38;
    h.eyeX=h.gridX-44;
    h.voiceX=(mask?h.eyeX:h.gridX)-44;
    h.countX=38;
    double room=h.voiceX-4-h.countX;
    double desired=totalCount>=10000?116:totalCount>=1000?94:totalCount>=100?76:58;
    h.stacked=timed&&room<desired+60;
    h.countY=2;
    h.countW=room-((timed&&!h.stacked)?60:0);
    h.countH=h.stacked?23:44;
    if(timed){
        h.timerX=h.stacked?h.countX:h.voiceX-60;
        h.timerY=h.stacked?25:2;
        h.timerW=h.stacked?room:56;
        h.timerH=h.stacked?21:44;
    }
    return h;
}
static inline int canPronounce(int wordInPrompt,int graded){
    return wordInPrompt||graded;
}
#endif
