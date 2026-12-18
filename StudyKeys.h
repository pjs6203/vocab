#ifndef VOCAB_STUDY_KEYS
#define VOCAB_STUDY_KEYS
// Physical UIKeyboardHIDUsage values also work with a Korean input source.
typedef enum { StudyIgnore,StudyOne,StudyTwo,StudyThree,StudyFour,StudyStar,
               StudyMask,StudyPrev,StudyNext,StudyEnter,StudySpeak,StudyUp,StudyDown } StudyKey;
static inline StudyKey studyKey(unsigned long code,unsigned long flags){
    // Do not claim Command, Control, Option or Shift shortcuts. Caps Lock
    // and the numeric-pad flag do not affect physical study keys.
    if(flags&(0xFUL<<17))return StudyIgnore;
    if(code>=0x1e&&code<=0x21)return (StudyKey)(StudyOne+code-0x1e);
    if(code>=0x59&&code<=0x5c)return (StudyKey)(StudyOne+code-0x59);
    switch(code){
        case 0x09:case 0x55:return StudyStar; // F / keypad *
        case 0x2c:return StudyMask;
        case 0x51:return StudyDown;
        case 0x52:return StudyUp;
        case 0x50:return StudyPrev;
        case 0x4f:return StudyNext;
        case 0x28:case 0x58:return StudyEnter;
        case 0x13:return StudySpeak; // P
        default:return StudyIgnore;
    }
}
typedef enum { StudyNoAction,StudyChoose,StudyReveal,StudyFavorite,StudyMoveBack,
               StudyMoveAhead,StudyConfirm,StudyPronounce } StudyAction;
static inline StudyAction studyAction(StudyKey key,int visible,int locked,int mask,int sound,
                                      long index,long count){
    if(index<0||index>=count)return StudyNoAction;
    if(key>=StudyOne&&key<=StudyFour)
        return !visible?StudyReveal:locked?StudyNoAction:StudyChoose;
    switch(key){
        case StudyStar:return StudyFavorite;
        case StudyMask:return mask?StudyReveal:StudyNoAction;
        case StudyPrev:return index?StudyMoveBack:StudyNoAction;
        case StudyNext:return index+1<count?StudyMoveAhead:StudyNoAction;
        case StudyEnter:return index+1<count?StudyMoveAhead:StudyConfirm;
        case StudySpeak:return sound?StudyPronounce:StudyNoAction;
        default:return StudyNoAction;
    }
}
#endif
