// App visibility, floating playback and restoration. Methods of Tube, included by Native.m.
// A floating player is an explicit request to keep watching outside the main window.
- (void)restoreInlineSurface {
    [surface removeFromSuperview];
    NSString *anchor=browserModel[@"host"][@"inlineAnchor"];
    [player addSubview:surface positioned:NSWindowBelow relativeTo:controlViews[anchor]];
}
- (BOOL)canPlay {
    return bt_can_play([windowSession[@"visibilityMask"] integerValue],NSApp.active,window.visible,window.miniaturized,
                       pip,background.state == NSControlStateValueOn);
}
- (void)enforcePolicy:(id)sender {
    [self transportInput:@{@"event":@"policy",@"allowed":@([self canPlay])}];
}
- (void)visibilityChanged:(NSNotification *)note {
    if (note.object != window && note.object != NSApp) return;
    [self dispatchWindow:@"visibility" facts:@{@"visibilityCode":@([BTVisibilityEvents() indexOfObject:note.name])}];
}
- (void)windowEvent:(NSString *)event channel:(NSInteger)channel {
    [self dispatchWindow:event facts:@{@"channel":@(channel)}];
}
- (BOOL)dispatchWindow:(NSString *)event facts:(NSDictionary *)observations {
    NSMutableDictionary *facts=[observations mutableCopy];
    facts[@"state"]=windowSession ?: @{};
    facts[@"event"]=event;facts[@"section"]=@(section);facts[@"request"]=@(request);
    facts[@"browsing"]=@(player.hidden);facts[@"cinema"]=@(cinema);
    facts[@"direct"]=movie ? @YES : @NO;
    NSDictionary *plan=BTValues(bt_window_event,facts,NO);
    [self applyWindow:plan video:nil queue:nil];
    return [plan[@"restored"] boolValue];
}
- (NSInteger)mediaGeneration { return [windowSession[@"generation"] integerValue]; }
- (void)applyWindow:(NSDictionary *)plan video:(NSDictionary *)item queue:(NSDictionary *)selection {
    if(!plan)return;
    NSDictionary *video=pendingVideo;
    windowSession=plan[@"state"];
    pip=[windowSession[@"picture"][@"floating"] boolValue];
    for(NSString *op in plan[@"commands"]){
        if(BTRunHostMethod(self,@"window",op))continue;
        if([op isEqual:@"opening"])[self presentControls:op];
        else if([op isEqual:@"retain"])pendingVideo=item;
        else if([op isEqual:@"resetPlayer"]){
            screen.allowsPictureInPicturePlayback=NO;
            screen.allowsPictureInPicturePlayback=[playerStyle[@"allowPicture"] boolValue];
        }else if([op isEqual:@"queue"])queuePlan=selection;
        else if([op isEqual:@"rows"])queue=rows;
        else if([op isEqual:@"activateStation"])[self tvEvent:@"opened" values:@{}];
        else if([op isEqual:@"stationQueue"])queue=liveDeck;
        else if([op isEqual:@"programBanner"]){
            stationID.channel=selection[@"program"][@"banner"];
            stationID.program=string(item[@"title"]);
        }else if([op isEqual:@"stationControls"]){
            [self presentControls:@"station"];
            stationID.needsDisplay=YES;
        }else if([op isEqual:@"stationHeading"]){
            player.liveHeading=selection[@"program"][@"heading"];
            player.needsDisplay=YES;
        }else if([op isEqual:@"browseLabel"])browseKey.title=selection[@"browse"];
        else if([op isEqual:@"background"])background.state=[selection[@"background"] boolValue];
        else if([op isEqual:@"pauseAdaptive"])[screen.player pause];
        else if([op isEqual:@"prepare"])[self bindVideo:item plan:selection commands:selection[@"setup"] error:nil];
        else if([op isEqual:@"resolve"])[self resolveVideo:selection token:[plan[@"state"][@"generation"] integerValue]];
        else if([op isEqual:@"probe"])[self probe:floating token:self.mediaGeneration];
        else if([op isEqual:@"schedule"]){
            AVPictureInPictureController *controller=floating;
            NSInteger token=self.mediaGeneration;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,[plan[@"delayMS"] longLongValue]*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
                [self probe:controller token:token];
            });
        }else if([op isEqual:@"missing"])[self status:BTMissingPhase height:0 message:[plan[@"failure"] length] ? plan[@"failure"] : nil];
        else if([op isEqual:@"timeout"])[self status:BTTimeoutPhase height:0 message:nil];
        else if([op isEqual:@"unsupported"])[self status:BTUnsupportedPhase height:0 message:nil];
        else if([op isEqual:@"startPicture"])[floating startPictureInPicture];
        else if([op isEqual:@"stopPicture"])[floating stopPictureInPicture];
        else if([op isEqual:@"discard"])pendingVideo=nil;
        else if([op isEqual:@"play"])[self play:video program:plan[@"resumeProgram"]];
        else if([op isEqual:@"tune"])[self switchTV:[plan[@"channel"] integerValue]];
        else if([op isEqual:@"depart"])[self back:nil];
        else if([op isEqual:@"browser"]){
            [self presentControls:@"browser"];
        }else if([op isEqual:@"exitCinema"])[self applyCinema:BTCinemaDismiss];
        else if([op isEqual:@"preview"])heroSave.title=[self favoriteTitle:hero];
        else if([op isEqual:@"refresh"])groups[0]=[self library:plan[@"library"]];
        else if([op isEqual:@"focus"])[search selectText:nil];
        else if([op isEqual:@"blur"])[window makeFirstResponder:nil];
        else if([op isEqual:@"moviePanel"] || [op isEqual:@"captionPanel"] || [op isEqual:@"playerPanel"])
            [self attachPanel:plan];
        else if([op isEqual:@"mini"])[self dispatchWindow:@"mini" facts:@{
            @"panel":@{@"token":plan[@"state"][@"generation"]},
            @"width":@([NSUserDefaults.standardUserDefaults doubleForKey:preferenceKeys[@"width"]]),
            @"currentVideo":current ? @YES : @NO, @"hasMini":mini ? @YES : @NO}];
        else if([op isEqual:@"saveMiniWidth"])[NSUserDefaults.standardUserDefaults setObject:windowSession[@"miniWidth"] forKey:preferenceKeys[@"width"]];
        else if([op isEqual:@"miniSurface"]){
            miniLayer.player=nil;miniLayer.hidden=YES;
            [surface removeFromSuperview];[mini.contentView addSubview:surface];
        }else if([op isEqual:@"miniLayer"]){
            miniLayer.player=screen.player;miniLayer.hidden=NO;
        }else if([op isEqual:@"miniCaptions"]){
            miniCaptions=[BTSubtitles new];[mini.contentView addSubview:miniCaptions];
        }else if([op isEqual:@"miniTitle"])mini.title=string(current[@"title"]);
        else if([op isEqual:@"sizeMini"]){miniAspect=0;[self sizeMini];}
        else if([op isEqual:@"player"])[self presentControls:@"player"];
        else if([op isEqual:@"cinema"])[self applyCinema:BTCinemaPresent];
        else if([op isEqual:@"policy"])[self enforcePolicy:nil];
        else if([op isEqual:@"inspector"])BTCloseVideoDetails(window);
        else if([op isEqual:@"invalidateRequests"])request=[plan[@"request"] integerValue];
        else if([op isEqual:@"closeAccount"] && BTActive.window==window)[BTActive advance:@{@"event":@"close"}];
        else if([op isEqual:@"stopClocks"]){
            [captionClock invalidate];captionClock=nil;
            [controlsClock invalidate];controlsClock=nil;
        }else if([op isEqual:@"unobserve"])[NSNotificationCenter.defaultCenter removeObserver:self];
        else if([op isEqual:@"unmonitor"]){
            if(inputMonitor)[NSEvent removeMonitor:inputMonitor];
            inputMonitor=nil;
        }else if([op isEqual:@"detach"]){
            movie.controller=nil;movie.pipRendering=NO;
            movie.pipSize=(CMVideoDimensions){0,0};
            source.player=nil;
        }else if([op isEqual:@"disconnect"]){
            floating.delegate=nil;floating=nil;
        }else if([op isEqual:@"captions"]){
            [subtitles prepare:nil];
        }else if([op isEqual:@"media"]){
            [self bindDecoder:playerStyle[@"stopBinding"] replacement:nil position:0 paused:NO];
        }else if([op isEqual:@"hideMini"]){
            miniLayer.player=nil;[mini orderOut:nil];
        }else if([op isEqual:@"backgroundOff"])background.state=NSControlStateValueOff;
        else if([op isEqual:@"resetEngine"])[self engine:BTResetEngine];
        else if([op isEqual:@"resetAudio"])[audioMenu reset];
        else if([op isEqual:@"releaseVideo"])current=nil;
        else if([op isEqual:@"releaseQueue"]){queue=nil;queuePlan=nil;}
    }
}
- (void)showBrowser { [self windowEvent:@"browser" channel:0]; }
- (void)stopVideo { [self windowEvent:@"stop" channel:0]; }
- (void)clearCaptionBridge {
    [captionBridge shutdown];
    captionBridge = nil;
    movie.caption = nil;
    bt_caption_detach(captionState,BTCaptionFields);
    [miniCaptions removeFromSuperview];
    miniCaptions = nil;
}
- (void)syncCaptions {
    NSData *timing = subtitles.timing;
    double t=0;
    switch(bt_caption_clock(captionState,BTCaptionFields,timing.length!=0,movie!=nil)){
        case BTNativeClock: t=CMTimeGetSeconds(screen.player.currentTime);break;
        case BTDirectClock: t=[movie value:"time-pos"];break;
        case BTClearClock: break;
        default: return;
    }
    double inset = bt_caption_inset(cinema,fullScreen.hidden,liveRunning,hudFaded);
    NSInteger action = bt_caption_frame(timing.bytes ?: &t,timing.length/sizeof(double),t,
        subtitles.selectionGeneration,pip,miniCaptions!=nil,subtitles.inset!=inset,captionState,BTCaptionFields);
    if (!captionState[BTRedrawCaption] && action==BTNoCaptionChange) return;
    NSUInteger index = captionState[BTCueIndex];
    NSString *line = index ? subtitles.cues[index-1] : @"";
    if (captionState[BTRedrawCaption]) {
        subtitles.line=line;subtitles.inset=inset;subtitles.needsDisplay=YES;
    }
    if (action==BTPanelCaption) {
        miniCaptions.line=line;miniCaptions.needsDisplay=YES;
    } else if (action==BTRasterCaption || action==BTClearCaption) {
        BTCueImage *cue = action==BTRasterCaption ? [[BTCueImage alloc] initWithText:line] : nil;
        movie.caption=cue;captionBridge.cue=cue;
    }
}
- (void)windowWillClose:(NSNotification *)n {
    if(n.object==mini)[self windowEvent:@"miniClosed" channel:0];
    else if(n.object==window)[self windowEvent:@"close" channel:0];
}
- (void)bringPlayerForward {
    [NSApp unhide:nil];
    [window deminiaturize:nil];
    [window makeKeyAndOrderFront:nil];
    [NSApp activate];
    [window makeFirstResponder:screen];
}
// Some macOS versions leave the sample host at the inline layer size.
// Only adjust the video inside our native PiP panel. Leave controls alone.
- (void)fitSystemVideo {
    for (NSWindow *panel in NSApp.windows) {
        if (![NSStringFromClass(panel.class) isEqual:@"PIPPanel"]) continue;
        CALayer *rootLayer = panel.contentView.layer;
        for (CALayer *wrapper in rootLayer.sublayers)
        for (CALayer *host in wrapper.sublayers)
        for (CALayer *video in host.sublayers) {
            if (![NSStringFromClass(video.class) isEqual:@"AVSampleBufferDisplayLayerVideoContainerLayer"]) continue;
            CGRect bounds = video.bounds;
            if (CGRectIsEmpty(bounds) || CGRectIsEmpty(rootLayer.bounds)) continue;
            CALayer *image = video.sublayers.firstObject;
            if (!image || CGRectIsEmpty(image.frame)) continue;
            // The decoded image can retain its own raster size across handoff.
            CGRect raster = image.frame;
            CGRect target = BTPanelFit(raster.size, rootLayer.bounds);
            CGRect actual = [image convertRect:image.bounds toLayer:rootLayer];
            CGRect local = [host convertRect:target fromLayer:rootLayer];
            double transform[3];
            if (!bt_panel_adjust(CGRectContainsRect(bounds,raster),actual.origin.x-target.origin.x,
                actual.origin.y-target.origin.y,actual.size.width-target.size.width,actual.size.height-target.size.height,
                raster.size.width,local.origin.x,local.origin.y,local.size.width,local.size.height,
                video.anchorPoint.x,video.anchorPoint.y,transform,3)) continue;
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            // Keep the sample above the stale inline backing view.
            video.zPosition = 1;
            video.sublayerTransform = CATransform3DIdentity;
            // The parent clips its children even when the transformed image fits.
            video.bounds = raster;
            video.affineTransform = CGAffineTransformMakeScale(transform[0],transform[0]);
            video.position = CGPointMake(transform[1],transform[2]);
            [CATransaction commit];
        }
    }
}
- (void)systemPanelResized:(NSNotification *)event {
    if([NSStringFromClass([event.object class]) isEqual:@"PIPPanel"])
        [self dispatchWindow:@"panelResized" facts:@{@"panel":@{
            @"active":@(floating.pictureInPictureActive),@"captioned":@((BOOL)(captionBridge!=nil))}}];
}
- (void)expandMini:(id)sender { [self dispatchWindow:@"expand" facts:@{@"source":@"mini"}]; }
- (BOOL)pictureEvent:(NSString *)event sender:(id)sender error:(NSError *)error {
    return [self dispatchWindow:event facts:@{@"source":sender==screen ? @"view" : @"panel",
        @"panel":@{@"active":@(floating.pictureInPictureActive),@"captioned":@((BOOL)(captionBridge!=nil))},
        @"ownerMatches":@((BOOL)(sender && (sender==screen || sender==floating))),@"failure":error.localizedDescription ?: @""}];
}
- (void)pictureInPictureControllerDidStartPictureInPicture:(AVPictureInPictureController *)controller {
    [self pictureEvent:@"panelStarted" sender:controller error:nil];
}
- (void)pictureInPictureController:(AVPictureInPictureController *)controller
    failedToStartPictureInPictureWithError:(NSError *)error {
    [self pictureEvent:@"panelFailed" sender:controller error:error];
}
- (void)pictureInPictureControllerDidStopPictureInPicture:(AVPictureInPictureController *)controller {
    [self pictureEvent:@"ended" sender:controller error:nil];
}
- (void)pictureInPictureController:(AVPictureInPictureController *)controller
    restoreUserInterfaceForPictureInPictureStopWithCompletionHandler:(void (^)(BOOL))completion {
    completion([self pictureEvent:@"restore" sender:controller error:nil]);
}
- (void)playerViewWillStartPictureInPicture:(AVPlayerView *)view {
    [self pictureEvent:@"request" sender:view error:nil];
}
- (void)playerViewDidStartPictureInPicture:(AVPlayerView *)view {
    [self pictureEvent:@"started" sender:view error:nil];
}
- (BOOL)playerViewShouldAutomaticallyDismissAtPictureInPictureStart:(AVPlayerView *)view {
    return [windowDefaults[@"dismissOnPictureStart"] boolValue];
}
- (void)playerView:(AVPlayerView *)view failedToStartPictureInPictureWithError:(NSError *)error {
    [self pictureEvent:@"failed" sender:view error:error];
}
- (void)playerViewDidStopPictureInPicture:(AVPlayerView *)view {
    [self pictureEvent:@"ended" sender:view error:nil];
}
- (void)playerView:(AVPlayerView *)view
    restoreUserInterfaceForPictureInPictureStopWithCompletionHandler:(void (^)(BOOL))completion {
    completion([self pictureEvent:@"restore" sender:view error:nil]);
}
- (void)back:(id)sender {
    [self dispatchWindow:sender==pipKey ? @"pip" : @"back" facts:@{
        @"live":@(liveRunning),@"loading":playerStatus[BTStatusLoading] ? @YES : @NO,
        @"system":@([NSUserDefaults.standardUserDefaults boolForKey:preferenceKeys[@"picture"]]),
        @"supported":@([AVPictureInPictureController isPictureInPictureSupported]),
        @"player":screen.player ? @YES : @NO,
        @"ready":screen.player.currentItem.status==AVPlayerItemStatusReadyToPlay ? @YES : @NO
    }];
}
- (void)attachPanel:(NSDictionary *)plan {
    id<BTSamplePlayback> samples=nil;
    for(NSString *op in plan[@"binding"]){
        if(BTRunHostMethod(self,@"panel",op))continue;
        if([op isEqual:@"movie"]){
            movie.pipRendering=YES;
            samples=movie;
        }else if([op isEqual:@"bridge"]){
            captionBridge=[[BTCaptionBridge alloc] initWithPlayer:screen.player];
            [player.layer insertSublayer:captionBridge.display atIndex:0];
            samples=captionBridge;
        }else if([op isEqual:@"samples"] && samples){
            AVPictureInPictureControllerContentSource *content=[[AVPictureInPictureControllerContentSource alloc]
                initWithSampleBufferDisplayLayer:samples.display playbackDelegate:samples];
            floating=[[AVPictureInPictureController alloc] initWithContentSource:content];
            [samples setController:floating];
        }else if([op isEqual:@"layer"]){
            CGSize size=screen.player.currentItem.presentationSize;
            source.videoGravity=BTVideoGravity();
            source.frame=BTSourceFit(size,BTBounds(playerStyle[@"source"]),NO,source.frame);
            source.player=screen.player;
            floating=[[AVPictureInPictureController alloc] initWithPlayerLayer:source];
        }else if([op isEqual:@"delegate"])floating.delegate=self;
        else if([op isEqual:@"observePanel"])[self dispatchWindow:@"wait" facts:@{
            @"source":@"panel",@"attached":@((BOOL)(floating!=nil)),
            @"panel":@{@"token":plan[@"state"][@"generation"]}}];
    }
}
- (void)probe:(AVPictureInPictureController *)controller token:(NSInteger)token {
    [self dispatchWindow:@"probe" facts:@{@"panel":@{
        @"token":@(token),@"matches":controller==floating ? @YES : @NO,
        @"active":@(controller.pictureInPictureActive),@"possible":@(controller.pictureInPicturePossible),
        @"decoded":movie.bufferWidth>0 ? @YES : @NO,@"captioned":captionBridge ? @YES : @NO,
        @"canvas":captionBridge.canvasWidth>0 ? @YES : @NO
    }}];
}
