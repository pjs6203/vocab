#include "CardState.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int main(void){
    int total=0,originalStars=0;
    int k;
    while((k=getchar())!=EOF){
        assert(k=='0'||k=='1');
        int original=k-'0';
        int action=CardDefault;
        assert(cardResolved(original,action)==original);
        for(int j=1;j<=12;j++){
            int value=!cardResolved(original,action);
            action=cardChange(original,value);
            if(j%2)assert(action==!original && cardResolved(original,action)==!original);
            else assert(action==CardDefault && cardResolved(original,action)==original);
        }
        total++;originalStars+=original;
    }
    printf("%d %d\n",total,originalStars);
    return 0;
}
