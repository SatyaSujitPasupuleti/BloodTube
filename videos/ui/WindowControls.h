static NSControl *BTWindowControl(NSDictionary *spec, NSDictionary *behavior) {
    NSString *kind = spec[@"kind"];
    if ([kind isEqual:@"link"] || [kind isEqual:@"playback"]) {
        ClassicKey *key = [ClassicKey new];
        if ([kind isEqual:@"playback"]) key.command = spec;
        key.bordered = NO;
        key.title = spec[@"title"];
        NSString *shortcut = spec[@"shortcut"];
        if (shortcut.length) key.keyEquivalent = [shortcut isEqual:@"escape"] ? @"\033" : shortcut;
        if ([spec[@"commandKey"] boolValue]) key.keyEquivalentModifierMask = NSEventModifierFlagCommand;
        return key;
    } else if ([kind isEqual:@"search"]) {
        NSSearchField *field = [NSSearchField new];
        field.placeholderString = spec[@"label"];
        field.controlSize = [behavior[@"largeSearch"] boolValue] ? NSControlSizeLarge : NSControlSizeRegular;
        field.sendsWholeSearchString = [behavior[@"wholeSearch"] boolValue];
        return field;
    } else if ([kind isEqual:@"checkbox"]) {
        return [NSButton checkboxWithTitle:spec[@"title"] target:nil action:NULL];
    } else if ([kind isEqual:@"slider"]) {
        NSSlider *slider = [NSSlider new];
        slider.cell = [BTSeekCell new];
        slider.minValue = [behavior[@"seekMin"] doubleValue];
        slider.maxValue = [behavior[@"seekMax"] doubleValue];
        slider.continuous = [behavior[@"continuousSeek"] boolValue];
        return slider;
    } else if ([kind isEqual:@"audio"]) {
        return [[BTAudioMenu alloc] initWithFrame:NSZeroRect pullsDown:NO];
    } else if ([kind isEqual:@"quality"]) {
        BTQuality *menu = [[BTQuality alloc] initWithFrame:NSZeroRect pullsDown:NO];
        menu.symbol = spec[@"symbol"];
        return menu;
    } else if ([kind isEqual:@"label"] || [kind isEqual:@"clock"]) {
        CGFloat size = [spec[@"size"] doubleValue];
        NSTextField *text = label(size,[spec[@"weight"] intValue]);
        if ([kind isEqual:@"clock"]) {
            text.alignment = [behavior[@"centerClock"] boolValue] ? NSTextAlignmentCenter : NSTextAlignmentLeft;
            text.font = [NSFont monospacedDigitSystemFontOfSize:size weight:BTFontWeight([behavior[@"clockWeight"] intValue])];
        }
        if ([spec[@"color"] integerValue]) text.textColor = BTColor([spec[@"color"] doubleValue],1);
        return text;
    }
    return nil;
}

