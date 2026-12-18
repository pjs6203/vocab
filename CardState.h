// Only changes from the snapshot are journaled. In particular an explicit
// "off" can never be confused with an absent entry on the next launch.
enum { CardDefault=-1, CardOff=0, CardOn=1 };
static inline int cardResolved(int original,int edit){
    return edit==CardDefault?original:edit;
}
static inline int cardChange(int original,int value){
    return value==original?CardDefault:value;
}
