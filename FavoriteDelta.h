// Decide whether there is exactly one row edit after the common prefix.
// Both app and regression test compare identities, never visible spelling.
typedef struct { long index; int countChange; } FavoriteDelta;
#if defined(__BLOCKS__)
typedef int (^SameRow)(long,long);
#else
typedef int (*SameRow)(long,long);
#endif
static inline FavoriteDelta favoriteDelta(long oldCount,long newCount,SameRow equal){
    long diff=newCount-oldCount;
    if(diff!=1 && diff!=-1)return (FavoriteDelta){-1,0};
    long n=oldCount<newCount?oldCount:newCount;
    long prefix=0;while(prefix<n&&equal(prefix,prefix))prefix++;
    for(long j=prefix;j<n;j++)
        if(!equal(j+(diff<0),j+(diff>0)))return (FavoriteDelta){-1,0};
    return (FavoriteDelta){prefix,(int)diff};
}
