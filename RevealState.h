#pragma once
// The latest tap owns both opacities and interaction. No pending completion
// is needed to finish a change or reconcile a prefetched row.
typedef struct {
    unsigned char ready, sharp, haze, interactive;
} RevealState;

static inline int setRevealState(RevealState *state,int open,int ownsTap){
    int interactive=open&&ownsTap;
    if(state->ready&&state->sharp==!!open&&state->interactive==interactive)return 0;
    *state=(RevealState){1,!!open,!open,interactive};
    return 1;
}
