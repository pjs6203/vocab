#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "QuizletTSV.h"
// Read actual UTF-8 bytes, emit fields prefixed by a delimiter and length.
// The Python driver independently verifies the resulting Unicode pairs.
int main(void){
    const int capacity=26000000;
    unsigned char *bytes=malloc(capacity);
    assert(bytes);
    long n=(long)fread(bytes,1,capacity,stdin);
    QZReader r=qzReader(bytes,n);
    while(r.at<r.n){
        long before=r.at;
        QZField f=qzNext(&r);
        assert(f.start>=before&&f.length>=0&&f.start+f.length<=n&&r.at>before&&r.at<=n);
        printf("%d %d %ld\n",f.delimiter,f.quoted,f.length);
        assert(fwrite(bytes+f.start,1,(size_t)f.length,stdout)==(size_t)f.length);
    }
    free(bytes);
    return 0;
}
