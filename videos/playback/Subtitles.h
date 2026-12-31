// Both decoders expose a media clock. Keep cue timing independent of wall time.
@interface BTSubtitles:Canvas
@property(copy) NSArray *cues;
@property(copy) NSData *timing;
@property(copy) NSString *line;
@property(copy) NSDictionary<NSString *,NSNumber *> *tracks;
@property(copy) NSDictionary<NSNumber *,NSURL *> *urls;
@property(copy) NSArray *choices;
@property(copy) NSDictionary *selection;
@property(readonly) uint64_t selectionGeneration;
@property(strong) NSURLSessionDataTask *task;
@property(strong) NSButton *button;
@property CGFloat inset;
@end
@implementation BTSubtitles
- (NSView *)hitTest:(NSPoint)p {return nil;}
- (void)drawRect:(NSRect)dirty {
    if(!_line.length)return;
    double layout[BTCaptionPaintFields];
    NSDictionary *attrs=BTMeasureCaption(_line,NO,self.bounds.size,_inset,layout);
    BTDrawCaption(_line,attrs,layout);
}
- (uint64_t)selectionGeneration {return [_selection[@"generation"] unsignedLongLongValue];}
- (void)trackEvent:(NSString *)event key:(NSString *)key token:(NSNumber *)token sheet:(NSDictionary *)sheet {
    NSNumber *handle=key ? _tracks[key] : nil;
    NSURL *url=handle ? _urls[handle] : nil;
    NSArray *lines=sheet[@"lines"];
    NSDictionary *step=BTValues(bt_track_step,@{@"event":event,@"state":_selection ?: @{},@"key":key ?: @"",
        @"available":url ? @YES : @NO,@"token":token ?: @0,@"count":@(lines.count)},NO);
    if(!step)return;
    _selection=step[@"state"];
    __weak BTSubtitles *weak=self;
    NSNumber *generation=_selection[@"generation"];
    for(NSString *action in step[@"commands"]){
        if([action isEqual:@"save"])[NSUserDefaults.standardUserDefaults setObject:key forKey:preferenceKeys[@"captions"]];
        else if([action isEqual:@"remove"])[NSUserDefaults.standardUserDefaults removeObjectForKey:preferenceKeys[@"captions"]];
        else if([action isEqual:@"button"]){_button.state=[step[@"active"] boolValue];_button.needsDisplay=YES;}
        else if([action isEqual:@"cancel"]){[_task cancel];_task=nil;}
        else if([action isEqual:@"release"])_task=nil;
        else if([action isEqual:@"clear"]){_line=nil;_cues=nil;_timing=nil;self.needsDisplay=YES;}
        else if([action isEqual:@"install"]){
            _cues=lines;_timing=sheet[@"timing"];
        }else if([action isEqual:@"warn"]){
            _line=step[@"message"];_inset=[step[@"inset"] doubleValue];
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,[step[@"seconds"] integerValue]*NSEC_PER_SEC),dispatch_get_main_queue(),^{
                [weak trackEvent:@"timeout" key:nil token:generation sheet:nil];
            });
        }else if([action isEqual:@"fetch"]){
            _task=[NSURLSession.sharedSession dataTaskWithURL:url completionHandler:^(NSData *data,NSURLResponse *response,NSError *error){
                NSDictionary *parsed=error ? nil : BTModel(bt_captions,data,NO);
                NSArray *times=parsed[@"times"];
                NSMutableData *timing=[NSMutableData dataWithLength:times.count*sizeof(double)];
                double *cursor=timing.mutableBytes;
                for(NSNumber *value in times)*cursor++=value.doubleValue;
                NSDictionary *payload=@{@"lines":parsed[@"lines"] ?: @[],@"timing":timing};
                dispatch_async(dispatch_get_main_queue(),^{
                    [weak trackEvent:@"response" key:nil token:generation sheet:payload];
                });
            }];
            [_task resume];
        }
    }
}
- (void)selectTrack:(NSString *)key { [self trackEvent:@"restore" key:key token:nil sheet:nil]; }
- (void)prepare:(NSDictionary *)metadata preferred:(NSString *)preferred {
    NSMutableDictionary *urls=[NSMutableDictionary dictionary];
    NSDictionary *input=[metadata dictionaryWithValuesForKeys:BTSourceFields()[@"captions"]] ?: @{};
    NSMutableArray *choices=[NSMutableArray array];
    for(NSDictionary *candidate in BTValues(bt_caption_tracks,input,NO)){
        NSURL *url=BTMediaURL(candidate[@"url"],YES);
        if(!url)continue;
        NSDictionary *option=candidate[@"option"];
        urls[option[@"handle"]]=url;
        [choices addObject:option];
    }
    [choices sortUsingDescriptors:@[[NSSortDescriptor sortDescriptorWithKey:@"title" ascending:YES selector:@selector(localizedCaseInsensitiveCompare:)]]];
    _urls=urls;
    _choices=choices;
    NSDictionary *menu=[self menuForTrack:preferred];
    _tracks=menu[@"tracks"];
    _button.enabled=[menu[@"enabled"] boolValue];
    _button.toolTip=menu[@"hint"];
    [self selectTrack:menu[@"selected"]];
}
- (void)prepare:(NSDictionary *)metadata {
    [self prepare:metadata preferred:[NSUserDefaults.standardUserDefaults stringForKey:preferenceKeys[@"captions"]]];
}
- (NSDictionary *)menuForTrack:(NSString *)key {
    return BTValues(bt_caption_tracks,@{@"choices":_choices ?: @[],@"preferred":key ?: @""},YES);
}
- (void)choose:(NSMenuItem *)item {
    [self trackEvent:@"choose" key:item.representedObject token:nil sheet:nil];
}
- (void)showMenu:(NSButton *)sender {
    NSMenu *menu=[NSMenu new],*automatic=[NSMenu new];
    NSDictionary *plan=[self menuForTrack:_selection[@"key"]];
    for(NSDictionary *option in plan[@"items"]){
        NSMenu *list=[option[@"automatic"] boolValue]?automatic:menu;
        NSMenuItem *item=[list addItemWithTitle:option[@"title"] action:@selector(choose:) keyEquivalent:@""];
        item.target=self;
        item.representedObject=option[@"key"];
        item.state=[option[@"checked"] boolValue];
    }
    if([plan[@"group"] length])[menu addItemWithTitle:plan[@"group"] action:nil keyEquivalent:@""].submenu=automatic;
    [menu popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,0) inView:sender];
}
@end
