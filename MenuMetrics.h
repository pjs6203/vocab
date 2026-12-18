#pragma once
// Labels can use a second line before the font size is reduced. When
// a value is a long set title, put it on its own line below the title.
typedef struct {double titleX,titleW,valueX,valueW,arrowX;int stacked;} RowPlan;
static inline RowPlan planRow(double width,double pad,double icon,double title,double value,int arrow){
    double x=pad+icon,edge=width-pad-(arrow?20:0);
    double span=edge-x;
    int stacked=title+(value>0?12+value:0)>span;
    double tw=stacked||value<=0?span:title+2;
    double vx=stacked?x:x+tw+(value>0?10:0);
    return (RowPlan){x,tw,vx,value<=0?0:edge-vx,width-pad-12,stacked};
}
