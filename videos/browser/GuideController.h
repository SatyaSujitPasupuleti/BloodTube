- (void)updateGuideClock {
    if(!guideClock)return;
    static NSDateFormatter *clock;
    if(!clock){clock=[NSDateFormatter new];clock.timeStyle=NSDateFormatterShortStyle;}
    NSString *time=[clock stringFromDate:NSDate.date];
    if(![guideClock.stringValue isEqual:time])guideClock.stringValue=time;
}
- (void)updateStations:(NSArray *)picks {
    for (NSDictionary *station in picks) {
        NSUInteger group = [station[@"group"] unsignedIntegerValue];
        NSDictionary *pick = groups[group][[station[@"row"] unsignedIntegerValue]];
        [stations addObject:@[pick]];
        [self fetchJob:station station:pick];
    }
}
- (void)artFor:(GuideCell *)cell {
    [self loadArtwork:cell video:cell.item[@"id"] preview:cell.preview];
}
#import "Artwork.h"
- (void)guideChoose:(GuideCell *)cell {
    [self windowInput:BTCellInput value:cell.tag column:0 event:nil];
}
- (void)guideChannel:(GuideCell *)cell {
    [self dispatchBrowse:@"channel" sender:cell values:@{@"id":cell.identifier,@"title":cell.title}];
}
- (void)stepGuide:(NSInteger)delta column:(NSInteger)dx {
    [self windowInput:BTStepInput value:delta column:dx event:nil];
}
- (void)guidePage:(NSButton *)sender {
    [self windowInput:BTPageInput value:sender.tag column:0 event:nil];
}
- (void)renderGuide {
    CGFloat w=browse.contentSize.width,h=browse.contentSize.height;
    page.subviews=@[];page.frame=NSMakeRect(0,0,w,h);
    GuideBoard *board=[[GuideBoard alloc] initWithFrame:page.bounds];[page addSubview:board];
    double metrics[8];
    double frames[176] = {0};
    bt_guide_surface(w,h,guideSession,BTGuideFields,metrics,8,frames,176);
    guideRow=guideSession[BTGuideRow];
    guideColumn=guideSession[BTGuideColumn];
    CGFloat top=metrics[0];
    board.split=top;
    NSDictionary *view=BTValues(bt_listings,@{@"rows":BTDisplayRows(stations),@"saved":[self library:preferenceKeys[@"favorites"]],@"page":@{
        @"titleSize":@(metrics[7]),@"topics":stationTopics ?: @[],@"pending":tuning ?: @[],
        @"capacity":@(guideSession[BTGuideCapacity]),@"row":@(guideRow),@"column":@(guideColumn),
        @"shelves":shelves ?: @[],@"finished":finished ?: @[]
    }},NO);
    rows=BTBindRows(stations,view[@"queue"]);
    guideClock=BTLabels(board,view[@"clock"],frames)[@"clock"];
    [self updateGuideClock];
    BTLabels(board,view[@"labels"],frames);
    heroSave=BTButtons(board,view[@"actions"],self,frames)[@"save"];
    hero=nil;
    for(NSDictionary *cell in [view[@"cover"] arrayByAddingObjectsFromArray:view[@"cells"]]){
        GuideCell *key=[[GuideCell alloc] initWithFrame:BTFrame(frames,[cell[@"frame"] unsignedIntegerValue])];
        key.bordered=NO;key.target=self;key.preview=[cell[@"preview"] boolValue];
        key.title=cell[@"title"];key.number=[cell[@"number"] integerValue];
        key.tag=[cell[@"tag"] integerValue];key.selected=[cell[@"selected"] boolValue];
        key.enabled=[cell[@"enabled"] boolValue];
        if([cell[@"action"] length])key.action=BTSelector(cell[@"action"]);
        key.identifier=cell[@"creator"];key.topic=cell[@"topic"];
        if([cell[@"artwork"] boolValue]){
            key.item=stations[[cell[@"row"] integerValue]][[cell[@"column"] integerValue]];
            [self artFor:key];
        }
        if(key.title.length)key.toolTip=key.title;
        [key setAccessibilityLabel:cell[@"accessibility"]];
        [board addSubview:key];
        if(key.preview){hero=key.item;BTLabels(board,view[@"preview"],frames);}
    }
}
