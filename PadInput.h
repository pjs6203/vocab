// Main controller receives physical key events even after a quiz question
// rebuild. A shortcut never sends an event to a background navigation page.
static BOOL studyPage(void){
    return surface.pad&&(EQ(page,@"play")||EQ(page,@"detail")||
        (EQ(page,@"read")&&!searchOpen&&atHome()));
}
static BOOL acceptsStudyKeys(void){
    return ready&&!drawing&&studyPage()&&root.window&&!moving&&!returning&&!buttonPop
        &&!navigation.transitionCoordinator&&!gestureActive()&&navigation.topViewController.view==root
        &&!app.presentedViewController&&!navigation.presentedViewController
        &&!navigation.topViewController.presentedViewController&&!systemActive;
}
static void focusStudyPage(void){
    if(!acceptsStudyKeys())return;
    if(![app isFirstResponder])[app becomeFirstResponder];
}
static void triggerStudyButton(UIView *parent,long tag){
    // A row can be recycled or detached while a focus change is in flight.
    UIView *view=[parent viewWithTag:tag];
    if(![view isKindOfClass:[VButton class]]||!view.window||view.window!=root.window)return;
    VButton *target=(VButton*)view;
    if(![target isEnabled]||[target isHidden]||![target isUserInteractionEnabled])return;
    [target sendActionsForControlEvents:UIControlEventTouchUpInside];
}
static void stepReader(int step){
    if(!Count(rows))return;
    long index=focusRow;
    if(index<0){
        NSIndexPath *first=table.indexPathsForVisibleRows.firstObject;
        if(!first)return;
        index=first.row;
        CGRect bounds=[table rectForRowAtIndexPath:first];
        if(bounds.origin.y+4<table.contentOffset.y&&index+1<Count(rows))index++;
        if(step<0&&index>0)index--;
    }else index=lo(Count(rows)-1,hi(0,index+step));
    clearReaderFocus();focusRow=index;
    NSIndexPath *path=[NSIndexPath indexPathForRow:index inSection:0];
    CGRect rect=[table rectForRowAtIndexPath:path];
    double viewport=table.bounds.size.height;
    if(rect.origin.y<table.contentOffset.y||rect.size.height>viewport)
        [table scrollToRowAtIndexPath:path atScrollPosition:1 animated:NO];
    else if(rect.origin.y+rect.size.height>table.contentOffset.y+viewport)
        [table scrollToRowAtIndexPath:path atScrollPosition:3 animated:NO];
    [table layoutIfNeeded];
    [[table cellForRowAtIndexPath:path].contentView viewWithTag:VReaderFocus].hidden=NO;
}
static BOOL handleStudyPress(StudyKey key){
    if(key==StudyIgnore||!acceptsStudyKeys())return NO;
    if(EQ(page,@"read")){
        if(!table||autoSliding||parking||table.dragging||pager.dragging)return NO;
        if(key==StudyUp||key==StudyDown){stepReader(key==StudyUp?-1:1);return YES;}
        if(focusRow<0||focusRow>=Count(rows))return NO;
        NSIndexPath *path=[NSIndexPath indexPathForRow:focusRow inSection:0];
        if(!Has(table.indexPathsForVisibleRows,path))return NO;
        UIView *entry=[table cellForRowAtIndexPath:path].contentView;
        UIView *cursor=[entry viewWithTag:VReaderFocus];
        if(!cursor||[cursor isHidden])return NO;
        if(key==StudyStar){triggerStudyButton(entry,991);return YES;}
        if(key==StudyMask&&On(opt[@"mask"])){triggerStudyButton(entry,VMaskTag);return YES;}
        if(key==StudyEnter){detail(rows[focusRow][0],nil);return YES;}
        return NO;
    }
    if(EQ(page,@"detail")){
        if(key!=StudyStar)return NO;
        triggerStudyButton(scroll,991);return YES;
    }
    if(!EQ(page,@"play")||!deck||Int(progress[@"end"])||key==StudyUp||key==StudyDown)return NO;
    if(expired()){doneQuiz();return YES;}
    long i=current();
    if(!liveQuestion(i))return NO;
    BOOL locked=showAnswer(On(deck[@"config"][@"instant"]),answer(i));
    BOOL speech=canPronounce(EQ(question(i)[@"type"],@"meaning"),locked);
    StudyAction command=studyAction(key,quizRevealed(),locked,On(opt[@"quizMask"]),speech,i,total());
    switch(command){
        case StudyChoose:pickAnswer(i,key-StudyOne,^{flipQuizMask(i);});break;
        case StudyFavorite:triggerStudyButton(root,QFavoriteTag);break;
        case StudyReveal:flipQuizMask(i);break;
        case StudyMoveBack:jump(i-1);break;
        case StudyMoveAhead:jump(i+1);break;
        case StudyConfirm:submit();break;
        case StudyPronounce:triggerStudyButton(root,QSoundTag);break;
        case StudyNoAction:break;
    }
    return YES;
}