// Tab bars, form controls and row links all bind to Blood's ordered
// button descriptions. Frames can come from a measured tile or a sheet.
- (NSArray *)mountKeys:(NSArray *)specs in:(NSView *)parent video:(NSDictionary *)video
                values:(NSDictionary *)values frames:(const double *)frames {
    NSMutableArray *buttons=[NSMutableArray arrayWithCapacity:specs.count];
    for(NSDictionary *spec in specs){
        NSString *title=values[spec[@"captionKey"]] ?: spec[@"title"];
        NSRect frame=frames ? BTFrame(frames,[spec[@"slot"] unsignedIntegerValue]) : BTBounds(values[@"link"] ?: spec[@"frame"]);
        NSButton *button;
        if([spec[@"kind"] isEqual:@"checkbox"]){
            button=[NSButton checkboxWithTitle:title target:nil action:nil];
        }else if([spec[@"kind"] isEqual:@"push"]){
            button=[NSButton buttonWithTitle:title target:self action:BTSelector(spec[@"event"])];
            button.keyEquivalent=[spec[@"shortcut"] isEqual:@"escape"] ? @"\033" : @"\r";
            button.identifier=spec[@"event"];
            if([spec[@"action"] isEqual:@"commit"])topicDone=button;
        }else{
            ClassicKey *key;
            if(parent==tv){
                BTChannelKey *dial=[[BTChannelKey alloc] initWithFrame:frame];
                dial.position=buttons.count;
                [dial setAccessibilityLabel:spec[@"hint"]];
                key=dial;
            }else key=[[ClassicKey alloc] initWithFrame:frame];
            key.title=title;key.target=self;key.action=BTSelector(spec[@"event"] ?: spec[@"action"]);
            key.video=video;key.bordered=NO;key.symbol=spec[@"symbol"];
            key.styleRole=[spec[@"styleRole"] integerValue];
            key.tag=[spec[@"section"] ?: spec[@"tag"] integerValue];
            if([spec[@"toggle"] boolValue])[key setButtonType:NSButtonTypePushOnPushOff];
            if([spec[@"history"] boolValue])historyKey=key;
            button=key;
        }
        button.frame=frame;
        button.state=[values[spec[@"stateKey"]] ?: spec[@"selected"] boolValue];
        if([spec[@"hint"] length])button.toolTip=spec[@"hint"];
        [parent addSubview:button];
        [buttons addObject:button];
    }
    return buttons;
}

- (NSDictionary *)mountControls:(NSDictionary *)controls {
    NSMutableDictionary *views = [@{@"nav":nav, @"tabs":tabBar, @"browser":browse, @"player":player,
        @"surface":surface, @"receiver":tv, @"banner":stationID,
        @"topShade":topShade, @"bottomShade":bottomShade, @"media":screen, @"subtitleLayer":subtitles} mutableCopy];
    NSDictionary *host=browserModel[@"host"];
    for(NSString *key in host[@"rootStack"]) [root addSubview:views[key]];
    for(NSString *key in host[@"playerStack"]) [player addSubview:views[key]];
    for (NSDictionary *spec in controls[@"fields"]) {
        NSString *name = spec[@"action"];
        NSControl *control = BTWindowControl(spec,controls[@"behavior"]);
        NSAssert(control, @"Unknown control kind for %@",name);
        if ([spec[@"event"] length]) {
            control.target = [spec[@"recipient"] isEqual:@"subtitles"] ? (id)subtitles : self;
            control.action = BTSelector(spec[@"event"]);
        }
        control.frame = BTBounds(spec[@"frame"]);
        control.tag = [spec[@"tag"] integerValue];
        if ([spec[@"hint"] length]) control.toolTip = spec[@"hint"];
        if ([spec[@"label"] length]) [control setAccessibilityLabel:spec[@"label"]];
        NSView *parent = [spec[@"bar"] boolValue] ? nav : player;
        [parent addSubview:control];
        views[name] = control;
    }
    backKey = views[@"back"]; account = views[@"account"]; searchGo = views[@"submit"]; search = views[@"search"];
    transport = views[@"play"]; muteKey = views[@"mute"]; pipKey = views[@"picture"]; fullScreen = views[@"full"];
    elapsed = views[@"elapsed"]; timeline = views[@"timeline"]; browseKey = views[@"browse"];
    background = views[@"background"];
    detailsKey = views[@"details"]; save = views[@"save"]; audioMenu = views[@"audio"]; quality = views[@"quality"];
    playerAuthor = views[@"author"]; headline = views[@"headline"]; detail = views[@"detail"]; ccKey = views[@"captions"];
    return views;
}

- (void)presentControls:(NSString *)event {
    NSDictionary *change = browserModel[@"controls"][@"presentation"][event];
    NSAssert(change, @"Missing presentation for %@", event);
    [self applyControls:change];
}
- (void)applyControls:(NSDictionary *)change {
    for (NSString *name in change[@"hide"]) controlViews[name].hidden = YES;
    for (NSString *name in change[@"show"]) controlViews[name].hidden = NO;
    for (NSString *name in change[@"disable"]) [(NSControl *)controlViews[name] setEnabled:NO];
    for (NSString *name in change[@"enable"]) [(NSControl *)controlViews[name] setEnabled:YES];
}
