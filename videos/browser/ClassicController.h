// Bind a Blood page snapshot to native result handles and AppKit views.
// A reply with no commands leaves both the current page and its handles untouched.
- (void)bindProgress:(NSDictionary *)progress {
    browseProgress=progress;
    section=[progress[@"tab"] integerValue];
    request=[progress[@"token"] integerValue];
    termsLabel=progress[@"terms"];
    channelName=progress[@"creator"];
    finished=progress[@"finished"];
    stationTopics=progress[@"topics"];
    tuning=progress[@"pending"];
}
- (void)load:(NSInteger)tab { [self pageEvent:@"load" target:tab channel:nil]; }
- (void)pageEvent:(NSString *)action target:(NSInteger)target channel:(NSDictionary *)channel {
    NSDictionary *update=BTValues(bt_page_event,@{
        @"action":action, @"target":@(target), @"current":@(request),
        @"history":historyState ?: @{}, @"progress":browseProgress ?: @{},
        @"capture":@((BOOL)(groups!=nil)), @"populated":@((BOOL)(rows.count>0)),
        @"offset":@(browse.contentView.bounds.origin.y), @"limit":@(limit), @"queries":queries ?: @[],
        @"channelID":string(channel[@"id"]), @"channelName":string(channel[@"title"]), @"search":search.stringValue
    },NO);
    if(!update)return;
    NSDictionary *snapshot=update[@"snapshot"], *plan=[update[@"page"] firstObject];
    NSDictionary *restore=[snapshot[@"restore"] firstObject], *entry=resultHandles[restore[@"handle"] ?: @0];
    NSMutableDictionary *handles=[NSMutableDictionary dictionary];
    for(NSNumber *key in snapshot[@"retain"]) handles[key]=resultHandles[key];
    if([snapshot[@"store"] unsignedIntegerValue])
        handles[snapshot[@"store"]]=@{@"groups":groups,@"rows":rows ?: @[]};
    resultHandles=handles;
    historyState=snapshot[@"history"];
    backStack=historyState[@"pages"];
    for (NSString *op in plan[@"commands"]) {
        if ([op isEqual:@"bind"]) [self bindProgress:plan[@"progress"]];
        else if ([op isEqual:@"context"]) search.stringValue=plan[@"searchText"];
        else if ([op isEqual:@"cover"]) channelCover=@{@"channel_id":browseProgress[@"channelID"],@"channel":channelName};
        else if ([op isEqual:@"clearCover"]) channelCover=nil;
        else if ([op isEqual:@"handles"]) {groups=entry[@"groups"];rows=entry[@"rows"];hero=BTBindRows(groups,browseProgress[@"preview"]).firstObject;}
        else if ([op isEqual:@"scroll"]) [page scrollPoint:NSMakePoint(0,[restore[@"page"][@"offset"] doubleValue])];
        else if ([op isEqual:@"refresh"]) groups[0]=[self library:plan[@"library"]];
        else if ([op isEqual:@"guide"]) {
            stations = [NSMutableArray array];
            bt_guide_reset(guideSession,BTGuideFields);
            heroSave = nil;
        } else if ([op isEqual:@"blur"]) [window makeFirstResponder:nil];
        else if ([op isEqual:@"clearHero"]) hero = nil;
        else if ([op isEqual:@"select"]) {
            for (NSButton *button in sections) button.state = button.tag == [plan[@"selected"] integerValue];
        } else if ([op isEqual:@"reset"]) {
            [page scrollPoint:NSZeroPoint];
            page.subviews = @[];
        } else if ([op isEqual:@"groups"]) groups=[NSMutableArray array];
        else if ([op isEqual:@"tune"]) [self switchTV:liveTopic];
        else if ([op isEqual:@"library"]) [groups addObject:[self library:plan[@"library"]]];
        else if ([op isEqual:@"fetch"]) [self fetchShelves:plan];
        else if ([op isEqual:@"render"]) [self render];
    }
}
- (void)fetchShelves:(NSDictionary *)plan {
    for (NSDictionary *job in plan[@"inputs"]) {
        [groups addObject:@[]];
        [self fetchJob:job station:nil];
    }
}
- (void)fetchJob:(NSDictionary *)job station:(NSDictionary *)pick {
    resolve(job[@"extract"],[job[@"creators"] boolValue],^(NSDictionary *result,NSString *error){
        NSArray *items=result[@"items"] ?: @[];
        NSDictionary *reply=BTValues(bt_complete,@{
            @"progress":self->browseProgress, @"index":job[@"index"], @"token":job[@"token"], @"current":@(self->request),
            @"count":@(items.count), @"error":error ?: @"", @"creators":result[@"creators"] ?: @[], @"shelves":self->shelves ?: @[]
        },pick!=nil);
        [self applyReply:reply items:items station:pick];
    });
}
- (void)applyReply:(NSDictionary *)reply items:(NSArray *)items station:(NSDictionary *)pick {
    NSUInteger slot = [reply[@"index"] unsignedIntegerValue];
    for (NSString *op in reply[@"commands"]) {
        if ([op isEqual:@"bind"]) [self bindProgress:reply[@"progress"]];
        else if ([op isEqual:@"programs"]) stations[slot] = guidePrograms(pick,items);
        else if ([op isEqual:@"uploads"]) items = BTValues(bt_programs,@{@"pick":channelCover ?: @{},@"uploads":items},NO);
        else if ([op isEqual:@"results"]) groups[slot] = items;
        else if ([op isEqual:@"feature"]) hero = BTBindRows(groups,browseProgress[@"preview"]).firstObject;
        else if ([op isEqual:@"stations"]) [self updateStations:reply[@"stations"]];
        else if ([op isEqual:@"render"]) [self render];
    }
}
- (NSView *)featuredList {
    for(NSView *v in page.subviews)if([v.identifier isEqual:@"mix"])return v;
    return nil;
}
- (void)creatorLink:(ClassicKey *)link video:(NSDictionary *)v request:(NSNumber *)token {
    NSString *key=string(v[@"channel_id"]);
    NSDictionary *plan=BTValues(bt_creator,@{@"channel":key,@"video":string(v[@"id"]),
        @"token":token ?: @0,@"current":@(request),@"visible":(link.window && !link.hiddenOrHasHiddenAncestor ? @YES : @NO)},token!=nil);
    for(NSString *op in plan[@"commands"]){
        if([op isEqual:@"disable"])link.enabled=NO;
        else if([op isEqual:@"enable"])link.enabled=YES;
        else if([op isEqual:@"resolve"]){
            resolve(plan[@"extract"],NO,^(NSDictionary *result,NSString *error){
                [self creatorLink:link video:result[@"video"] request:plan[@"generation"]];
            });
        }else if([op isEqual:@"error"])link.title=plan[@"label"];
        else if([op isEqual:@"bind"])link.video=v;
        else if([op isEqual:@"open"])[self dispatchBrowse:@"channel" sender:link values:@{@"id":key,@"title":string(v[@"channel"])}];
    }
}
- (void)visitAuthor:(id)sender { [self creatorLink:sender video:[sender video] request:nil]; }
- (void)pick:(ClassicRow *)tile {[self play:tile.video];}
