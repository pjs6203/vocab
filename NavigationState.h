// A pending back belongs to its originating screen. A completed swipe has
// already satisfied it, even if the next screen also has a back button.
typedef enum { NavWait, NavDone, NavRestore, NavRetry } NavDecision;
static inline NavDecision navDecision(int transitioning, long controllers, long records,
                                      int sameScreen, int requestedHere){
    if(transitioning)return NavWait;
    if(controllers<1)return NavDone;
    if(!sameScreen&&records>=controllers)return NavRestore;
    if(requestedHere&&sameScreen&&controllers>1&&records==controllers-1)return NavRetry;
    return NavDone;
}
static inline int mayStartGesture(int inFlight,long controllers,long records){
    return !inFlight&&controllers>1&&records==controllers-1;
}
