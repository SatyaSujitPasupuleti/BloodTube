- (void)testFullscreenLayout {
    NSRect normal = screen.frame;
    [self windowDidEnterFullScreen:[NSNotification notificationWithName:NSWindowDidEnterFullScreenNotification
                                                                 object:window]];
    if (!cinema || !NSEqualRects(screen.frame, root.bounds) || !NSEqualRects(surface.frame, root.bounds))
        exit(53);
    if (movie && !NSEqualRects(movie.display.frame,
                               AVMakeRectWithAspectRatioInsideRect(
                                   CGSizeMake(movie.renderedWidth, movie.renderedHeight), surface.bounds)))
        exit(54);
    [window makeFirstResponder:fullScreen];
    lastInput = CACurrentMediaTime() - 4;
    [self updateOverlay];
    if (!fullScreen.hidden || !topShade.hidden || !bottomShade.hidden ||
        (movie ? surface.hidden : screen.hidden))
        exit(55);
    NSEvent *move = [NSEvent mouseEventWithType:NSEventTypeMouseMoved
                                       location:NSMakePoint(120, 120)
                                  modifierFlags:0
                                      timestamp:0
                                   windowNumber:window.windowNumber
                                        context:nil
                                    eventNumber:1
                                     clickCount:0
                                       pressure:0];
    [self playerEvent:move];
    NSPoint center = [transport convertPoint:NSMakePoint(NSMidX(transport.bounds), NSMidY(transport.bounds))
                                      toView:root.superview];
    if ([root hitTest:center] != transport)
        exit(58);
    [transport performClick:nil];
    if (movie ? ![movie flag:"pause"] : screen.player.rate != 0)
        exit(59);
    [transport performClick:nil];
    if (fullScreen.hidden || topShade.hidden || bottomShade.hidden)
        exit(56);
    [self windowDidExitFullScreen:[NSNotification notificationWithName:NSWindowDidExitFullScreenNotification
                                                                object:window]];
    if (cinema || !NSEqualRects(screen.frame, normal) || !NSEqualRects(surface.frame, normal) ||
        transport.hidden)
        exit(57);
    fprintf(stderr, "Fullscreen layout passed for %s\n", movie ? "libmpv" : "AVPlayer");
}

