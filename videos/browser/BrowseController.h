// Library, browsing, onboarding and search. Methods of Tube, included by Native.m.
- (NSArray *)library:(NSString *)key {
    return [NSUserDefaults.standardUserDefaults arrayForKey:key] ?: @[];
}
- (void)storeLibrary:(NSArray *)items key:(NSString *)key {
    [NSUserDefaults.standardUserDefaults setObject:items forKey:key];
}
- (id)library:(NSString *)key item:(NSDictionary *)video lookup:(BOOL)lookup {
    NSDictionary *item=[video dictionaryWithValuesForKeys:browserModel[@"savedFields"]] ?: @{};
    return BTValues(bt_library,@{@"library":key,@"item":item,@"previous":[self library:key]},lookup);
}
- (BOOL)followed:(NSDictionary *)v {
    return [[self library:preferenceKeys[@"subscriptions"] item:v lookup:YES][@"contains"] boolValue];
}
- (BOOL)saved:(NSDictionary *)v {
    return [[self library:preferenceKeys[@"favorites"] item:v lookup:YES][@"contains"] boolValue];
}
- (void)record:(NSDictionary *)v in:(NSString *)key {
    NSArray *items = [self library:key item:v lookup:NO];
    if (items) [self storeLibrary:items key:key];
}
- (NSString *)favoriteTitle:(NSDictionary *)video {
    return [self library:preferenceKeys[@"favorites"] item:video lookup:YES][@"title"];
}
- (void)bookmark:(id)sender { [self dispatchBrowse:@"bookmark" sender:sender values:@{}]; }
- (void)saveCover:(ClassicKey *)sender { [self dispatchBrowse:@"star" sender:sender values:@{}]; }
- (void)follow:(id)sender { [self dispatchBrowse:@"follow" sender:sender values:@{}]; }
- (void)tile:(NSDictionary *)v spec:(NSDictionary *)spec plan:(NSDictionary *)plan parent:(NSView *)parent {
    NSRect frame = BTBounds(spec[@"frame"]);
    ClassicRow *tile = [[ClassicRow alloc] initWithFrame:frame];
    tile.bordered = NO;
    tile.video = v;
    tile.target = self;
    BOOL creator = [plan[@"creator"] boolValue];
    tile.action = BTSelector(plan[@"primary"]);
    tile.title = @"";
    tile.toolTip = spec[@"label"];
    [tile setAccessibilityLabel:tile.toolTip];
    [parent addSubview:tile];
    CGFloat w = NSWidth(frame);
    NSString *name = string(v[@"channel"]);
    CGFloat measured = [tile.toolTip sizeWithAttributes:@{NSFontAttributeName:[NSFont systemFontOfSize:[plan[@"titleSize"] doubleValue] weight:BTFontWeight([plan[@"titleWeight"] intValue])]}].width;
    bt_tile_frames(w,measured,name.length,creator,tile->frames,24);
    tile.labels = @[spec[@"label"],spec[@"info"],spec[@"runtime"]];
    [self mountKeys:plan[@"links"] in:tile video:v values:spec frames:tile->frames];
    [self loadArt:tile];
}
- (void)loadArt:(Tile *)tile {
    [self loadArtwork:tile video:tile.video[@"id"] preview:NO];
}
- (void)feature:(id)sender {
    [self play:hero];
}
- (void)render {
    CGFloat w = browse.contentSize.width;
    int64_t state[2];
    int64_t content = bt_browser_view(section,w,backStack.count,state,2);
    if (content == BTWaitForLayout) return;
    backKey.enabled = state[0] != 0;
    ClassicBar *top = (id)nav;
    top.caption = browserModel[@"titles"][section];
    top.needsDisplay = YES;
    for (NSButton *key in sections) key.state = key.tag == state[1];
    if (content == BTReceiverPage) { [self renderLive]; return; }
    if (content == BTGuidePage) { [self renderGuide]; return; }
    CGFloat offset = browse.contentView.bounds.origin.y;
    page.subviews = @[];
    heroSave = nil;
    NSDictionary *plan = BTValues(bt_shelves, @{
        @"rows":BTDisplayRows(groups), @"saved":[self library:preferenceKeys[@"favorites"]], @"followed":[self library:preferenceKeys[@"subscriptions"]],
        @"layout":@{@"width":@(w), @"height":@(browse.contentSize.height),
        @"finished":finished ?: @[], @"message":browseProgress[@"message"] ?: @"", @"request":@{
        @"titles":shelves ?: @[], @"depth":@(MAX(0,limit)), @"section":@(section),
        @"channel":channelName ?: @"", @"terms":termsLabel ?: @"", @"caption":top.caption ?: @""
    }}}, hero != nil);
    rows=BTBindRows(groups,plan[@"queue"]);
    for (NSDictionary *shelf in plan[@"groups"]) {
        ClassicSection *bar = [[ClassicSection alloc] initWithFrame:BTBounds(shelf[@"header"])];
        bar.title = shelf[@"title"];
        [page addSubview:bar];
        NSRect content = BTBounds(shelf[@"content"]);
        if ([shelf[@"placeholder"] boolValue]) {
            textAt(page, shelf[@"message"], [plan[@"emptySize"] doubleValue], content, [plan[@"emptyWeight"] intValue]).textColor = GColor([plan[@"emptyColor"] unsignedIntValue]);
            continue;
        }
        Canvas *list = [[Canvas alloc] initWithFrame:content];
        list.identifier = shelf[@"identifier"];
        [page addSubview:list];
        for (NSDictionary *entry in shelf[@"items"]) {
            NSDictionary *v = rows[[entry[@"queueIndex"] unsignedIntegerValue]];
            [self tile:v spec:entry plan:plan parent:list];
        }
        for (NSDictionary *slot in shelf[@"subscriptionTarget"]) {
            NSDictionary *video=groups[[slot[@"group"] unsignedIntegerValue]][[slot[@"row"] unsignedIntegerValue]];
            [self mountKeys:plan[@"subscriptionKeys"] in:bar video:video values:shelf frames:NULL];
        }
    }
    page.frame = BTBounds(plan[@"bounds"]);
    [page scrollPoint:NSMakePoint(0, offset)];
}
- (void)openAccount:(id)sender {
    [self dispatchBrowse:@"account" sender:sender values:@{
        @"accountEnabled":@((BOOL)(account!=nil)),@"accountActive":@((BOOL)(BTActive!=nil)),
        @"sheet":@((BOOL)(window.attachedSheet!=nil))}];
}
- (void)detailsChanged:(NSNotification *)note { [self layoutWindow]; }
- (void)toggleDetails:(id)sender {
    [self dispatchBrowse:@"details" sender:sender values:@{@"id":string(current[@"id"]),
        @"ready":@((BOOL)(metadata != nil)),@"details":@((BOOL)(BTDetailsForWindow(window) != nil))}];
}
- (void)openChannel:(NSNotification *)notification {
    [self dispatchBrowse:@"channel" sender:nil values:@{@"id":string(notification.object),
        @"title":string(notification.userInfo[@"title"])}];
}
- (void)homeEvent:(NSString *)event selected:(NSArray *)selected text:(NSString *)text {
    NSUserDefaults *defaults = NSUserDefaults.standardUserDefaults;
    NSDictionary *plan = BTValues(bt_home,@{
        @"event":event, @"stored":[defaults stringArrayForKey:preferenceKeys[@"topics"]] ?: @[],
        @"sheet":preferences ? @YES : @NO, @"selected":selected ?: @[], @"text":text ?: @""
    },NO);
    NSDictionary *selection = [plan[@"selection"] firstObject];
    for (NSString *op in plan[@"commands"]) {
        if ([op isEqual:@"present"]) [self presentWindow];
        else if ([op isEqual:@"sheet"]) [self presentTopics:[plan[@"panel"] firstObject]];
        else if ([op isEqual:@"validate"]) [self topicChanged:nil];
        else if ([op isEqual:@"dismiss"]) {
            customTopics.delegate=nil;
            [window endSheet:preferences];
            preferences = nil;
        } else if ([op isEqual:@"save"]) [defaults setObject:selection[@"names"] forKey:preferenceKeys[@"topics"]];
        else if ([op isEqual:@"clearHistory"]) [self pageEvent:@"clear" target:0 channel:nil];
        else if ([op isEqual:@"install"]) {
            groups = nil;
            queries = selection[@"queries"];
            shelves = selection[@"names"];
        } else if ([op isEqual:@"load"]) [self load:[selection[@"tab"] integerValue]];
    }
}
- (void)applyTopics:(NSArray *)topics {
    [self homeEvent:@"apply" selected:topics text:nil];
}
- (void)controlTextDidChange:(NSNotification *)note {
    if(note.object==customTopics)[self topicChanged:nil];
}
- (void)saveTopics:(NSButton *)sender {
    [self homeEvent:sender.identifier selected:[self checkedTopics:topicChoices] text:customTopics.stringValue];
}
- (void)topicChanged:(NSButton *)sender {
    NSDictionary *selection = BTFeeds([self checkedTopics:topicChoices],customTopics.stringValue,NO);
    topicDone.enabled = [selection[@"valid"] boolValue];
    topicStatus.textColor = GColor([selection[@"statusColor"] integerValue]);
    topicStatus.stringValue = selection[@"status"];
}
- (void)customize:(id)sender {
    [self homeEvent:@"edit" selected:nil text:nil];
}
- (void)presentTopics:(NSDictionary *)plan {
    preferences = [[NSPanel alloc] initWithContentRect:BTBounds(plan[@"panelFrame"])
                                             styleMask:NSWindowStyleMaskTitled
                                               backing:NSBackingStoreBuffered
                                                 defer:NO];
    preferences.title = plan[@"title"];
    preferences.backgroundColor = GColor([plan[@"background"] integerValue]);
    preferences.appearance = nav.appearance;
    Canvas *panel = [[Canvas alloc] initWithFrame:preferences.contentView.bounds];
    preferences.contentView = panel;
    topicStatus = BTLabels(panel,plan[@"labels"],NULL)[@"status"];
    topicChoices = [self mountKeys:plan[@"buttons"] in:panel video:nil values:nil frames:NULL];
    customTopics = [self feedField:plan in:panel];
    customTopics.delegate = self;
    [self mountKeys:plan[@"actions"] in:panel video:nil values:nil frames:NULL];
    [self topicChanged:nil];
    [window beginSheet:preferences completionHandler:nil];
}
- (void)dispatchBrowse:(NSString *)event sender:(id)sender values:(NSDictionary *)values {
    NSMutableDictionary *input=[values mutableCopy];
    input[@"closed"]=windowSession[@"closed"] ?: @NO;
    input[@"event"]=event; input[@"section"]=@(section); input[@"live"]=@(liveRunning);
    input[@"browsing"]=@(player.hidden); input[@"history"]=backStack.count ? @YES : @NO;
    input[@"featured"]=[historyState[@"featured"] count] ? @YES : @NO;
    NSDictionary *plan=BTValues(bt_browser_action,input,sender==searchGo);
    NSInteger target=[plan[@"tab"] integerValue];
    for(NSString *op in plan[@"commands"]){
        if(BTRunHostMethod(self,@"browse",op))continue;
        if([op isEqual:@"focus"])[search selectText:nil];
        else if([op isEqual:@"blur"])[window makeFirstResponder:nil];
        else if([op isEqual:@"text"])search.stringValue=plan[@"text"];
        else if([op isEqual:@"play"])[self play:@{@"id":plan[@"id"],@"title":plan[@"title"]}];
        else if([op isEqual:@"account"])BTAccountMenu(window);
        else if([op isEqual:@"menu"])[self channelMenu:sender];
        else if([op isEqual:@"depart"])[self back:nil];
        else if([op isEqual:@"details"])BTShowVideoDetails(window,current,player);
        else if([op isEqual:@"close"])BTCloseVideoDetails(window);
        else if([op isEqual:@"channel"])[self pageEvent:@"load" target:target channel:plan];
        else if([op isEqual:@"back"] || [op isEqual:@"featured"])[self pageEvent:op target:target channel:nil];
        else if([op isEqual:@"writeCurrent"])[self record:current in:plan[@"library"]];
        else if([op isEqual:@"writePreview"])[self record:hero in:plan[@"library"]];
        else if([op isEqual:@"writeRow"])[self record:[sender video] in:plan[@"library"]];
        else if([op isEqual:@"badge"])[(NSButton *)sender setState:[self saved:[sender video]]];
        else if([op isEqual:@"saveLabel"])save.title=[self favoriteTitle:current];
        else if([op isEqual:@"previewLabel"])heroSave.title=[self favoriteTitle:hero];
        else if([op isEqual:@"refresh"])groups[0]=[self library:plan[@"library"]];
        else if([op isEqual:@"load"])[self load:target];
    }
}
- (void)navigate:(NSButton *)sender { [self dispatchBrowse:@"tab" sender:sender values:@{@"target":@(sender.tag)}]; }
- (void)channelBack:(id)sender { [self dispatchBrowse:@"back" sender:sender values:@{}]; }
- (void)showGuide:(id)sender { [self dispatchBrowse:@"guide" sender:sender values:@{}]; }
- (void)submit:(id)sender {
    [self dispatchBrowse:@"search" sender:sender values:@{@"text":search.stringValue}];
}
- (void)focus:(id)sender {
    [self windowEvent:@"search" channel:0];
}
