#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "StudyKeys.h"
#include "QuizBounds.h"
#include "CardState.h"
#include "TabletLayout.h"
#include "QuizHeader.h"
#include "DockGeometry.h"

static int checks;
static void exercise(int pad,int w,int h,double edge,double top,double home,int dump){
    double bottom=h-home,room=bottom-top;
    StudySurface s=studySurface(pad,w,h,edge,room);
    assert(s.headerX>=edge+15.99&&s.readerX>=edge+15.99);
    assert(s.promptX>=s.headerX&&s.answersX+s.answersWidth<=w-edge-15.99);
    assert(s.readerWidth+2*s.readerX<=w+.01);
    assert(s.setupWidth+2*s.setupX<=w+.01);
    if(s.bookColumns){
        assert(pad&&s.wordWidth>=196&&s.meaningX-s.wordWidth>=27.99);
        assert(s.readerWidth-s.meaningX>=414&&s.readerWidth-s.meaningX+46<1100);
        assert((s.setupWidth-42)*.46>=280);
    }
    if(pad&&w>h&&w-2*edge>=716)assert(s.split);
    if(s.split){
        assert(pad&&w>h&&s.answersWidth>280);
        assert(s.promptWidth>306&&s.answersX>=s.promptX+s.promptWidth+45.99);
    }else assert(s.promptX==s.answersX&&s.promptWidth==s.answersWidth);
    if(!pad)assert(!s.bookColumns&&!s.guide&&!s.split&&!s.large);
    QuizHeader q=quizHeader(s.headerWidth,1,1,14475);
    assert(q.countW>0&&q.voiceX>=q.countX+q.countW);
    assert(q.gridX+44+s.headerX<=w-edge&&s.headerX+q.closeX>=edge);
    for(int n=0;n<5;n++){
        double text[4]={21,21,21,21};
        if(n==1)text[2]=84;
        if(n==2)text[0]=420;
        if(n==3)text[0]=text[1]=text[2]=text[3]=260;
        if(n==4){text[0]=1600;text[1]=36;text[2]=84;text[3]=57;}
        QuizLayout l=layoutForSurface(s,top,bottom,text);
        if(!pad){
            QuizLayout phone=quizLayout(top,bottom,s.headerWidth,text);
            assert(!memcmp(&phone,&l,sizeof(l)));
        }
        assert(l.promptY>=top+59.999&&l.promptHeight>45);
        assert(l.choicesHeight>38&&l.choicesHeight<=l.choicesContent+.01);
        assert(l.choicesY>=top+60-.01);
        assert(l.choicesY+l.choicesHeight<l.footerY);
        assert(l.footerY+l.buttonHeight+(s.guide?40:0)<=bottom+.01);
        assert(l.buttonHeight>=44&&l.sideWidth>=44);
        assert(l.sideWidth<l.starX&&l.starX+l.buttonHeight<l.nextX);
        assert(fabs(l.nextX+l.sideWidth-s.answersWidth)<.01);
        if(s.split){
            assert(fabs(l.promptY-l.choicesY)<.01);
            assert(fabs(l.promptY+l.promptHeight-l.footerY-l.buttonHeight)<.01);
        }else assert(l.promptY+l.promptHeight<l.choicesY);
        for(int k=0;k<4;k++){
            assert(l.rowHeight[k]>=48&&l.rowHeight[k]>=text[k]);
            if(k)assert(l.rowY[k]>l.rowY[k-1]+l.rowHeight[k-1]);
        }
        assert(fabs(l.rowY[3]+l.rowHeight[3]-l.choicesContent)<.01);
        if(n==0&&pad&&room>=600){
            assert(fabs(l.choicesHeight-l.choicesContent)<.01);
            if(!s.split)assert(l.choicesY-l.promptY<=280);
        }
        if((n==4||(n==3&&room<1220))&&pad)assert(l.choicesHeight<l.choicesContent);
        if(!n&&dump)printf("%d x %d: %s, prompt (%.1f, %.1f, %.1f, %.1f), answers (%.1f, %.1f, %.1f, %.1f), footer Y %.1f\n",w,h,s.split?"split":"stack",s.promptX,l.promptY,s.promptWidth,l.promptHeight,s.answersX,l.choicesY,s.answersWidth,l.choicesHeight,l.footerY);
        checks++;
    }
}
static void keys(void){
    for(int i=0;i<4;i++){
        StudyKey k=studyKey(30+i,0);
        assert(k==StudyOne+i&&k==studyKey(89+i,1u<<21));
        for(int shifted=17;shifted<=20;shifted++)assert(studyKey(30+i,1u<<shifted)==StudyIgnore);
        for(int m=0;m<2;m++)for(int instant=0;instant<2;instant++)for(int chosen=-1;chosen<4;chosen++){
            StudyAction a=studyAction(k,!m,showAnswer(instant,chosen),m,0,3,20);
            assert(a==(m?StudyReveal:(instant&&chosen>=0?StudyNoAction:StudyChoose)));
        }
    }
    assert(studyKey(9,0)==StudyStar&&studyKey(9,1ul<<16)==StudyStar);
    assert(studyKey(9,1ul<<20)==StudyIgnore&&studyKey(85,0)==StudyStar);
    assert(studyKey(34,0)==StudyIgnore&&studyKey(0,0)==StudyIgnore);
    assert(studyKey(81,0)==StudyDown&&studyKey(82,0)==StudyUp);
    for(int mask=0;mask<=1;mask++)for(int k=0;k<3;k++){
        assert(studyAction(studyKey(9,0),!mask,1,mask,0,k,3)==StudyFavorite);
        assert(studyAction(studyKey(44,0),!mask,0,mask,0,k,3)==(mask?StudyReveal:StudyNoAction));
        assert(studyAction(studyKey(80,0),1,0,mask,1,k,3)==(k?StudyMoveBack:StudyNoAction));
        assert(studyAction(studyKey(79,0),1,0,mask,1,k,3)==(k==2?StudyNoAction:StudyMoveAhead));
        assert(studyAction(studyKey(40,0),1,0,mask,1,k,3)==(k==2?StudyConfirm:StudyMoveAhead));
        assert(studyAction(studyKey(88,0),1,0,mask,1,k,3)==(k==2?StudyConfirm:StudyMoveAhead));
        for(int voice=0;voice<2;voice++)
            assert(studyAction(studyKey(19,0),1,1,mask,voice,k,3)==(voice?StudyPronounce:StudyNoAction));
    }
    assert(studyAction(StudyStar,1,0,0,0,0,0)==StudyNoAction);
    puts("Physical study-key mapping, modifiers, masked/locked input, delayed re-selection, favorites, bounds, speech gating and submission confirmation passed.");
}
static void checkInputs(void){
    for(long n=0;n<=6;n++)for(long a=0;a<=6;a++)for(long i=-1;i<=n;i++)
        assert(validQuizPosition(i,n,a)==(n==a&&i>=0&&i<n));
    for(long n=0;n<=6;n++)for(long correct=-2;correct<=5;correct++)for(long picked=-2;picked<=5;picked++)
        assert(validQuizChoices(n,correct,picked)==(n==4&&correct>=0&&correct<=3&&picked>=-1&&picked<=3));
    long checks=0;
    for(int original=0;original<2;original++)for(int instant=0;instant<2;instant++)
    for(int mask=0;mask<2;mask++)for(int chosen=-1;chosen<4;chosen++){
        int edit=CardDefault;
        for(int k=0;k<250;k++){
            int visible=!mask||(k&1),locked=showAnswer(instant,chosen);
            int voice=canPronounce(k&1,locked);
            StudyKey star=studyKey(k%3?9:85,k%3?0:1ul<<21);
            assert(studyAction(star,visible,locked,mask,voice,k%20,20)==StudyFavorite);
            edit=cardChange(original,!cardResolved(original,edit));
            assert(cardResolved(original,edit)==(original^((k+1)&1)));
            if(k%2)assert(edit==CardDefault);
            assert(studyAction(studyKey(19,0),visible,locked,mask,voice,k%20,20)==(voice?StudyPronounce:StudyNoAction));
            checks++;
        }
    }
    for(int mod=17;mod<=20;mod++){
        assert(studyKey(9,1ul<<mod)==StudyIgnore);
        assert(studyKey(19,1ul<<mod)==StudyIgnore);
    }
    printf("%ld favorite/voice routing and card state cases plus quiz bounds passed.\n",checks);
}
int main(void){
    keys();checkInputs();
    exercise(1,1389,970,0,32,21,1);
    exercise(1,970,1389,0,32,21,1);
    exercise(1,1024,768,0,24,20,1);
    exercise(1,744,1133,0,24,20,1);
    exercise(1,507,970,0,32,21,1);
    exercise(1,320,470,0,32,21,1);
    exercise(0,393,852,0,59,34,1);
    for(int w=320;w<=1700;w+=19)for(int h=320;h<=1600;h+=23)
        for(int edge=0;edge<=16;edge+=16)exercise(1,w,h,edge,32,21,0);
    int padChecks=checks-5;
    for(int w=320;w<=460;w+=7)for(int h=568;h<=990;h+=24)exercise(0,w,h,0,47,34,0);
    printf("%d iPad window/text cases and %d unchanged phone quiz layouts passed.\n",padChecks,checks-padChecks);
}
