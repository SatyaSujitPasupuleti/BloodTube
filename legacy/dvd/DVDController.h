- (void)wall:(CGFloat)width height:(CGFloat)height {
    page.frame=NSMakeRect(0,0,width,MAX(height,browse.contentSize.height));
    [page addSubview:[[DVDWall alloc] initWithFrame:page.bounds] positioned:NSWindowBelow relativeTo:nil];
}
- (void)ledge:(CGFloat)y width:(CGFloat)width {
    DVDWall *lip=[[DVDWall alloc] initWithFrame:NSMakeRect(9,y,width-18,16)];
    lip.shelf=YES;[page addSubview:lip];
}
- (void)showGuide:(id)sender {if(player.hidden)[self load:5];}
- (void)closeCase:(id)sender {
    opened=nil;[self render];[page scrollPoint:NSMakePoint(0,shelfOffset)];
    for(NSNumber *key in shelfPositions){
        NSScrollView *rail=(id)[page viewWithTag:key.integerValue];
        [rail.documentView scrollPoint:NSMakePoint([shelfPositions[key] doubleValue],0)];
    }
}
- (NSButton *)toolbarIcon:(NSString *)symbol title:(NSString *)title action:(SEL)action {
    NSButton *key=[NSButton buttonWithTitle:title target:self action:action];
    key.image=[NSImage imageWithSystemSymbolName:symbol accessibilityDescription:title];
    key.symbolConfiguration=[NSImageSymbolConfiguration configurationWithPointSize:17 weight:NSFontWeightMedium];
    key.contentTintColor=GColor(0xeee0ce);
    key.imagePosition=NSImageOnly;key.bordered=NO;key.bezelStyle=NSBezelStyleRecessed;
    key.showsBorderOnlyWhileMouseInside=YES;key.toolTip=title;
    [key setAccessibilityLabel:title];[nav addSubview:key];return key;
}
- (void)goHistory:(id)sender {[self load:2];}
- (void)rememberBrowserFor:(NSInteger)target {
    if(!groups || section==5 || (target==section && target!=3))return;
    NSInteger previous=section;
    NSString *query=termsLabel,*oldMessage=message,*creator=channelName,*url=channelURL;
    NSDictionary *oldCover=channelCover,*oldHero=hero;
    NSArray *oldRows=rows;
    NSMutableArray *oldGroups=groups,*oldFinished=finished;
    NSDictionary *oldCase=opened,*oldPositions=shelfPositions;
    CGFloat oldOffset=shelfOffset,scroll=browse.contentView.bounds.origin.y;
    NSMutableDictionary *rails=[NSMutableDictionary dictionary];
    for(NSScrollView *rail in page.subviews)if([rail isKindOfClass:NSScrollView.class])
        rails[@(rail.tag)]=@(rail.contentView.bounds.origin.x);
    __weak Tube *weak=self;
    void (^restore)(void)=^{
        Tube *app=weak;if(!app)return;
        app->search.stringValue=previous==3?query ?: @"":@"";
        app->termsLabel=query;app->channelName=creator;app->channelURL=url;app->channelCover=oldCover;
        if([oldFinished containsObject:@NO]){
            app->groups=nil;[app load:previous];return;
        }
        app->request++;app->section=previous;app->groups=oldGroups;app->finished=oldFinished;
        app->opened=oldCase;app->rows=oldRows;app->message=oldMessage;app->hero=oldHero;
        app->shelfOffset=oldOffset;app->shelfPositions=[oldPositions mutableCopy];
        if(previous==6)oldGroups[0]=[app library:@"BoxSets"];
        if(previous==1||previous==2)oldGroups[0]=[app library:previous==1?@"Saved":@"History"];
        for(NSButton *b in app->sections)b.state=b.tag==(previous==2?1:previous);
        [app render];[app->page scrollPoint:NSMakePoint(0,scroll)];
        for(NSNumber *key in rails){
            NSScrollView *rail=(id)[app->page viewWithTag:key.integerValue];
            [rail.documentView scrollPoint:NSMakePoint([rails[key] doubleValue],0)];
        }
    };
    if(previous==0 && oldRows.count && ![oldFinished containsObject:@NO])discoverSnapshot=restore;
    [backStack addObject:[restore copy]];
    if(backStack.count>12)[backStack removeObjectAtIndex:0];
}
- (void)channelBack:(id)sender {
    if(!player.hidden)return;
    if(opened && section!=1 && section!=2){[self closeCase:nil];return;}
    void (^restore)(void)=backStack.lastObject;
    if(!restore)return;
    [backStack removeLastObject];[window makeFirstResponder:nil];restore();
}
- (void)visitAuthor:(id)sender {
    NSDictionary *v=[sender video];
    NSString *key=string(v[@"channel_id"]);
    if(!BTInfoChannelID(key)){
        if(!valid(v[@"id"]))return;
        NSInteger token=request;
        NSButton *link=sender;link.enabled=NO;
        resolve([@"https://www.youtube.com/watch?v=" stringByAppendingString:v[@"id"]],NO,^(NSArray *items,NSString *error){
            link.enabled=YES;
            if(token!=self->request || !link.window || link.hiddenOrHasHiddenAncestor)return;
            NSDictionary *video=items.firstObject;
            if(!BTInfoChannelID(string(video[@"channel_id"]))){link.title=@"Channel unavailable";return;}
            [(DVDLink *)link setVideo:video];[self visitAuthor:link];
        });
        return;
    }
    [self openChannel:[NSNotification notificationWithName:@"BTBrowseChannel" object:key userInfo:@{@"title":string(v[@"channel"])}]];
}
- (void)saveCover:(DVDLink *)link {
    [self record:link.video in:@"Saved"];
    link.title=[self saved:link.video]?@"Saved":@"+ Save";
    if(!NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion){
        CAKeyframeAnimation *press=[CAKeyframeAnimation animationWithKeyPath:@"transform.scale"];
        press.values=@[@1,@.90,@1.06,@1];press.duration=.24;
        [link.layer addAnimation:press forKey:@"press"];
    }
}
- (void)pick:(DVDCase *)tile {
    if(tile.kind==DVDBox){[self visitAuthor:tile];return;}
    [self play:tile.video];
}
- (void)inspectCase:(id)tile {
    if(!opened){
        shelfOffset=browse.contentView.bounds.origin.y;
        shelfPositions=[NSMutableDictionary dictionary];
        for(NSScrollView *rail in page.subviews)if([rail isKindOfClass:NSScrollView.class])
            shelfPositions[@(rail.tag)]=@(rail.contentView.bounds.origin.x);
    }
    openingSleeve=!opened;opened=[tile video];[window makeFirstResponder:nil];[self render];
}
- (BOOL)followed:(NSDictionary *)v {
    return [[[self library:@"BoxSets"] valueForKey:@"channel_id"] containsObject:string(v[@"channel_id"])];
}
- (NSInteger)followIndex {
    return [[[self library:@"BoxSets"] valueForKey:@"channel_id"] indexOfObject:string(opened[@"channel_id"])];
}
- (void)follow:(id)sender {
    NSDictionary *v=opened ?: [sender video];
    if(string(v[@"channel_id"]).length!=24)return;
    NSMutableArray *sets=[[self library:@"BoxSets"] mutableCopy];
    NSInteger i=[[sets valueForKey:@"channel_id"] indexOfObject:v[@"channel_id"]];
    if(i!=NSNotFound)[sets removeObjectAtIndex:i];
    else [sets insertObject:@{@"channel":string(v[@"channel"]),@"channel_id":v[@"channel_id"],@"id":v[@"id"]} atIndex:0];
    [self storeLibrary:sets key:@"BoxSets"];[self render];
}
- (void)librarySwitch:(id)sender {[self load:section==1?2:1];}
- (void)displayCase:(CGFloat)w {
    CGFloat height=MAX(456,browse.contentSize.height),h=MIN((w-290)/1.87,MIN(420,height*.59)),a=round(h*1.87);
    CGFloat x=round((w-a)/2);
    [self wall:w height:height];
    DVDCase *sleeve=[self tile:opened frame:NSMakeRect(x,10,a,h) kind:DVDOpen parent:page];
    if(openingSleeve){[sleeve unfold];openingSleeve=NO;}
    if(section==1||section==2)
        button(page,section==1?@"History":@"Saved videos",self,@selector(librarySwitch:),NSMakeRect(20,16,120,36));
    else button(page,@"‹  Shelves",self,@selector(closeCase:),NSMakeRect(20,16,112,36));
    NSTextField *caption=textAt(page,string(opened[@"title"]),17,NSMakeRect(24,h+17,w-48,24),YES);
    caption.alignment=NSTextAlignmentCenter;caption.toolTip=caption.stringValue;
    BOOL canFollow=string(opened[@"channel_id"]).length==24;
    CGFloat left=w/2-(canFollow?203:134);
    button(page,@"Play",self,@selector(feature:),NSMakeRect(left,h+46,122,36));
    heroSave=button(page,[self saved:opened]?@"✓  Saved":@"+  Save",self,@selector(bookmark:),NSMakeRect(left+130,h+46,128,36));
    if(canFollow){
        NSButton *follow=button(page,[self followIndex]==NSNotFound?@"Follow locally":@"Unfollow",self,@selector(follow:),NSMakeRect(left+266,h+46,140,36));
        follow.toolTip=[NSString stringWithFormat:@"%@ • Only on this Mac",string(opened[@"channel"])];
    }
    CGFloat sy=h+94,sh=height-sy-16,sw=MAX(72,round(sh*.42));
    Rail *rail=[[Rail alloc] initWithFrame:NSMakeRect(20,sy,w-40,sh)];
    rail.drawsBackground=NO;rail.tag=200;
    Canvas *strip=[[Canvas alloc] initWithFrame:NSMakeRect(0,0,MAX(w-40,rows.count*sw),sh)];
    rail.documentView=strip;[page addSubview:rail];
    CGFloat sx=MAX(0,(w-40-rows.count*sw)*.5),focus=0;
    for(NSDictionary *v in rows){
        BOOL active=[v[@"id"] isEqual:opened[@"id"]];
        DVDCase *key=[self tile:v frame:NSMakeRect(sx,active?0:9,sw,sh-(active?0:9)) kind:DVDSpine parent:strip];
        key.state=active;if(active)focus=sx;sx+=sw;
    }
    [strip scrollPoint:NSMakePoint(MAX(0,focus-w/2+sw/2),0)];
    [self ledge:height-16 width:w];[page scrollPoint:NSZeroPoint];
}
- (BOOL)caseEvent:(NSEvent *)event {
    if(!opened || !player.hidden || window.attachedSheet ||
       [window.firstResponder isKindOfClass:NSTextView.class] ||
       (event.modifierFlags & (NSEventModifierFlagCommand|NSEventModifierFlagControl|NSEventModifierFlagOption)))return NO;
    switch(event.keyCode){
        case 53:if(section==1 || section==2)return NO;[self closeCase:nil];break;
        case 36:case 76:if(!event.isARepeat)[self feature:nil];break;
        case 123:case 124:{
            NSInteger i=[[rows valueForKey:@"id"] indexOfObject:opened[@"id"]];
            if(i==NSNotFound)return NO;
            i+=event.keyCode==123?-1:1;
            if(i>=0 && i<rows.count){opened=rows[i];[self render];}
            break;
        }
        default:return NO;
    }
    return YES;
}
