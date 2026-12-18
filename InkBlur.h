#ifndef VOCAB_INK_BLUR
#define VOCAB_INK_BLUR
// Passes operate on premultiplied RGBA. Transparent pixels stay transparent.
// The running sum makes the cost per pixel independent of the blur radius.
typedef struct {unsigned char ch[4];} InkPixel;
static inline int inkRadius(double size){
    int r=(int)(size*.27+.5);
    return r<3?3:r>7?7:r;
}
static inline int inkMargin(int r){return 3*r+2;}
static void inkPass(const InkPixel *in,InkPixel *out,int span,int lines,int step,int pitch,int radius){
    int len=radius*2+1;
    for(int n=0;n<lines;n++){
        int base=n*pitch,sum[4]={0,0,0,0};
        for(int x=-radius;x<span;x++){
            int add=x+radius,drop=x-radius-1;
            for(int c=0;c<4;c++){
                if(add<span)sum[c]+=in[base+add*step].ch[c];
                if(drop>=0)sum[c]-=in[base+drop*step].ch[c];
                if(x>=0)out[base+x*step].ch[c]=(unsigned char)((sum[c]+radius)/len);
            }
        }
    }
}
static void inkSoften(InkPixel *image,InkPixel *work,int w,int h,int r){
    for(int pass=0;pass<3;pass++){
        inkPass(image,work,w,h,1,w,r);
        inkPass(work,image,h,w,w,1,r);
    }
    // Keep the entire convolution, including both transparent gutters.
    // A stroke at the first or last column must diffuse exactly like one
    // inside the line. There is deliberately no text-box mask after blur.
}
#endif
