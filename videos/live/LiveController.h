- (NSArray *)tvPresets {return browserModel[@"channels"];}
- (void)installTV {
    tvLineups=[NSMutableDictionary dictionary];
    tv=[BTTelevision new];
    [self mountKeys:browserModel[@"controls"][@"receiver"] in:tv video:nil values:nil frames:NULL];
    NSArray *saved=[NSUserDefaults.standardUserDefaults stringArrayForKey:preferenceKeys[@"channels"]];
    [self tvEvent:@"install" values:@{@"feeds":[self tvPresets],@"saved":saved ?: @[]}];
}
- (NSTextField *)feedField:(NSDictionary *)plan in:(Canvas *)panel {
    NSTextField *field=[[NSTextField alloc] initWithFrame:BTBounds(plan[@"fieldFrame"])];
    if([plan[@"large"] boolValue])field.controlSize=NSControlSizeLarge;
    field.placeholderString=plan[@"placeholder"];
    field.stringValue=plan[@"custom"] ?: plan[@"text"];
    [panel addSubview:field];
    return field;
}
- (NSArray *)checkedTopics:(NSArray *)choices {
    NSMutableArray *selected=[NSMutableArray array];
    for(NSButton *button in choices)if(button.state==NSControlStateValueOn)[selected addObject:button.title];
    return selected;
}
- (void)feedSheet:(NSDictionary *)plan {
    NSAlert *alert=[NSAlert new];
    alert.messageText=plan[@"title"];
    alert.informativeText=plan[@"help"];
    Canvas *panel=[[Canvas alloc] initWithFrame:BTBounds(plan[@"panelFrame"])];
    NSArray *checks=[self mountKeys:plan[@"buttons"] in:panel video:nil values:nil frames:NULL];
    NSTextField *field=[self feedField:plan in:panel];
    alert.accessoryView=panel;
    [alert addButtonWithTitle:plan[@"accept"]];
    [alert addButtonWithTitle:plan[@"cancel"]];
    alert.window.initialFirstResponder=field;
    [alert beginSheetModalForWindow:window completionHandler:^(NSModalResponse answer){
        [self tvEvent:@"feeds" values:@{@"mode":plan[@"mode"],@"selected":[self checkedTopics:checks],@"text":field.stringValue,
                                     @"accepted":answer==NSAlertFirstButtonReturn ? @YES : @NO}];
    }];
}
- (void)addFeed:(id)sender {[self tvEvent:@"addFeed" values:@{}];}
- (void)configureTV:(id)sender {[self tvEvent:@"editFeeds" values:@{}];}
- (NSDictionary *)tvEvent:(NSString *)event values:(NSDictionary *)values {
    return [self tvEvent:event values:values deck:nil];
}
- (NSDictionary *)tvEvent:(NSString *)event values:(NSDictionary *)values deck:(NSArray *)deck {
    NSMutableDictionary *input=[values mutableCopy];
    input[@"event"]=event;input[@"state"]=stationState ?: @{};input[@"current"]=@(request);
    input[@"sheet"]=@((BOOL)(window.attachedSheet!=nil));
    input[@"currentVideoID"]=string(current[@"id"]);
    input[@"closed"]=windowSession[@"closed"] ?: @NO;
    input[@"picture"]=@(pip);
    input[@"panelActive"]=@(floating.pictureInPictureActive);
    input[@"configured"]=@((BOOL)([NSUserDefaults.standardUserDefaults stringArrayForKey:preferenceKeys[@"channels"]]!=nil));
    if(deck)[input addEntriesFromDictionary:@{@"items":deck,@"seed":@(arc4random_uniform(2147483646)+1)}];
    NSDictionary *update=BTValues(bt_tuner,input,deck!=nil);
    NSDictionary *plan=update[@"plan"],*state=update[@"state"];
    for(NSString *command in update[@"commands"]){
        if(BTRunHostMethod(self,@"live",command))continue;
        if([command isEqual:@"save"])[NSUserDefaults.standardUserDefaults setObject:state[@"channels"] forKey:preferenceKeys[@"channels"]];
        else if([command isEqual:@"bind"]){
            stationState=state;
            request=[update[@"request"] integerValue];
            tvChannels=state[@"channels"];liveRunning=[state[@"active"] boolValue];
            liveTopic=[state[@"topic"] integerValue];liveSlot=[state[@"slot"] integerValue];
            liveFailures=[state[@"failures"] integerValue];
        }else if([command isEqual:@"browseLabel"])browseKey.title=playerStyle[@"browse"];
        else if([command isEqual:@"clearBanner"]){
            player.liveHeading=nil;player.needsDisplay=YES;
        }else if([command isEqual:@"defer"])[self windowEvent:@"channel" channel:[plan[@"target"] integerValue]];
        else if([command isEqual:@"dial"])tv.number=[plan[@"number"] integerValue];
        else if([command isEqual:@"resetPlayback"])[self engine:BTResetEngine];
        else if([command isEqual:@"clearRows"])rows=@[];
        else if([command isEqual:@"dropDeck"])liveDeck=nil;
        else if([command isEqual:@"clearError"])liveError=nil;
        else if([command isEqual:@"select"]){
            for(NSButton *key in sections)key.state=key.tag==[plan[@"section"] integerValue];
        }else if([command isEqual:@"announce"]){
            tv.channel=plan[@"name"];stationID.channel=plan[@"banner"];[stationID tune];
        }else if([command isEqual:@"program"]){
            stationID.program=plan[@"program"];stationID.needsDisplay=YES;
        }else if([command isEqual:@"headline"])headline.stringValue=plan[@"title"];
        else if([command isEqual:@"loading"])[self status:BTLoadingPhase height:0 message:nil];
        else if([command isEqual:@"present"])[self applyCinema:BTCinemaPresent];
        else if([command isEqual:@"prompt"])[self feedSheet:[update[@"dialogs"] firstObject]];
        else if([command isEqual:@"fetch"]){
            NSNumber *token=update[@"request"];
            __weak Tube *owner=self;
            resolve(plan[@"extract"],NO,^(NSDictionary *result,NSString *error){
                [owner tvEvent:@"received" values:@{@"token":token} deck:result[@"items"] ?: @[]];
            });
        }else if([command isEqual:@"cache"]){
            [tvLineups removeObjectForKey:plan[@"evict"]];
            tvLineups[plan[@"query"]]=liveDeck=BTStationHandles(deck,update[@"order"]);
        }else if([command isEqual:@"reuse"])liveDeck=BTRotation(tvLineups[plan[@"query"]],update[@"avoidFirst"]);
        else if([command isEqual:@"shuffle"])liveDeck=BTRotation(liveDeck,update[@"avoidFirst"]);
        else if([command isEqual:@"play"]){
            NSDictionary *program=update[@"playback"];
            [self play:liveDeck[[program[@"slot"] unsignedIntegerValue]] program:program];
        }else if([command isEqual:@"flush"])[tvLineups removeAllObjects];
        else if([command isEqual:@"detach"]){[screen.player pause];screen.player=nil;}
        else if([command isEqual:@"error"])liveError=plan[@"program"];
        else [self presentControls:command];
    }
    return plan;
}
- (void)channelMenu:(NSButton *)sender {
    NSDictionary *plan=[self tvEvent:@"menu" values:@{}];
    NSMenu *menu=[self menuFor:plan[@"choices"] title:@""];
    [menu popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,NSHeight(sender.bounds)) inView:sender];
}
- (void)stepChannel:(id)sender {
    [(BTChannelKey *)sender clickFeedback];
    [self tvEvent:@"step" values:@{@"delta":@([sender tag])}];
}
- (void)loadStation:(id)sender {[self switchTV:[sender tag]];}
- (void)switchTV:(NSInteger)channel {
    [self tvEvent:@"tune" values:@{@"channel":@(channel)}];
}
- (void)renderLive {
    page.subviews=@[];page.frame=NSMakeRect(0,0,browse.contentSize.width,browse.contentSize.height);
    NSButton *resume=[NSButton buttonWithTitle:playerStyle[@"resume"] target:self action:@selector(loadStation:)];
    NSDictionary *layout=[self tvEvent:@"resume" values:@{@"width":@(NSWidth(page.bounds)),@"height":@(NSHeight(page.bounds))}];
    resume.tag=[layout[@"target"] integerValue];resume.frame=BTBounds(layout[@"resume"]);[page addSubview:resume];
}
- (void)endStation { [self tvEvent:@"end" values:@{}]; }
- (void)advanceStation:(BOOL)failed {
    [self tvEvent:@"advance" values:@{@"failed":@(failed),@"count":@(liveDeck.count)}];
}
- (void)stationEnded:(NSNotification *)note {
    dispatch_async(dispatch_get_main_queue(),^{
        [self tvEvent:@"ended" values:@{@"currentItem":@((BOOL)(note.object==self->screen.player.currentItem)),
            @"direct":@((BOOL)(self->movie!=nil)), @"count":@(self->liveDeck.count),
            @"failed":@([note.name isEqual:AVPlayerItemFailedToPlayToEndTimeNotification])}];
    });
}
