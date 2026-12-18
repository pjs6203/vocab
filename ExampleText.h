#import "ExampleLayout.h"
enum { VExampleRule=9558 };

static UIView *exampleRule(UIView *parent,ExampleLayout r){
    UIView *rule=area(parent,box(r.ruleX,r.ruleY,r.ruleWidth,r.ruleHeight),[accent colorWithAlphaComponent:.65],1);
    rule.tag=VExampleRule;rule.userInteractionEnabled=NO;rule.accessibilityElementsHidden=YES;
    return rule;
}

// A nil parent is the reader's measurement pass. Use exactly the same
// line-breaking width during measurement and display. Keep the rule inside
// the existing mask target, so a tap reveals everything in one transition.
static double exampleText(UIView *parent,Str english,Str translation,double x,double start,double span,
                          double enSize,double koSize,double gap,BOOL question){
    if(!english.length)return start;
    ExampleLayout r=exampleLayout(x,start,span,0,surface.bookColumns);
    double end=line(parent,english,enSize,question,question?ink:hex(0xe8e8ed),r.textX,start,r.textWidth);
    if(translation.length)end=line(parent,translation,koSize,NO,muted,r.textX,end+gap,r.textWidth);
    if(parent)exampleRule(parent,exampleLayout(x,start,span,end-start,surface.bookColumns));
    return end;
}
