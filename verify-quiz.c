#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "QuizLayout.h"
#include "QuizHeader.h"
static int same(double a,double b){return fabs(a-b)<.00001;}
int main(void){
    const double screens[][5]={
        {320,568,20,0,0},{375,667,20,0,0},{375,812,44,34,0},
        {390,844,47,34,0},{393,852,59,34,0},{402,874,62,34,0},
        {414,896,48,34,0},{428,926,47,34,0},{430,932,59,34,0},{440,956,62,34,0},
        {768,1024,24,20,0},{834,1194,24,20,0},{1024,768,24,20,0},
        {1366,1024,24,20,0},{852,393,0,21,59},{350,510,24,20,0}
    };
    double rows[][4]={{16,16,16,16},{23,22,22,22},{44,22,22,22},{39,39,39,39},{17,67,43,80},{156,224,177,340}};
    int overflow=0,normal=0;
    for(int j=0;j<16;j++){
        const double *s=screens[j];
        double w=fmin(740,s[0]-2*(s[4]+16)),top=s[2],bottom=s[1]-fmax(6,s[3]);
        QuizLayout base=quizLayout(top,bottom,w,rows[0]);
        const long totals[]={1,99,100,348,1000,6263,10000,14475};
        for(int mask=0;mask<2;mask++)for(int timed=0;timed<2;timed++)for(int x=0;x<8;x++){
            QuizHeader h=quizHeader(w,mask,timed,totals[x]);
            assert(h.closeX>=-16&&h.closeX+44<=h.countX);
            assert(h.countY>=0&&h.countY+h.countH<50);
            assert(h.countW>=(x<2?58:x<4?76:x<6?94:116));
            assert(h.countX+h.countW<=h.voiceX-4);
            assert(same(h.voiceX+44,mask?h.eyeX:h.gridX));
            assert(!mask||same(h.eyeX+44,h.gridX));
            assert(h.gridX+44<=w+16&&top+46<base.promptY);
            if(timed){
                assert(h.timerW>=56&&h.timerY+h.timerH<50);
                assert(h.timerX+h.timerW<=h.voiceX-4);
                if(h.stacked)assert(h.timerY>=h.countY+h.countH);
                else assert(h.timerX>=h.countX+h.countW+4);
            }else assert(!h.stacked&&h.timerW==0);
        }
        for(int m=0;m<6;m++){
            QuizLayout q=quizLayout(top,bottom,w,rows[m]);
            assert(q.promptY>=top+53&&q.promptHeight>80);
            assert(q.promptY+q.promptHeight<=q.choicesY-6);
            assert(q.choicesHeight>100&&q.choicesHeight<=q.choicesContent);
            assert(q.choicesY+q.choicesHeight<=q.footerY-8);
            assert(q.footerY+q.buttonHeight<=bottom&&q.buttonHeight>=44);
            assert(q.sideWidth>=44&&q.starX>=q.sideWidth+6);
            assert(q.nextX>=q.starX+q.buttonHeight+6);
            assert(same(q.nextX+q.sideWidth,w)&&same(q.starX+q.buttonHeight/2,w/2));
            assert(same(q.footerY,base.footerY)&&same(q.starX,base.starX));
            assert(same(q.choicesY+q.choicesHeight,base.choicesY+base.choicesHeight));
            if(q.choicesHeight<q.choicesContent)overflow++;else normal++;
            if(j<14&&m<3)assert(same(q.choicesHeight,q.choicesContent));
            if(m==5)assert(q.choicesContent>q.choicesHeight);
            for(int i=0;i<4;i++){
                assert(q.rowHeight[i]>=44&&q.rowHeight[i]>rows[m][i]);
                if(i>0)assert(q.rowY[i]>=q.rowY[i-1]+q.rowHeight[i-1]+6);
            }
            assert(same(q.rowY[3]+q.rowHeight[3],q.choicesContent));
        }
    }
    for(int instant=0;instant<2;instant++)for(int seen=0;seen<2;seen++)
    for(int a=-1;a<4;a++)for(int correct=0;correct<4;correct++){
        assert(showAnswer(instant,a)==(instant&&a>=0));
        assert(canPronounce(1,showAnswer(instant,a)));
        assert(canPronounce(0,showAnswer(instant,a))==(instant&&a>=0));
        for(int k=0;k<4;k++){
            int actual=choiceAppearance(seen,instant,a,correct,k);
            if(!seen||a<0)assert(actual==QNeutral);
            else if(!instant)assert(actual==(k==a?QSelected:QNeutral));
            else assert(actual==(k==correct?QRight:k==a?QWrong:QNeutral));
        }
    }
    puts("Quiz header passed 512 width, timer, mask and total combinations with 44 pt targets and stable pronunciation rules.");
    printf("Quiz: 16 viewports x 6 text profiles (%d fit, %d scroll); bottom anchoring, star clearance and 320 grading/visibility states passed.\n",normal,overflow);
}
