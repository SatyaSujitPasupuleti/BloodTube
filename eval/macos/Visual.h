// Render deterministic controls on the inactive evaluation Space. No live video pixels.
- (void)artFor:(GuideCell *)cell {
    if (![scenario isEqual:@"visual"]) [super artFor:cell];
}
- (void)updateGuideClock {
    if ([scenario isEqual:@"visual"]) guideClock.stringValue = @"10:15 AM";
    else [super updateGuideClock];
}
- (void)loadArt:(Tile *)tile {
    if (![scenario isEqual:@"visual"]) { [super loadArt:tile]; return; }
    tile.art = [NSImage imageWithSize:NSMakeSize(320,180) flipped:NO drawingHandler:^BOOL(NSRect r) {
        [GColor(0x245376) setFill]; NSRectFill(r);
        [GColor(0xcddae4) setFill]; NSRectFill(NSInsetRect(r,12,12));
        return YES;
    }];
}
- (void)snapshot:(NSString *)name {
    [root layoutSubtreeIfNeeded];
    [window displayIfNeeded];
    NSBitmapImageRep *rep = [root bitmapImageRepForCachingDisplayInRect:root.bounds];
    [root cacheDisplayInRect:root.bounds toBitmapImageRep:rep];
    NSString *path = [NSProcessInfo.processInfo.environment[@"BT_SNAPSHOTS"] stringByAppendingPathComponent:name];
    if (!rep || rep.pixelsWide < 900 || rep.pixelsHigh < 500 || !path) exit(94);
    NSData *png = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    if (![png writeToFile:[path stringByAppendingPathExtension:@"png"] atomically:YES]) exit(95);
    NSMutableData *pixels = [NSMutableData data];
    for (NSInteger y=0; y<rep.pixelsHigh; ++y)
        [pixels appendBytes:rep.bitmapData + y*rep.bytesPerRow length:rep.pixelsWide*rep.bitsPerPixel/8];
    if (![pixels writeToFile:[path stringByAppendingPathExtension:@"raw"] atomically:YES]) exit(96);
}
- (void)visualFixtures {
    [window makeFirstResponder:nil];
    NSArray *clips = @[
        @{@"id":@"abcdefghij1", @"title":@"A journey through the solar system", @"channel":@"Orbit", @"duration":@532, @"view_count":@42000},
        @{@"id":@"abcdefghij2", @"title":@"How the tides change", @"channel":@"Field Notes", @"duration":@199, @"view_count":@984},
        @{@"id":@"abcdefghij3", @"title":@"Night photography", @"channel":@"Aperture", @"duration":@878, @"view_count":@8450}
    ];
    library[@"Saved"] = clips;
    library[@"History"] = @[clips[2]];
    library[@"BoxSets"] = @[clips[0]];
    for (NSNumber *tab in @[@1,@2,@6]) {
        [self load:tab.integerValue];
        [self snapshot:(@{ @1: @"Favorites", @2: @"History", @6: @"Subscriptions" })[tab]];
    }
    groups = [@[clips, @[clips[1]]] mutableCopy];
    finished = [@[@YES,@YES] mutableCopy];
    shelves = @[@"Science", @"Travel"];
    section = 0;
    [self render];
    [self snapshot:@"Featured"];
    section = 3; termsLabel = search.stringValue = @"Science"; groups = [@[clips] mutableCopy];
    [self render];
    [self snapshot:@"Search"];
    section = 4; channelName = @"Orbit";
    [self render];
    [self snapshot:@"Channel"];
    section = 5;
    stations = [@[clips] mutableCopy];
    stationTopics = [@[@"Science"] mutableCopy];
    [self render];
    [self snapshot:@"Guide"];
    nav.hidden = browse.hidden = tabBar.hidden = YES;
    player.hidden = NO;
    headline.stringValue = clips[0][@"title"];
    detail.stringValue = @"1080p";
    elapsed.stringValue = @"1:20 / 8:52";
    timeline.maxValue = 532; timeline.doubleValue = 80;
    [self layoutWindow];
    [self snapshot:@"Player"];
    liveRunning = YES; tv.channel = @"Science"; tv.number = 1;
    [self layoutWindow];
    [self snapshot:@"Live"];
    exit(0);
}
