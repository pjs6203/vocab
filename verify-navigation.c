#include "FavoriteDelta.h"
#include "NavigationState.h"
#include <stdio.h>
#include <assert.h>
static long pos;
static int adding(long a,long b){ return b==a+(a>=pos); }
static int removing(long a,long b){ return adding(b,a); }
static int bad(long a,long b){ return adding(a,b)&&a!=2; }
static void oneChange(long n,long i){
    pos=i;
    FavoriteDelta ins=favoriteDelta(n,n+1,adding),del=favoriteDelta(n+1,n,removing);
    assert(ins.index==pos&&ins.countChange==1);
    assert(del.index==pos&&del.countChange==-1);
}
int main(void){
    assert(!mayStartGesture(0,1,0));
    for(int depth=2;depth<=30;depth++){
        int records=depth-1;
        assert(mayStartGesture(0,depth,records));
        assert(!mayStartGesture(1,depth,records));
        assert(!mayStartGesture(0,depth-1,records));
        // UIKit temporarily points at the parent during an edge drag.
        assert(navDecision(1,depth-1,records,0,0)==NavWait);
        assert(navDecision(1,depth-1,records,0,1)==NavWait);
        // A cancelled gesture consumes no history. An explicit back tap
        // during it is replayed only for that same controller.
        assert(navDecision(0,depth,records,1,0)==NavDone);
        assert(navDecision(0,depth,records,1,1)==NavRetry);
        // Completed swipe, no duplicate back. A second callback is inert.
        assert(navDecision(0,depth-1,records,0,0)==NavRestore);
        assert(navDecision(0,depth-1,records,0,1)==NavRestore);
        assert(navDecision(0,depth-1,records-1,1,0)==NavDone);
        // A push is busy until its completion, including a queued button tap.
        assert(navDecision(1,depth,records,1,1)==NavWait);
        assert(navDecision(0,depth,records,1,1)==NavRetry);
        // A rejected pop, and a recovery callback after application resume.
        assert(navDecision(0,depth,records,1,0)==NavDone);
        assert(navDecision(0,depth-1,records-1,1,0)==NavDone);
    }
    assert(navDecision(0,1,0,1,1)==NavDone);
    for(long n=0;n<=100;n++)for(long i=0;i<=n;i++)oneChange(n,i);
    long sizes[]={6263,14475};
    for(int j=0;j<2;++j){
        long n=sizes[j];
        oneChange(n,0);oneChange(n,n/2);oneChange(n,n);
    }
    pos=1;
    assert(favoriteDelta(5,6,bad).countChange==0);
    assert(favoriteDelta(2,4,adding).countChange==0);
    assert(favoriteDelta(4,4,adding).countChange==0);
    puts("Navigation decisions across 29 stack depths passed: cancelled/completed gesture, queued back, duplicate callback, refused pop and resume.");
    puts("10,314 single-row updates passed, covering empty, first, middle and last positions. Rejected incompatible bulk changes.");
}
