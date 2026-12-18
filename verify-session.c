#include <assert.h>
#include <stdio.h>
#include "SessionFlow.h"
int main(void) {
    // Interactive gate, identity-provider page, callback, data received.
    assert(decideSync(1,1,0,1,0)==SyncSignIn);
    assert(decideSync(1,1,0,0,1)==SyncWait);
    assert(decideSync(1,1,0,1,0)==SyncSignIn);
    assert(decideSync(1,1,1,0,0)==SyncAccept);
    // Expired session on background refresh. Never pop a view.
    assert(decideSync(1,0,0,1,0)==SyncReconnect);
    assert(decideSync(1,0,0,0,1)==SyncReconnect);
    assert(decideSync(1,0,1,0,0)==SyncAccept);
    assert(decideSync(1,1,0,0,0)==SyncProblem);
    for(int bits=0;bits<32;bits++){
      SyncDecision decision=decideSync(bits&1,bits&2,bits&4,bits&8,bits&16);
      if(!(bits&1))assert(decision==SyncIgnore);
      if(!(bits&4))assert(decision!=SyncAccept);
      if(decision==SyncAccept)assert((bits&5)==5);
    }
    puts("C decision tests passed for sign-in, intermediate navigation, successful return, session expiration, stale callbacks and missing data");
}
