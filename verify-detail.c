#include <stdio.h>
#include <math.h>
#include <assert.h>
#include "DetailLayout.h"
static int cases,rows;
static void check(int w,int pad,int edge){
    StudySurface s=studySurface(pad,w,960,edge,902);
    StudyPanes p=studyPanes(s,w,0,1),q=studyPanes(s,w,1,1),r=studyPanes(s,w,0,0);
    assert(!r.split&&r.span<=740);
    assert(p.split==(pad&&w-2*edge>=716)&&p.split==q.split);
    for(int i=0;i<2;i++){
        StudyPanes u=i?p:q;
        assert(u.x>=edge+15.99&&fabs(2*u.x+u.span-w)<.01);
        assert(fabs(u.first+u.gap+u.second-u.span)<.01);
        if(!u.split)assert(!u.gap&&!u.second&&u.first==u.span&&u.first<=740);
        else assert(u.gap>=30&&u.first>=248&&u.second>=300);
    }
    if(q.split){
        assert(q.second>=365&&q.first>=248);
        assert(q.second-32-142-72>=112);
        assert(q.first-32-51-12>=146);
    }
    PhoneColumn c=detailColumn(p.first);
    assert(c.starX+40<=p.first&&c.soundX+40<=c.starX&&c.titleWidth+8<=c.soundX);
    for(int k=0;k<3;k++){
        double h=k==0?26:k==1?38:66;
        for(int n=1;n<=5;n++)for(int tight=0;tight<2;tight++){
            PhoneTitle t=phoneTitle(c,tight,n==1?c.titleWidth*.35:c.titleWidth,n*h,h,34,19);
            assert(t.posX+34<=c.titleWidth+.01&&t.actionY>=0&&t.bodyY>=t.actionY+42);
            assert(t.bodyY>=t.wordY+n*h&&t.bodyY>=t.posY+19);
            if(n>1)assert(t.below&&t.posY>=t.wordY+h*n);
        }
    }
    double span=p.split?p.second:p.first;
    for(int longest=28;longest<=710;longest+=41){
        RelatedColumns c=relatedColumns(span,longest);
        assert(c.wordWidth+12<=c.meaningX+.01&&c.meaningX+c.meaningWidth<c.arrowX);
        assert(c.meaningWidth>=130&&c.arrowX+11<=span+.01);
        for(int term=24;term<=longest;term+=65){
            double h=ceil(term/(span-21))*21,other=ceil(550/c.meaningWidth)*19;
            RelatedRow v=relatedRow(c,term,h,other,p.split);
            assert(v.height>=49&&v.meaningY>=0&&v.wordY>=0);
            assert(v.wordY+h<=v.height&&v.meaningY+other<=v.height);
            assert(v.meaningX+v.meaningWidth<=span-20);
            if(term>c.wordWidth)assert(v.stacked&&v.meaningY>=v.wordY+h+4&&v.meaningX==0);
            else assert(!v.stacked&&term<v.meaningX);
            ++rows;
        }
    }
    cases++;
}
int main(void){
    for(int w=320;w<=1600;w++)for(int pad=0;pad<2;pad++){
        check(w,pad,0);if(w>=400)check(w,pad,38);
    }
    for(long n=0;n<=3;n++)for(long x=-2;x<7;x++)assert(selectedRelation(x,n)==(x>=0&&x<n?x:0));
    printf("Detail and settings geometry passed for %d widths, inset and device combinations, %d related rows.\n",cases,rows);
}
