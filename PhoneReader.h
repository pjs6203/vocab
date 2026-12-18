// UIKit sizing uses the same fonts and widths in both table callbacks.
// No buttons or bitmap masks are constructed in the measurement pass.
static CGSize phoneMeasure(Str string,double points,BOOL heavy,double width){
    if(!string.length)return CGSizeMake(0,0);
    static UILabel *meter;
    if(!meter){meter=[[UILabel alloc]initWithFrame:box(0,0,1,1)];meter.numberOfLines=0;}
    meter.font=font(points,heavy);meter.text=string;
    CGSize natural=[meter sizeThatFits:CGSizeMake(width,50000)];
    return CGSizeMake(__builtin_ceil(natural.width),__builtin_ceil(natural.height));
}
static UILabel *phoneText(UIView *parent,Str string,CGRect frame,double points,BOOL heavy,UIColor *color){
    if(!parent||!string.length)return nil;
    UILabel *l=label(parent,string,points,heavy,color,frame);
    l.numberOfLines=0;l.adjustsFontSizeToFitWidth=NO;return l;
}
static double phoneLinks(UIView *body,Str w,Arr d,double span,double y,BOOL tight){
    const double rowH=tight?24:28;
    double bottom=y,previousEnd=0;
    for(long g=5;g<=7;g++){
        Arr terms=d[g];long count=lo(g==6?1:2,Count(terms));
        if(!count||(g==7&&(Count(d[5])||Count(d[6]))))continue;
        Str caption=(@[@"유의어",@"혼동어",@"같은 주제"])[g-5];
        double labelW=g==7?57:40;
        double widths[2]={0},heights[2]={0};
        for(int i=0;i<count;i++){
            CGSize size=phoneMeasure(terms[i],13,NO,span-labelW);
            widths[i]=mn(span-labelW,mx(36,size.width+2));
            heights[i]=mx(rowH,size.height+4);
        }
        // A multi-line group never has to share a row with the next one.
        double top=previousEnd>0?bottom-rowH:bottom+(bottom==y?(tight?3:6):0);
        PhoneGroup layout=phoneGroup(span,top,previousEnd,labelW,(int)count,widths,heights,rowH);
        if(body){
            PhoneSlot a=layout.caption;
            label(body,caption,12,YES,g==5?hex(0xa5c4ef):g==6?accent:mint,box(a.x,a.y,a.w,a.h));
            for(int i=0;i<count;i++){
                Str term=terms[i];PhoneSlot v=layout.term[i];
                if(i&&v.y==layout.term[0].y)
                    label(body,@"·",13,NO,muted,box(v.x-16,v.y,16,rowH)).textAlignment=1;
                CGRect rect=box(v.x,v.y,v.w,v.h);
                phoneText(body,term,rect,13,NO,hex(0xd7d7de)).accessibilityElementsHidden=YES;
                VButton *link=button(body,@"",box(v.x-5,v.y,v.w+10,v.h),ink,nil,13,^{detail(term,w);});
                link.accessibilityLabel=F(@"%@, %@",caption,term);
            }
        }
        bottom=layout.endY;
        previousEnd=bottom==layout.caption.y+rowH?layout.endX:0;
    }
    return bottom;
}
static double phoneCard(UIView *p,Arr row,BOOL full,NSMutableSet *visibleWords){
    Str w=row[0];Arr d=W[w];BOOL local=Count(row)>3,tight=On(opt[@"tight"]);
    Str word=local?row[3]:w,part=[d[1] length]?F(@"%@.",d[1]):@"";
    ReadingType type=readerType();
    PhoneColumn c=phoneColumn(full?usable:width,full?0:surface.readerX);
    CGSize title=phoneMeasure(word,type.word,YES,c.titleWidth);
    CGSize pos=phoneMeasure(part,13,NO,c.titleWidth);
    double first=phoneMeasure(@"Ag",type.word,YES,c.titleWidth).height;
    PhoneTitle layout=phoneTitle(c,tight,title.width,title.height,first,pos.width,pos.height);
    if(p){
        phoneText(p,word,box(c.start,layout.wordY,c.titleWidth,title.height),type.word,YES,ink);
        if(pos.width)phoneText(p,part,box(layout.posX,layout.posY,pos.width,pos.height),13,NO,muted);
        if(!full){
            VButton *open=button(p,@"",box(c.start,layout.actionY,c.titleWidth,layout.bodyY-layout.actionY),ink,nil,12,^{detail(w,nil);});
            open.accessibilityLabel=F(@"%@ 상세",word);
        }
        sound(p,w,c.soundX,layout.actionY);
        starIcon(p,w,c.starX,layout.actionY);
    }
    VDefinition *body=nil;
    if(p){
        body=[[VDefinition alloc]initWithFrame:box(c.start,layout.bodyY,c.span,1)];
        body.tag=VDefinitionTag;body.backgroundColor=[UIColor clearColor];[p addSubview:body];
    }
    double y=line(body,local?row[2]:d[2],type.meaning,YES,ink,0,0,c.span);
    if(!local&&[row[2] length]&&![d[2] containsString:row[2]])
        y=line(body,F(@"교재 뜻   %@",row[2]),type.meaning,NO,accent,0,y+4,c.span);
    if([d[3] length]&&(full||On(opt[@"example"]))){
        y=exampleText(body,d[3],(full||On(opt[@"translation"]))?d[4]:nil,
                      0,y+(tight?5:9),c.span,type.example,type.translation,tight?2:4,NO);
    }
    double textHeight=y;
    if(!full&&On(opt[@"related"]))y=phoneLinks(body,w,d,c.span,y,tight);
    if(body){
        body.frame=box(c.start,layout.bodyY,c.span,y);body->textHeight=textHeight;
        if(!full&&On(opt[@"mask"]))setWordMask(p,w,visibleWords,NO);
    }
    double end=layout.bodyY+y+(tight?8:16)-(y>textHeight?(tight?2:4):0);
    if(p&&!full)area(p,box(c.start,end-.5,c.span,.5),[ink colorWithAlphaComponent:.145],0);
    return end;
}
