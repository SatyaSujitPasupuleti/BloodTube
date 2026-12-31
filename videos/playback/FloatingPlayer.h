// A resizable, nonactivating AppKit panel. Its title bar and controls never
// overlap the image. Video and captions share the same fitted content rect.
- (void)toggleSystemPiP:(NSMenuItem *)item {
    NSDictionary *plan=BTValues(bt_window_event,@{@"event":@"picturePreference",@"state":windowSession ?: @{},
        @"system":@((BOOL)(item.state==NSControlStateValueOn))},NO);
    if([plan[@"commands"] containsObject:@"savePicturePreference"]){
        item.state=[plan[@"useSystemPicture"] boolValue];
        [NSUserDefaults.standardUserDefaults setBool:item.state forKey:item.representedObject];
    }
}
- (void)createMini {
    mini=[[NSPanel alloc] initWithContentRect:BTBounds(playerStyle[@"initial"])
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskNonactivatingPanel
        backing:NSBackingStoreBuffered defer:NO];
    mini.releasedWhenClosed=NO;
    mini.level=NSFloatingWindowLevel;
    mini.hidesOnDeactivate=![playerStyle[@"floatingWhenInactive"] boolValue];
    mini.movableByWindowBackground=[playerStyle[@"dragByBackground"] boolValue];
    mini.backgroundColor=BTBackdrop([playerStyle[@"videoAlpha"] doubleValue]);
    mini.titlebarAppearsTransparent=window.titlebarAppearsTransparent;
    mini.appearance=window.appearance;
    mini.collectionBehavior=([playerStyle[@"floatingOverFullscreen"] boolValue] ? NSWindowCollectionBehaviorFullScreenAuxiliary : 0) |
        ([playerStyle[@"floatingAcrossSpaces"] boolValue] ? NSWindowCollectionBehaviorCanJoinAllSpaces : 0);
    mini.contentView.wantsLayer=YES;
    miniLayer=[AVPlayerLayer playerLayerWithPlayer:nil];
    miniLayer.videoGravity=BTVideoGravity();
    [mini.contentView.layer addSublayer:miniLayer];
    NSTitlebarAccessoryViewController *bar=[NSTitlebarAccessoryViewController new];
    bar.layoutAttribute=NSLayoutAttributeRight;
    bar.view=[[NSView alloc] initWithFrame:BTBounds(playerStyle[@"toolbar"])];
    NSMutableDictionary *buttons=[NSMutableDictionary dictionary];
    for(NSDictionary *key in playerStyle[@"floating"]){
        NSImage *icon=[NSImage imageWithSystemSymbolName:key[@"symbol"] accessibilityDescription:key[@"hint"]];
        NSButton *b=[NSButton buttonWithImage:icon target:self action:BTSelector(key[@"action"])];
        buttons[key[@"action"]]=b;
        b.frame=BTBounds(key[@"frame"]);b.bordered=NO;b.toolTip=key[@"hint"];[bar.view addSubview:b];
    }
    miniButtons=buttons;
    [mini addTitlebarAccessoryViewController:bar];
    mini.delegate=self;
}
- (void)layoutMini {
    NSRect bounds=mini.contentView.bounds;
    if(NSIsEmptyRect(bounds) || miniAspect<=0)return;
    double layout[5];
    bt_panel_fit(miniAspect,1,NSMinX(bounds),NSMinY(bounds),NSWidth(bounds),NSHeight(bounds),layout,5);
    NSRect fitted=BTFrame(layout,0);
    [CATransaction begin];[CATransaction setDisableActions:YES];
    miniLayer.frame=fitted;
    if(surface.superview==mini.contentView){surface.frame=fitted;[self fitVideoLayer];}
    miniCaptions.frame=fitted;miniCaptions.inset=layout[4];
    miniCaptions.needsDisplay=YES;
    [CATransaction commit];
}
- (void)sizeMini {
    CGSize picture=movie?CGSizeMake(movie.renderedWidth,movie.renderedHeight):screen.player.currentItem.presentationSize;
    NSRect visible=(mini.visible?mini.screen:window.screen).visibleFrame;
    if(NSIsEmptyRect(visible))visible=NSScreen.mainScreen.visibleFrame;
    CGFloat titleHeight=NSHeight(mini.frame)-NSHeight(mini.contentView.bounds);
    double sizes[5];
    if (!bt_mini_size(picture.width,picture.height,NSWidth(visible),NSHeight(visible),
                      titleHeight,miniAspect,mini.visible,NSWidth(mini.contentView.bounds),[windowSession[@"miniWidth"] doubleValue],sizes,5)) return;
    miniAspect=sizes[0];
    mini.contentMinSize=NSMakeSize(sizes[1],sizes[3]);
    mini.contentAspectRatio=NSMakeSize(miniAspect,1);
    NSRect frame=[mini frameRectForContentRect:NSMakeRect(0,0,sizes[2],sizes[4])];
    double origin[2];
    bt_mini_origin(NSMinX(visible),NSMinY(visible),NSWidth(visible),NSHeight(visible),NSWidth(frame),NSHeight(frame),
                   mini.visible,NSMinX(mini.frame),NSMinY(mini.frame),origin,2);
    frame.origin=NSMakePoint(origin[0],origin[1]);
    [mini setFrame:frame display:YES];[self layoutMini];
}
- (void)windowDidEndLiveResize:(NSNotification *)note {
    if(note.object==mini)[self dispatchWindow:@"miniResized" facts:@{@"width":@(NSWidth(mini.contentView.bounds))}];
}
- (void)syncMiniControls {
    BOOL paused=movie?[movie flag:"pause"]:!screen.player.rate;
    BOOL muted=movie?[movie flag:"mute"]:screen.player.muted;
    for(NSDictionary *face in playerStyle[@"faces"][bt_transport_index(paused,muted)])
        miniButtons[face[@"action"]].image=[NSImage imageWithSystemSymbolName:face[@"symbol"] accessibilityDescription:face[@"title"]];
}
- (void)presentMini {
    [mini orderFront:nil];
}
