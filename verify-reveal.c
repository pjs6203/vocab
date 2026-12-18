#include <assert.h>
#include <stdio.h>
#include "RevealState.h"

int main(void){
    RevealState row={0},otherTab={0},prefetched={0},answer[4]={0};
    assert(setRevealState(&row,0,1));
    assert(setRevealState(&prefetched,0,1));
    assert(setRevealState(&otherTab,0,1));
    assert(row.haze&&!row.sharp&&!row.interactive);
    int visible=0;
    for(int i=1;i<=10001;i++){
        visible=!visible;
        assert(setRevealState(&row,visible,1));
        assert(row.sharp==visible&&row.haze==!visible&&row.interactive==visible);
        assert(!setRevealState(&row,visible,1));
        assert(otherTab.haze&&!otherTab.interactive);
        for(int k=0;k<4;k++){
            assert(setRevealState(&answer[k],visible,0));
            assert(answer[k].sharp==visible&&answer[k].haze==!visible);
            assert(!answer[k].interactive); // outer choice always handles taps
        }
    }
    assert(setRevealState(&prefetched,visible,1));
    assert(prefetched.sharp&&prefetched.interactive&&!prefetched.haze);
    assert(setRevealState(&prefetched,0,1)&&!prefetched.interactive);
    puts("Reveal state passed 10001 alternating updates, duplicate requests, independent rows, prefetch and 4 linked choices");
}
