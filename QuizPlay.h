#import "QuizLayout.h"
#import "QuizHeader.h"
// The header and footer, the question and the answer list are siblings.
// The upper scroll view is also the navigation stack's saved reading position.
enum { QChoicesTag=2010, QNextTag=2011, QFavoriteTag=2012, QPromptTag=2013, QEyeTag=2014, QSoundTag=2015, QRowTag=2020,
       QTextTag=2030, QNumberTag, QIndicatorTag, QTapTag };
static UIScrollView *choiceList(void){return (UIScrollView*)[root viewWithTag:QChoicesTag];}
static Str quizNextTitle(long i){
    if(i==total()-1)return @"제출";
    return answer(i)<0?@"건너뛰기":@"다음";
}
// Check the current screen and both bounds before subscripting arrays.
static BOOL liveQuestion(long i){
    return EQ(page,@"play")&&deck&&!Int(progress[@"end"])&&i==current()&&
        validQuizPosition(i,total(),Count(progress[@"answers"]));
}
static BOOL acceptQuizInput(long i){
    if(moving||!liveQuestion(i))return NO;
    if(expired()){doneQuiz();return NO;}
    return YES;
}
static void paintQuizStar(void){
    if(!liveQuestion(current()))return;
    VButton *b=(VButton*)[root viewWithTag:QFavoriteTag];
    Str w=target(question(current()));
    styleFavorite(b,w);
    BOOL yes=favorite(w);
    b.tintColor=yes?gold:ink;
    b.backgroundColor=yes?hex(0x453420):tile;
    // A reverse or fill-in question must not disclose the word to VoiceOver.
    b.accessibilityLabel=yes?@"즐겨찾기 해제":@"즐겨찾기 추가";
    b.accessibilityTraits=UIAccessibilityTraitButton|(yes?UIAccessibilityTraitSelected:0);
}
static void quizFooter(QuizLayout l,long i){
    double h=l.buttonHeight,left=surface.answersX;
    VButton *prev=button(root,@"이전",box(left,l.footerY,l.sideWidth,h),ink,tile,16,^{
        if(acceptQuizInput(i))jump(i-1);
    });
    prev.enabled=i>0;prev.alpha=i?1:.36;prev.layer.cornerRadius=h*.5;
    VButton *favorite=button(root,@"",box(left+l.starX,l.footerY,h,h),ink,tile,16,^{
        if(!acceptQuizInput(i))return;
        Str term=target(question(i));
        star(term);selection();paintQuizStar();
        if(builtIn(term))[app syncNow];
    });
    favorite.tag=QFavoriteTag;favorite.layer.cornerRadius=h*.5;paintQuizStar();
    VButton *next=button(root,quizNextTitle(i),box(left+l.nextX,l.footerY,l.sideWidth,h),bg,accent,17,^{
        if(!acceptQuizInput(i))return;
        if(i==total()-1){
            if(On(deck[@"config"][@"instant"])&&!Has(progress[@"answers"],@(-1)))doneQuiz();
            else submit();
        }else jump(i+1);
    });
    next.tag=QNextTag;next.layer.cornerRadius=h*.5;
}
static void quizPrompt(long i,BOOL vis,Action flip){
    double usable=surface.promptWidth;
    Map q=question(i),c=deck[@"config"];
    Str w=target(q),type=q[@"type"],answerMeaning=meaning(w,c);
    Arr d=W[w];long a=answer(i),correct=Int(q[@"correct"]);
    BOOL graded=showAnswer(On(c[@"instant"]),a);
    BOOL gap=EQ(type,@"gap"),askMeaning=EQ(type,@"meaning"),mask=On(opt[@"quizMask"]);
    Str display=face(quizSet(c),w);
    [root viewWithTag:QSoundTag].hidden=!canPronounce(askMeaning,graded);
    double def=mx(16,Int(opt[@"meaningPx"])),ex=Int(opt[@"examplePx"]);
    double wordSize=mx(24,Int(opt[@"wordPx"])+4);
    double titleSize=gap?mx(18,ex+5):askMeaning?wordSize:mx(19,Int(opt[@"meaningPx"])+4);
    if(surface.large){
        wordSize=mx(wordSize+8,38);
        titleSize=gap?mx(titleSize,23):askMeaning?wordSize:mx(titleSize,26);
        def=mx(18,def+2);ex=mx(16,ex+2);
    }
    UIView *content=[scroll viewWithTag:QPromptTag];
    BOOL adding=graded&&content!=nil;
    BOOL retainPrompt=adding&&!gap;
    if(!retainPrompt){
        [content removeFromSuperview];
        content=area(scroll,box(0,0,usable,1),[UIColor clearColor],0);
        content.tag=QPromptTag;content.clipsToBounds=NO;
    }
    double pos=retainPrompt?content.frame.size.height-14:(scroll.bounds.size.height<210?8:16);
    // In gap mode replace the blank with the answer and completed example,
    // instead of printing the same sentence twice after grading.
    if(gap&&!graded){
        UIView *prompt=area(content,box(0,pos,usable,1),[UIColor clearColor],0);
        double h=exampleText(prompt,I[w][2],d[4],0,0,usable,titleSize,mx(14,ex),6,YES);
        prompt.frame=box(0,pos,usable,h);
        if(mask)mountMask(prompt,titleSize,vis,prompt.frame,@"보기와 예문 표시",@"보기와 예문 가리기",flip);
        pos+=h;
    }else if(!gap&&!retainPrompt){
        pos=line(content,askMeaning?display:answerMeaning,titleSize,YES,ink,0,pos,usable);
        pos+=surface.large?14:6;
    }
    if(graded){
        UIView *detail=area(content,box(0,pos,usable,1),[UIColor clearColor],0);
        BOOL rightAnswer=a==correct;
        UIColor *color=rightAnswer?mint:red;
        double h=0;
        if(!askMeaning){
            double size=gap?wordSize:mx(22,wordSize-4);
            h=line(detail,display,size,YES,ink,0,0,usable);
            h+=5;
        }
        // Show the actual correct answer first. Secondary meanings and an
        // incorrect selection never displace the example from the top.
        if(askMeaning||gap){
            h=line(detail,(quizSet(c).length||![d[1] length]?answerMeaning:F(@"%@.  %@",d[1],answerMeaning)),def,YES,ink,0,h,usable)+7;
        }
        Str result=rightAnswer?F(@"정답  %ld번",correct+1):F(@"오답  ·  정답 %ld번",correct+1);
        label(detail,result,surface.large?16:14,YES,color,box(0,h,usable,22));h+=22;
        if(On(c[@"examples"])&&[d[3] length]){
            h=exampleText(detail,d[3],d[4],0,h+12,usable,ex,ex,5,NO);
        }
        if(!EQ(answerMeaning,d[2]))h=line(detail,F(@"대표 뜻   %@",d[2]),15,NO,muted,0,h+12,usable);
        if(!rightAnswer){
            Str wrong=q[@"words"][a];
            h=line(detail,F(@"선택한 답   %@   %@",face(quizSet(c),wrong),meaning(wrong,c)),15,NO,muted,0,h+12,usable);
        }
        detail.frame=box(0,pos,usable,h);
        if(mask){
            mountMask(detail,askMeaning?mx(def,ex):mx(wordSize,def),vis,box(0,pos,usable,h),@"보기와 해설 표시",@"보기와 해설 가리기",flip);
        }
        if(adding&&vis)fadeIn(detail);
        pos+=h;
    }
    content.frame=box(0,0,usable,pos+14);
    scroll.contentSize=CGSizeMake(usable,pos+14);
    scroll.showsVerticalScrollIndicator=scroll.contentSize.height>scroll.bounds.size.height;
}
static void paintChoices(long i,BOOL vis){
    UIScrollView *list=choiceList();
    Map q=question(i);long picked=answer(i),correct=Int(q[@"correct"]);
    for(long k=0;k<4;k++){
        int state=choiceAppearance(vis,On(deck[@"config"][@"instant"]),picked,correct,k);
        BOOL marked=state!=QNeutral;
        UIColor *tint=state==QRight?mint:state==QWrong?red:state==QSelected?accent:ink;
        UIView *row=[list viewWithTag:QRowTag+k];
        row.backgroundColor=state==QRight?hex(0x223a31):state==QWrong?hex(0x442c2b):state==QSelected?hex(0x493126):tile;
        UILabel *txt=(UILabel*)[row viewWithTag:QTextTag],*badge=(UILabel*)[row viewWithTag:QNumberTag];
        UIImageView *indicator=(UIImageView*)[row viewWithTag:QIndicatorTag];
        VButton *tap=(VButton*)[row viewWithTag:QTapTag];
        txt.textColor=tint;badge.backgroundColor=marked?tint:lineColor;badge.textColor=marked?bg:ink;
        indicator.hidden=!marked;
        if(marked){
            indicator.image=[UIImage systemImageNamed:state==QWrong?@"xmark.circle.fill":@"checkmark.circle.fill"];
            indicator.tintColor=tint;
        }
        Str desc=state==QRight?@"정답":state==QWrong?@"오답":state==QSelected?@"선택됨":@"";
        tap.accessibilityLabel=vis?F(@"%ld. %@ %@",k+1,txt.text,desc):@"보기와 예문 표시";
        tap.accessibilityTraits=UIAccessibilityTraitButton|((vis&&k==picked)?UIAccessibilityTraitSelected:0);
    }
}
static BOOL quizRevealed(void){return !On(opt[@"quizMask"])||openQuiz;}
static void flipQuizMask(long i){
    if(!On(opt[@"quizMask"])||!acceptQuizInput(i))return;
    openQuiz=!openQuiz;
    BOOL open=quizRevealed();
    VButton *eye=(VButton*)[root viewWithTag:QEyeTag];
    [eye setImage:[UIImage systemImageNamed:open?@"eye.slash":@"eye"] forState:0];
    eye.accessibilityLabel=open?@"보기와 예문 가리기":@"보기와 예문 표시";
    revealInside([scroll viewWithTag:QPromptTag],open,YES);
    UIScrollView *list=choiceList();
    for(long k=0;k<4;k++)revealInside([list viewWithTag:QRowTag+k],open,YES);
    paintChoices(i,open);
}
static void pickAnswer(long i,long k,Action flip){
    if(k<0||k>=4||!acceptQuizInput(i))return;
    if(!quizRevealed()){flip();return;}
    BOOL instant=On(deck[@"config"][@"instant"]);
    if(showAnswer(instant,answer(i))){if(On(opt[@"quizMask"]))flip();return;}
    progress[@"answers"][i]=@(k);touch(@"quiz");selection();
    // Update in place, even when the user has scrolled down to a long option.
    paintChoices(i,YES);
    [(VButton*)[root viewWithTag:QNextTag] setTitle:quizNextTitle(i) forState:0];
    if(instant){
        quizPrompt(i,YES,flip);
        if(scroll.contentOffset.y!=0)[scroll setContentOffset:CGPointMake(0,0) animated:NO];
    }
}
static VButton *headerIcon(Str glyph,Str hint,double x,UIColor *color,Action action){
    double left=surface.headerX;
    VButton *b=icon(root,glyph,hint,left+x,top+2,color,action);
    b.frame=box(left+x,top+2,44,44);
    return b;
}
static void mountQuizHeader(long i,BOOL mask,BOOL vis,Action flip){
    double left=surface.headerX,usable=surface.headerWidth;
    BOOL timed=Int(deck[@"deadline"])>0;
    QuizHeader h=quizHeader(usable,mask,timed,total());
    headerIcon(@"xmark",@"퀴즈 닫기",h.closeX,ink,^{back();});
    label(root,F(@"%ld / %ld",i+1,total()),h.stacked?15:16,YES,ink,
          box(left+h.countX,top+h.countY,h.countW,h.countH));
    if(timed){
        timerLabel=label(root,durationText(Int(deck[@"deadline"])-now()),h.stacked?13:14,YES,accent,
                         box(left+h.timerX,top+h.timerY,h.timerW,h.timerH));
        timerLabel.textAlignment=h.stacked?0:2;
    }
    // Reverse and cloze questions must not give away the answer. Reserve
    // the slot from the start and reveal it only when the word is shown.
    VButton *voice=headerIcon(@"speaker.wave.2",@"발음 듣기",h.voiceX,ink,^{
        if(!acceptQuizInput(i))return;
        Map q=question(i),config=deck[@"config"];
        if(canPronounce(EQ(q[@"type"],@"meaning"),showAnswer(On(config[@"instant"]),answer(i))))
            speak(face(quizSet(config),target(q)));
    });
    voice.tag=QSoundTag;voice.hidden=YES;
    if(mask)headerIcon(vis?@"eye.slash":@"eye",vis?@"보기와 예문 가리기":@"보기와 예문 표시",h.eyeX,accent,flip).tag=QEyeTag;
    headerIcon(@"square.grid.2x2",@"문항 목록",h.gridX,ink,^{if(acceptQuizInput(i)){gridStart=(i/40)*40;push(@"grid");}});
}
// One short key guide on tablet. Do not hint at speech for a question
// whose target is not yet known. Short windows keep the space for content.
static void keyGuide(QuizLayout l,BOOL mask){
    if(!surface.guide)return;
    Arr keys=mask?@[@"1–4",@"F",@"← →",@"Space"]:@[@"1–4",@"F",@"← →"];
    Arr labels=@[@"보기 선택",@"즐겨찾기",@"이동",@"가리기"];
    double span=surface.answersWidth;
    long count=Count(keys);
    if(span<410&&count==4)count=3;
    if(span<315)return;
    double full=0,cap[4],text[4],gap=span<455?14:22;
    for(long n=0;n<count;n++){
        cap[n]=mx(24,menuSize(keys[n],12,100).width+13);
        text[n]=menuSize(labels[n],13,100).width+3;
        full+=cap[n]+6+text[n]+(n?gap:0);
    }
    double x=surface.answersX+(span-full)*.5;
    double y=l.footerY+l.buttonHeight+18;
    for(long n=0;n<count;n++){
        UILabel *boxKey=label(root,keys[n],12,YES,muted,box(x,y,cap[n],22));
        boxKey.layer.cornerRadius=6;boxKey.layer.borderColor=[ink colorWithAlphaComponent:.2].CGColor;
        boxKey.layer.borderWidth=.75;boxKey.textAlignment=1;
        x+=cap[n]+6;
        label(root,labels[n],13,NO,muted,box(x,y,text[n],22));
        x+=text[n]+gap;
    }
}
static void play(void){
    long i=current();Map q=question(i),c=deck[@"config"];
    BOOL mask=On(opt[@"quizMask"]),vis=!mask||openQuiz,askMeaning=EQ(q[@"type"],@"meaning");
    Action flip=^{flipQuizMask(i);};
    mountQuizHeader(i,mask,vis,flip);
    area(root,box(surface.headerX,top+50,surface.headerWidth,3),lineColor,1.5);
    area(root,box(surface.headerX,top+50,surface.headerWidth*(i+1)/total(),3),accent,1.5);
    double usable=surface.answersWidth;
    double size=askMeaning?mx(15,Int(opt[@"meaningPx"])):mx(17,Int(opt[@"wordPx"])*.68);
    if(surface.large)size=mx(18,size+2);
    Str values[4];double measured[4];
    for(int k=0;k<4;k++){
        Str v=q[@"words"][k];values[k]=askMeaning?meaning(v,c):face(quizSet(c),v);
        measured[k]=line(nil,values[k],size,NO,ink,0,0,usable-90);
    }
    QuizLayout l=layoutForSurface(surface,top,bottom,measured);
    if(surface.split){
        double boundary=(surface.promptX+surface.promptWidth+surface.answersX)*.5;
        area(root,box(boundary,l.choicesY+5,.5,l.promptHeight-10),lineColor,0);
    }
    scroll=scroller(box(surface.promptX,l.promptY,surface.promptWidth,l.promptHeight));
    quizPrompt(i,vis,flip);
    UIScrollView *list=scroller(box(surface.answersX,l.choicesY,usable,l.choicesHeight));
    list.tag=QChoicesTag;list.scrollsToTop=NO;
    list.contentSize=CGSizeMake(usable,l.choicesContent);
    list.showsVerticalScrollIndicator=l.choicesContent>l.choicesHeight;
    list.bounces=list.showsVerticalScrollIndicator;list.delaysContentTouches=list.showsVerticalScrollIndicator;
    for(long k=0;k<4;k++){
        double h=l.rowHeight[k];
        UIView *row=area(list,box(0,l.rowY[k],usable,h),tile,surface.large?19:14);row.tag=QRowTag+k;
        UILabel *txt=label(row,values[k],size,NO,ink,box(53,0,usable-90,h));
        txt.tag=QTextTag;txt.numberOfLines=0;txt.adjustsFontSizeToFitWidth=NO;txt.accessibilityElementsHidden=YES;
        UILabel *n=label(row,F(@"%ld",k+1),14,YES,ink,box(12,(h-29)/2,29,29));
        n.tag=QNumberTag;n.layer.cornerRadius=14.5;n.clipsToBounds=YES;n.textAlignment=1;n.accessibilityElementsHidden=YES;
        UIImageView *mark=[[UIImageView alloc]initWithImage:nil];
        mark.tag=QIndicatorTag;mark.frame=box(usable-32,(h-20)/2,20,20);mark.contentMode=1;
        mark.accessibilityElementsHidden=YES;[row addSubview:mark];
        if(mask)mountMask(txt,size,vis,txt.frame,nil,nil,nil);
        button(row,@"",box(0,0,usable,h),ink,nil,15,^{pickAnswer(i,k,flip);}).tag=QTapTag;
    }
    paintChoices(i,vis);quizFooter(l,i);keyGuide(l,mask);
}
