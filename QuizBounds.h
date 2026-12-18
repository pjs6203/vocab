#ifndef VOCAB_QUIZ_BOUNDS
#define VOCAB_QUIZ_BOUNDS
// Used at the persistence boundary and again for live keyboard/touch events.
static inline int validQuizPosition(long index,long questions,long answers){
    return index>=0&&index<questions&&questions==answers;
}
static inline int validQuizChoices(long count,long correct,long picked){
    return count==4&&correct>=0&&correct<count&&picked>=-1&&picked<count;
}
#endif
