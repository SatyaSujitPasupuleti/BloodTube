- (void)testMiniResize {
    static NSInteger step;
    static const int widths[] = {320, 512, 720, 384};
    if (!mini.visible || !miniCaptions || ![self canPlay])
        exit(94);
    if (step) {
        NSRect bounds = mini.contentView.bounds;
        NSRect actual = movie ? movie.display.frame : miniLayer.videoRect;
        fprintf(stderr, "Resize %.0fx%.0f picture %s captions %s\n", NSWidth(bounds), NSHeight(bounds),
                NSStringFromRect(actual).UTF8String, NSStringFromRect(miniCaptions.frame).UTF8String);
        if (fabs(NSWidth(bounds) - widths[step - 1]) > 1 || NSIsEmptyRect(actual) ||
            !NSContainsRect(NSInsetRect(bounds, -1, -1), actual) ||
            fabs(NSWidth(actual) - NSWidth(bounds)) > 2 || fabs(NSHeight(actual) - NSHeight(bounds)) > 2 ||
            fabs(NSWidth(miniCaptions.frame) - NSWidth(actual)) > 1 || mini.onActiveSpace)
            exit(95);
    }
    if (step == 4) {
        [self expandMini:nil];
        if (player.hidden || mini.visible || pip || (movie && surface.superview != player))
            exit(96);
        exit(0);
    }
    CGFloat w = widths[step++];
    NSRect frame = [mini frameRectForContentRect:NSMakeRect(0, 0, w, w / miniAspect)];
    frame.origin = NSMakePoint(NSMinX(mini.screen.visibleFrame) + 20, NSMinY(mini.screen.visibleFrame) + 20);
    [mini setFrame:frame display:YES];
}
