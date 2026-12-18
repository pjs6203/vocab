#pragma once
// Quizlet "tab" between fields and "new line" between cards. No dependency
// on Foundation so that the exact tokenizer also runs in desktop tests.
typedef struct {
    const unsigned char *p; long n,at;
} QZReader;
typedef struct {long start, length; int quoted, delimiter;} QZField;
static inline QZReader qzReader(const void *data,long length){
    const unsigned char *p=data;
    long skip=length>=3&&p[0]==239&&p[1]==187&&p[2]==191?3:0;
    return (QZReader){p,length,skip};
}
static inline int qzSep(int c){return c=='\t'||c=='\n'||c=='\r';}
static inline QZField qzNext(QZReader *r){
    long i=r->at,start=i,end=-1;
    const unsigned char *p=r->p;
    int quoted=0;
    if(i<r->n&&p[i]=='"'){
        long j=i+1;
        while(j<r->n){
            if(p[j]!='"'){j++;continue;}
            if(j+1<r->n&&p[j+1]=='"'){j+=2;continue;}
            if(j+1==r->n||qzSep(p[j+1])){
                quoted=1;start++;end=j;i=j+1;
            }
            break;
        }
    }
    if(!quoted){
        while(i<r->n&&!qzSep(p[i]))i++;
        end=i;
    }
    int separator=i<r->n?p[i++]:0;
    if(separator=='\r'&&i<r->n&&p[i]=='\n')i++;
    r->at=i;
    return (QZField){start,end-start,quoted,separator};
}
