#ifndef VOCAB_EXAMPLE_LAYOUT
#define VOCAB_EXAMPLE_LAYOUT
// The rule is an inset, never an extra row. It follows the measured bounds
// of the visible English and Korean text, including any intervening space.
typedef struct {
    double ruleX,ruleY,ruleWidth,ruleHeight,textX,textWidth;
} ExampleLayout;
static inline ExampleLayout exampleLayout(double x,double y,double span,double height,int columns){
    double inset=columns?18:14;
    return (ExampleLayout){x,y+3,2,height>6?height-6:0,x+inset,span-inset};
}
#endif
