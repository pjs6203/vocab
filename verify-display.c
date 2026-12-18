#include <assert.h>
#include <stdio.h>
#include "DisplayRules.h"

int main(void){
    for(int old=-1;old<=1;old++){
        assert(relationSetting(-1,old)==(old!=0));
        assert(!relationSetting(0,old));
        assert(relationSetting(1,old));
    }
    for(int data=0;data<8;data++){
        for(int prefs=0;prefs<8;prefs++){
            int actual=0;
            for(int i=0;i<3;i++){
                if(showRelation(5+i,prefs&(1<<i),data&1,data&2,data&4))actual|=1<<i;
            }
            int available=(data&3)?data&3:data;
            assert(actual==(available&prefs));
        }
    }
    assert(!showRelation(8,1,0,0,1));
    puts("Legacy preferences and 64 link display combinations verified.");
    return 0;
}
