// Shared by AVPlayerView and the sample-buffer renderer. AppKit owns the Space.
- (void)applyDisplay:(enum BTDisplayEvent)event playing:(BOOL)playing pinned:(BOOL)pinned ended:(BOOL)ended inspecting:(BOOL)inspecting {
    double view[BTDisplayFields];
    bt_display(event,cinema,hudFaded,lastInput,CACurrentMediaTime(),(window.styleMask & NSWindowStyleMaskFullScreen)!=0,
               liveRunning,playing,pinned,fullScreen.hidden,started,player.hidden,ended,inspecting,view,BTDisplayFields);
    cinema=view[BTCinemaMode]; hudFaded=view[BTFaded]; lastInput=view[BTLastInput];
    if(view[BTTrackMouse])window.acceptsMouseMovedEvents=YES;
    if(view[BTCloseDetails])BTCloseVideoDetails(window);
    if(view[BTClearFocus])[window makeFirstResponder:nil];
    if(view[BTLayout]){
        player.bare=view[BTBareSurface]!=0;
        player.needsDisplay=YES;
    }
    if(view[BTChangeChrome]){
        for(NSView *control in chromeViews)control.hidden=view[BTHideChrome]!=0;
        for(NSView *shade in shadeViews)shade.hidden=view[BTHideShades]!=0;
    }
    if(view[BTFadeDuration]>0){
        CGFloat alpha=view[BTFadeAlpha];
        NSTimeInterval duration=view[BTFadeDuration];
        [NSAnimationContext runAnimationGroup:^(NSAnimationContext *context){
            context.duration=duration;
            for(NSView *control in self->tvHUD)control.animator.alphaValue=alpha;
        } completionHandler:nil];
    }
    if(view[BTLayout])[self layoutWindow];
}
- (void)applyCinema:(enum BTDisplayEvent)event {
    [self applyDisplay:event playing:NO pinned:NO ended:NO inspecting:NO];
}
- (void)revealControls { [self applyCinema:BTOverlayActivity]; }
- (void)updateOverlay {
    BOOL tracking=NO;
    for(NSControl *control in overlayPins)tracking |= control.cell.highlighted;
    BOOL playing=movie ? ![movie flag:"pause"] : screen.player.rate>0;
    [self applyDisplay:BTOverlayTick playing:playing pinned:tracking ended:[movie flag:"eof-reached"] inspecting:BTDetailsForWindow(window)!=nil];
}
- (void)windowDidEnterFullScreen:(NSNotification *)note {
    if(note.object==window)[self applyCinema:BTCinemaEntered];
}
- (void)windowDidExitFullScreen:(NSNotification *)note {
    if(note.object==window)[self applyCinema:BTCinemaDismiss];
}
- (void)expandWindow:(id)sender {
    switch(bt_expand_action(player.hidden,cinema,(window.styleMask & NSWindowStyleMaskFullScreen)!=0)){
        case 1: [self applyCinema:BTCinemaDismiss]; break;
        case 2: [window toggleFullScreen:nil]; break;
    }
}
- (BOOL)windowInput:(enum BTWindowGesture)kind value:(NSInteger)value column:(NSInteger)dx event:(NSEvent *)event {
    int64_t counts[MAX(1,stations.count)], result[BTInputFields] = {0};
    for (NSUInteger i=0;i<stations.count;i++) counts[i]=stations[i].count;
    NSEventModifierFlags mask=NSEventModifierFlagCommand|NSEventModifierFlagControl|NSEventModifierFlagOption;
    int64_t action=bt_window_input(kind,value,dx,guideSession,BTGuideFields,section,player.hidden,
        window.attachedSheet!=nil,hero!=nil,[window.firstResponder isKindOfClass:NSTextView.class],
        (event.modifierFlags & mask)!=0,liveRunning,cinema,event.isARepeat,transport.enabled,
        [event.charactersIgnoringModifiers.lowercaseString isEqual:windowDefaults[@"fullscreenKey"]],counts,stations.count,result,BTInputFields);
    if(result[BTInputReveal])[self revealControls];
    if(result[BTInputBlur])[window makeFirstResponder:nil];
    switch(action) {
        case BTGuideOpen: [self feature:nil]; break;
        case BTGuideMove: [self render]; break;
        case BTTuneChannel:
            for(NSButton *button in tv.subviews)
                if(button.action==@selector(stepChannel:) && button.tag==result[BTInputRow]) { [self stepChannel:button]; break; }
            break;
        case BTExpand: [self expandWindow:nil]; break;
        case BTToggle: [self togglePlayback:nil]; break;
        case BTConsume: break;
        default: return NO;
    }
    return YES;
}
- (NSEvent *)playerEvent:(NSEvent *)event {
    if(event.window!=window)return event;
    if(event.type==NSEventTypeKeyDown)
        return [self windowInput:BTKeyInput value:event.keyCode column:0 event:event] ? nil : event;
    NSPoint p=[player convertPoint:event.locationInWindow fromView:nil];
    BOOL down=event.type==NSEventTypeLeftMouseDown;
    BOOL bar=NO,visible=NO;
    for(NSView *shade in shadeViews)if(NSPointInRect(p,shade.frame)){bar=YES;visible |= !shade.hidden;}
    uint8_t plan[3];
    bt_pointer(cinema,liveRunning,fullScreen.hidden,hudFaded,
               NSPointInRect(p,screen.frame),bar,visible,down,down?event.clickCount:0,
               player.hidden,window.attachedSheet!=nil,plan,3);
    if(plan[0])[self revealControls];
    if(plan[1])[self expandWindow:nil];
    if(plan[2])return nil;
    return event;
}
- (void)installFullscreen {
    window.collectionBehavior|=NSWindowCollectionBehaviorFullScreenPrimary;
    window.acceptsMouseMovedEvents=YES;
    __weak Tube *weak=self;
    inputMonitor=[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskMouseMoved|NSEventMaskLeftMouseDown|NSEventMaskLeftMouseDragged|NSEventMaskKeyDown handler:^NSEvent *(NSEvent *ev){
        Tube *owner=weak;
        return owner?[owner playerEvent:ev]:ev;
    }];
}