- (void)sendGuideKey:(unsigned short)code {
    NSEvent *event = [NSEvent keyEventWithType:NSEventTypeKeyDown
                                      location:NSZeroPoint
                                 modifierFlags:0
                                     timestamp:0
                                  windowNumber:window.windowNumber
                                       context:nil
                                    characters:@""
                   charactersIgnoringModifiers:@""
                                     isARepeat:NO
                                       keyCode:code];
    if ([self playerEvent:event] != nil) {
        NSLog(@"Guide key %hu window %ld vs %ld responder %@", code, event.windowNumber, window.windowNumber,
              window.firstResponder.class);
        exit(66);
    }
}
- (void)testGuideNavigation {
    if (stations.count < 3 || !hero)
        exit(60);
    NSInteger start = 0;
    while (start < stations.count && [stations[start] count] < 2)
        start++;
    if (start >= stations.count)
        exit(60);
    NSString *original = hero[@"id"];
    [self sendGuideKey:125];
    if (guideRow != 1 || [original isEqual:hero[@"id"]])
        exit(61);
    [self sendGuideKey:126];
    if (![original isEqual:hero[@"id"]])
        exit(62);
    [self stepGuide:start column:0];
    [self sendGuideKey:124];
    if (guideColumn != 1 || ![hero isEqual:stations[start][1]])
        exit(63);
    [self sendGuideKey:123];
    [self stepGuide:-start column:0];
    if (![original isEqual:hero[@"id"]])
        exit(63);
}
- (void)checkClicks {
    if (started) {
        fprintf(stderr, "Creator, Back, Favorites and direct playback passed\n");
        exit(0);
    }
    if (player.hidden) {
        if ([finished containsObject:@NO])
            return;
        if (!phase) {
            phase = YES;
            [page scrollPoint:NSMakePoint(0, 88)];
            search.stringValue = @"NASA";
            [self submit:nil];
            return;
        }
        if (section == 3) {
            if (!rows.count || !backKey.enabled)
                exit(91);
            [backKey performClick:nil];
            NSView *mix = [self featuredList];
            if (section != 0 || search.stringValue.length || !mix || browse.contentView.bounds.origin.y < 87)
                exit(92);
            [page scrollPoint:NSZeroPoint];
            [historyKey performClick:nil];
            if (section != 2)
                exit(93);
            [sections.firstObject performClick:nil];
            if (section || ![self featuredList])
                exit(94);
        }
        if (section == 4) {
            if (!rows.count || !backStack.count ||
                ![channelCover[@"channel_id"] isEqual:rows.firstObject[@"channel_id"]])
                exit(71);
            ClassicKey *subscription = nil;
            for (NSView *v in page.subviews)
                if ([v isKindOfClass:ClassicSection.class])
                    subscription = (id)v.subviews.firstObject;
            [subscription performClick:nil];
            if (![self followed:rows.firstObject])
                exit(95);
            [self channelBack:nil];
            if (section != 0)
                exit(72);
            ClassicRow *cover = [self featuredList].subviews.firstObject;
            NSPoint target = [cover convertPoint:NSMakePoint(NSMidX(cover.bounds), NSMidY(cover.bounds))
                                          toView:root.superview];
            if ([root hitTest:target] != cover)
                exit(79);
            [cover performClick:nil];
            if (player.hidden || ![current[@"id"] isEqual:cover.video[@"id"]])
                exit(73);
            return;
        }

        ClassicRow *cover = [self featuredList].subviews.firstObject;
        if (!cover || cover.subviews.count != 3)
            exit(74);
        for (NSButton *link in cover.subviews) {
            NSPoint p = [link convertPoint:NSMakePoint(NSMidX(link.bounds), NSMidY(link.bounds))
                                    toView:root.superview];
            if ([root hitTest:p] != link)
                exit(75);
        }
        [((NSButton *)[cover viewWithTag:2]) performClick:nil];
        if (![self saved:cover.video])
            exit(76);
        [sections[2] performClick:nil];
        if (section != 1 || rows.count != 1)
            exit(96);
        [backKey performClick:nil];
        cover = [self featuredList].subviews.firstObject;
        [((NSButton *)[cover viewWithTag:1]) performClick:nil];
        if (section != 4 || !player.hidden)
            exit(78);
        return;
    }
}
- (void)checkAudio:(double)t height:(NSInteger)h {
    AVPlayer *p = screen.player;
    if (t > 2) {
        static NSInteger step;
        static double nextCheck;
        if (t < nextCheck)
            return;
        if (!audioMenu.enabled || h != 1080) {
            if (t > 20)
                exit(81);
            return;
        }
        [audioMenu.menu update];
        AVMediaSelectionOption *playing =
            [p.currentItem.currentMediaSelection selectedMediaOptionInMediaSelectionGroup:audioMenu.group];
        fprintf(stderr, "1080p tracks=%ld active=%s label=%s\n", audioMenu.numberOfItems,
                playing.extendedLanguageTag.UTF8String, audioMenu.title.UTF8String);
        if (![audioMenu.selectedItem.representedObject isEqual:playing] ||
            ![audioMenu.title hasSuffix:playing.displayName])
            exit(85);
        NSArray *steps = @[ @"es", @"ar", @"en" ];
        if (step && ![playing.extendedLanguageTag hasPrefix:steps[step - 1]])
            exit(84);
        if (step == steps.count) {
            fprintf(stderr, "Audio round trip passed\n");
            exit(0);
        }
        NSString *tag = steps[step];
        for (NSMenuItem *entry in audioMenu.itemArray) {
            AVMediaSelectionOption *option = entry.representedObject;
            if (![option.extendedLanguageTag isEqual:tag])
                continue;
            if (!entry.enabled)
                exit(86);
            [audioMenu.menu performActionForItemAtIndex:[audioMenu.menu indexOfItem:entry]];
            if (![audioMenu.preference isEqual:tag])
                exit(87);
            NSDictionary *fixture = [audioMenu tracks:@{@"audio" : @"default"}];
            if (![fixture[@"audio"] isEqual:audioMenu.direct[tag][@"url"]])
                exit(82);
            step++;
            nextCheck = t + 2;
            return;
        }
        exit(83);
    }
}
