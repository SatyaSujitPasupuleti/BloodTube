// Player layout and window resizing. Methods of Tube, included by Native.m.
- (void)fitVideoLayer {
    CGRect bounds=surface.bounds;
    double fitted[4];
    if(!bt_inline_fit(movie && movie.display.superlayer==surface.layer,movie.controller!=nil,
        movie.renderedWidth,movie.renderedHeight,bounds.origin.x,bounds.origin.y,
        bounds.size.width,bounds.size.height,fitted,4))return;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    movie.display.videoGravity = BTVideoGravity();
    movie.display.frame = BTFrame(fitted,0);
    [CATransaction commit];
}
- (void)bindControls:(NSDictionary *)bindings views:(NSDictionary *)views {
    NSArray *(^group)(NSString *) = ^NSArray *(NSString *name) {
        NSArray *list = [views objectsForKeys:bindings[name] notFoundMarker:NSNull.null];
        NSCAssert(![list containsObject:NSNull.null], @"Unbound control in %@",name);
        return list;
    };
    windowViews = [[group(@"window") arrayByAddingObjectsFromArray:tv.subviews] arrayByAddingObjectsFromArray:sections];
    deckViews = group(@"deck");
    chromeViews = group(@"overlay");
    overlayPins = group(@"pinOverlay");
    shadeViews = group(@"shades");
    for (NSView *shade in shadeViews) {
        shade.wantsLayer = YES;
        shade.layer.backgroundColor = BTBackdrop([playerStyle[@"shadeAlpha"] doubleValue]).CGColor;
    }
    tvHUD = group(@"fade");
    compactKeys = group(@"compact");
}
- (void)layoutWindow {
    CGFloat w = NSWidth(root.bounds), h = NSHeight(root.bounds);
    NSDictionary *controls = browserModel[@"controls"];
    BTVideoInspector *panel=BTDetailsForWindow(window);
    double layout[4*(windowViews.count+1)], frames[4*deckViews.count];
    uint64_t placement[BTPlacementCount];
    if(!bt_window_layout(w,h,sections.count,liveRunning,cinema,playerAuthor.title.length>0,
        panel!=nil,player.hidden,layout,4*(windowViews.count+1),frames,4*deckViews.count,placement,BTPlacementCount))return;
    NSDictionary *style = controls[@"surfaces"][placement[BTWindowStyle]];
    BOOL inlineTV = [style[@"receiver"] boolValue];
    fullScreen.alternateGlyph = [style[@"immersive"] boolValue];
    fullScreen.title = style[@"full"];
    if(panel)panel.frame=BTFrame(layout,placement[BTInspectorSlot]);
    for(NSUInteger i=0;i<windowViews.count;i++)windowViews[i].frame=BTFrame(layout,i);
    NSRect media=BTFrame(layout,placement[BTMediaSlot]);
    subtitles.frame=stationID.frame=media;
    if(surface.superview==player)surface.frame=media;
    tv.frame = player.bounds;
    [self fitVideoLayer];
    for (NSUInteger i=0;i<deckViews.count;i++) deckViews[i].frame = BTFrame(frames,i);
    search.placeholderString = controls[@"searchHint"];
    detailsKey.title = controls[@"detailTitles"][placement[BTDetailsTitle]];
    [self applyControls:style[@"layout"][placement[BTVisibilitySlot]]];
    quality.receiver = inlineTV;
    quality.needsDisplay = YES;
    headline.textColor = BTColor([style[@"title"] doubleValue],1);
    detail.textColor = BTColor([style[@"subtitle"] doubleValue],1);
    playerAuthor.tag = [style[@"author"] integerValue];
    for (NSString *name in style[@"navigationAppearance"]) controlViews[name].appearance = nav.appearance;
    for (NSString *name in style[@"systemAppearance"]) controlViews[name].appearance = window.appearance;
    for (ClassicKey *key in compactKeys) {
        key.compact = inlineTV;
        key.needsDisplay = YES;
    }
    elapsed.textColor = BTColor([style[@"clock"] doubleValue],1);
    elapsed.font = [NSFont monospacedDigitSystemFontOfSize:[style[@"digits"] doubleValue] weight:BTFontWeight([controls[@"behavior"][@"clockWeight"] intValue])];
    bottomShade.layer.cornerRadius = [style[@"corner"] doubleValue];
    bottomShade.layer.borderWidth = [style[@"border"] doubleValue];
    bottomShade.layer.borderColor = BTColor([style[@"borderColor"] doubleValue],[style[@"borderAlpha"] doubleValue]).CGColor;
    if (placement[BTRedrawBrowser]) [self render];
}
- (void)windowDidResize:(NSNotification *)n {
    if (n.object == mini)
        [self layoutMini];
    else if (n.object == window && page)
        [self layoutWindow];
}
