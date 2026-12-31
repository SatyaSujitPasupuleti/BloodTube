// Transport, stream selection and playback lifecycle. Methods of Tube, included by Native.m.
- (void)move:(NSButton *)b {
    [self transportInput:@{@"event":@"move",@"delta":@(b.tag),@"live":@(liveRunning),
        @"backward":queuePlan[@"backward"] ?: @(-1),@"forward":queuePlan[@"forward"] ?: @(-1),
        @"count":@(queue.count)}];
}
- (void)closeMPV {
    NSUInteger slot=bt_decoder_slot(true,movie!=nil,surface.superview==player,mini.visible);
    [self bindDecoder:playerStyle[@"releaseBinding"][slot] replacement:nil position:0 paused:NO];
}
- (void)togglePlayback:(id)sender {
    AVPlayer *p = screen.player;
    BOOL playing = movie ? ![movie flag:"pause"] : p.rate != 0;
    BOOL ended = movie ? [movie flag:"eof-reached"] :
        CMTIME_IS_NUMERIC(p.currentItem.duration) && CMTimeCompare(p.currentTime, p.currentItem.duration) >= 0;
    [self transportInput:@{@"event":@"toggle",@"playing":@(playing),@"ended":@(ended),@"allowed":@([self canPlay])}];
}
- (void)toggleSound:(id)sender {
    BOOL muted=movie ? [movie flag:"mute"] : screen.player.muted;
    [self transportInput:@{@"event":@"mute",@"muted":@(muted)}];
}
- (void)transportInput:(NSDictionary *)facts {
    NSMutableDictionary *input=[facts mutableCopy];
    input[@"direct"]=@((BOOL)(movie!=nil));
    NSDictionary *plan=BTValues(bt_transport,input,NO);
    AVPlayer *adaptive=[plan[@"adaptive"] boolValue] ? screen.player : nil;
    BTMovie *direct=[plan[@"direct"] boolValue] ? movie : nil;
    NSNumber *slot=plan[@"slot"];
    for(NSString *op in plan[@"commands"]){
        if(BTRunHostMethod(self,@"transport",op))continue;
        if([op isEqual:@"beep"])NSBeep();
        else if([op isEqual:@"station"])[self tvEvent:@"play" values:@{@"slot":slot,@"count":@(liveDeck.count)}];
        else if([op isEqual:@"video"])[self play:queue[slot.unsignedIntegerValue]];
        else if([op isEqual:@"seek"]){
            [direct seekTimestamp:plan[@"timestamp"]];
            [adaptive seekToTime:CMTimeMakeWithSeconds([plan[@"target"] doubleValue],600)];
        }else if([op isEqual:@"rewind"]){ [direct seek:0]; [adaptive seekToTime:kCMTimeZero]; }else if([op isEqual:@"pause"]){ [direct pause:YES]; [adaptive pause]; }else if([op isEqual:@"resume"]){ [direct pause:NO]; [adaptive play]; }else if([op isEqual:@"sound"]){
            videoMuted=[plan[@"muted"] boolValue];
            [direct setFlag:"mute" on:videoMuted];
            adaptive.muted=videoMuted;
        }
    }
}
- (void)scrub:(id)sender {
    [self transportInput:@{@"event":@"seek",@"position":@(timeline.doubleValue)}];
}
- (void)showTransportPaused:(BOOL)paused muted:(BOOL)muted {
    for(NSDictionary *face in playerStyle[@"faces"][bt_transport_index(paused,muted)]){
        ClassicKey *key=(ClassicKey *)controlViews[face[@"action"]];
        key.alternateGlyph=[face[@"alternate"] boolValue];
        key.toolTip=key.title=face[@"title"];
    }
}
- (void)status:(enum BTPlayerPhase)phase height:(NSInteger)height message:(NSString *)message {
    uint8_t text[128];
    size_t n=bt_player_status(phase,height,playerStatus,BTStatusFields,text,sizeof text);
    if(n)detail.stringValue=message ?: [[NSString alloc] initWithBytes:text length:n encoding:NSUTF8StringEncoding];
}
- (void)updateDeck {
    AVPlayer *p = screen.player;
    if (!movie)
        [audioMenu syncSelection];
    BOOL ready = movie ? movie.frames > 0 : p.currentItem.status == AVPlayerItemStatusReadyToPlay;
    BOOL paused = movie ? [movie flag:"pause"] : !p.rate;
    BOOL muted = movie ? [movie flag:"mute"] : p.muted;
    double t = movie ? [movie value:"time-pos"] : CMTimeGetSeconds(p.currentTime);
    double duration = movie ? [movie value:"duration"] : CMTimeGetSeconds(p.currentItem.duration);
    double view[BTDeckFields];
    uint8_t text[64];
    size_t length = bt_deck_view(ready,paused,[movie flag:"eof-reached"],timeline.cell.highlighted,
        isfinite(duration)?duration:0,isfinite(t)?t:0,
        playerStatus[BTStatusHeight]!=0,BTInfoChannelID(string(current[@"channel_id"])),cinema,fullScreen.hidden,liveRunning,
        NSWidth(player.bounds),NSHeight(player.bounds),view,BTDeckFields,text,sizeof text);
    if (view[BTAuthorHidden] >= 0) playerAuthor.hidden = view[BTAuthorHidden] != 0;
    playerAuthor.enabled = view[BTAuthorEnabled] != 0;
    detail.frame = BTFrame(view+BTDetailFrame,0);
    transport.enabled = muteKey.enabled = pipKey.enabled = view[BTControlsReady]!=0;
    [self showTransportPaused:!view[BTPlaying] muted:muted];
    [self updateOverlay];
    timeline.enabled = view[BTSeekable] != 0;
    if (view[BTUpdateTimeline]) {
        timeline.maxValue = view[BTMaximum];
        timeline.doubleValue = view[BTPosition];
    }
    elapsed.stringValue = [[NSString alloc] initWithBytes:text length:length encoding:NSUTF8StringEncoding];
}
// Set the cap before AVPlayer can start selecting HLS renditions.
- (void)configureItem:(AVPlayerItem *)item {
    NSDictionary *level = quality.selectedItem.representedObject;
    item.preferredForwardBufferDuration = [level[@"bufferSeconds"] doubleValue];
    item.preferredMaximumResolution = CGSizeMake([level[@"width"] doubleValue],[level[@"height"] doubleValue]);
    item.preferredPeakBitRate = [level[@"peak"] doubleValue];
}
- (AVPlayerItem *)adaptiveItem {
    NSURL *url = BTMediaURL(candidates[(NSInteger)engineState[BTSourceIndex]],NO);
    AVPlayerItem *item = [AVPlayerItem playerItemWithURL:url];
    [self configureItem:item];
    return item;
}
- (void)bindDecoder:(NSArray *)bindings replacement:(BTMovie *)next position:(double)t paused:(BOOL)paused {
    for(NSString *op in bindings){
        if(BTRunHostMethod(self,@"decoder",op))continue;
        if([op isEqual:@"attach"]){
            screen.player=[AVPlayer playerWithPlayerItem:self.adaptiveItem];
            screen.player.muted=videoMuted;
        }else if([op isEqual:@"miniLayer"]){
            miniLayer.hidden=NO;miniLayer.player=screen.player;
        }else if([op isEqual:@"tracks"])[audioMenu loadItem:screen.player.currentItem];
        else if([op isEqual:@"shutdown"]){[movie shutdown];movie=nil;}
        else if([op isEqual:@"clearSource"])source.player=nil;
        else if([op isEqual:@"initialQuality"])[self engine:BTInitialQuality];
        else if([op isEqual:@"detach"]){[screen.player pause];screen.player=nil;}
        else if([op isEqual:@"install"])movie=next;
        else if([op isEqual:@"surface"])[surface.layer addSublayer:movie.display];
        else if([op isEqual:@"miniSurface"]){
            miniLayer.player=nil;miniLayer.hidden=YES;
            [surface removeFromSuperview];
            [mini.contentView addSubview:surface positioned:NSWindowBelow relativeTo:miniCaptions];
            [self layoutMini];
        }else if([op isEqual:@"transport"])[self showTransportPaused:paused muted:videoMuted];
        else if([op isEqual:@"commit"])[self engine:BTDirectOpened position:t paused:paused];
        else if([op isEqual:@"audio"])[audioMenu showDirect];
        else if([op isEqual:@"status"])[self status:BTDirectPhase height:0 message:nil];
        else [self presentControls:op];
    }
}
- (BOOL)openMPVAt:(double)t paused:(BOOL)paused {
    if (!availableMPV()) return NO;
    NSDictionary *plan = [audioMenu decoder:mediaPlan[@"tracks"] height:quality.selectedItem.tag position:t muted:videoMuted player:screen.player];
    if (!plan) return NO;
    BTMovie *next = [BTMovie new];
    if (![next start:plan]) {
        [next shutdown];
        return NO;
    }
    videoMuted=[plan[@"muted"] boolValue];
    [self bindDecoder:playerStyle[@"directBinding"][bt_decoder_slot(false,true,false,mini.visible)] replacement:next position:t paused:paused];
    return YES;
}
- (void)chooseAudio:(id)sender {
    [self engine:BTChangeAudio];
}
- (void)applyQuality:(id)sender {
    [self engine:BTChangeQuality];
}
- (void)bindQualityMenu {
    NSArray *levels = mediaPlan[@"levels"][(NSInteger)engineState[BTSourceIndex]];
    NSInteger limit = [NSUserDefaults.standardUserDefaults integerForKey:preferenceKeys[@"quality"]];
    [self bindQuality:BTValues(bt_quality,@{@"levels":levels, @"limit":@(limit)},NO)];
}
- (void)bindQuality:(NSDictionary *)binding {
    BTBindOptions(quality,binding[@"menu"],binding[@"levels"]);
}
- (void)engine:(enum BTEngineEvent)event {
    double t = movie ? [movie value:"time-pos"] : CMTimeGetSeconds(screen.player.currentTime);
    [self engine:event position:isfinite(t) ? t : 0 paused:movie ? [movie flag:"pause"] : !screen.player.rate];
}
- (void)engine:(enum BTEngineEvent)event position:(double)t paused:(BOOL)paused {
    AVPlayer *p = screen.player;
    AVPlayerItem *item = p.currentItem;
    CMTime position = p.currentTime;
    float rate = p.rate;
    BOOL seekable = item && isfinite(CMTimeGetSeconds(position)) && isfinite(CMTimeGetSeconds(item.duration));
    NSInteger height = movie ? movie.renderedHeight : item.presentationSize.height;
    BOOL allowed = [self canPlay];
    uint8_t commands[8];
    size_t count = bt_engine(event,movie!=nil,liveRunning,allowed,paused,[movie flag:"eof-reached"],
        item.status==AVPlayerItemStatusFailed,movie.frames>0,CACurrentMediaTime(),t,height,candidates.count,
        pip,seekable,quality.selectedItem.tag,engineState,BTEngineFields,commands,sizeof commands);
    started = engineState[BTStarted] != 0;
    if (engineState[BTSaveQuality])
        [NSUserDefaults.standardUserDefaults setInteger:quality.selectedItem.tag forKey:preferenceKeys[@"quality"]];
    for (size_t i=0; i<count; i++) {
        switch ((enum BTEngineCommand)commands[i]) {
            case BTPauseEngine: [movie pause:YES]; [p pause]; break;
            case BTSync: [movie syncClock]; break;
            case BTShowResolution: [self status:BTPlayingPhase height:height message:nil]; break;
            case BTTuned: [self presentControls:@"tuned"]; break;
            case BTFitInline: [self fitVideoLayer]; break;
            case BTRecord: [self dispatchBrowse:@"watched" sender:nil values:@{}]; break;
            case BTLoadSource: [self bindDecoder:playerStyle[@"sourceBinding"] replacement:nil position:t paused:paused]; break;
            case BTReleaseSources: metadata=mediaPlan=nil; candidates=nil; break;
            case BTDetach: screen.player = nil; break;
            case BTExhausted: [self status:BTExhaustedPhase height:0 message:nil]; break;
            case BTShowExhausted: [self presentControls:@"exhausted"]; break;
            case BTAdvance: [self advanceStation:NO]; break;
            case BTSkip: [self advanceStation:YES]; break;
            case BTInterrupt: [self status:BTInterruptedPhase height:0 message:nil]; break;
            case BTChooseAdaptiveAudio: [audioMenu chooseAV]; break;
            case BTStageAudio:
                if(![audioMenu stageDirect]){[self engine:BTDirectFailed];return;}
                break;
            case BTCommitAudio: [audioMenu commitDirect]; break;
            case BTRejectAudio: [audioMenu showDirect]; break;
            case BTBeep: NSBeep(); break;
            case BTResumeDirect: [movie pause:NO]; break;
            case BTOpenPaused:
            case BTOpenDirect: {
                if (![self openMPVAt:t paused:commands[i]==BTOpenPaused])
                    [self engine:BTDirectFailed];
                break;
            }
            case BTAttach: [self bindDecoder:playerStyle[@"adaptiveBinding"][bt_decoder_slot(false,false,false,mini.visible)] replacement:nil position:t paused:paused]; break;
            case BTPlayEngine: [screen.player play]; break;
            case BTShowPaused: [self status:BTPausedPhase height:0 message:nil]; break;
            case BTReplaceItem:
                item = [self adaptiveItem];
                [p replaceCurrentItemWithPlayerItem:item];
                break;
            case BTRestorePosition: [p seekToTime:position toleranceBefore:kCMTimeZero toleranceAfter:kCMTimeZero]; break;
            case BTApplyRate: p.rate = engineState[BTRestoreRate] ? rate : 0; break;
            case BTDiscoverAudio: [audioMenu loadItem:item]; break;
            case BTConfigureItem: [self configureItem:item]; break;
            case BTSelectAuto: [quality selectItemWithTag:0]; break;
            case BTCloseDirect: [self closeMPV]; [self layoutWindow]; break;
            case BTSeek: [screen.player seekToTime:CMTimeMakeWithSeconds(engineState[BTSwitchOffset],600)]; break;
        }
    }
}
- (void)tick {
    uint8_t update[BTRefreshFields];
    bt_refresh(player.hidden,[self.sectionPolicy[@"guide"] boolValue],mini.visible,floating.pictureInPictureActive,
               movie!=nil,captionBridge!=nil,screen.player!=nil,update,BTRefreshFields);
    if(update[BTRefreshPanel])[self fitSystemVideo];
    if(update[BTRefreshMini]){ [self sizeMini]; [self syncMiniControls]; }
    if(update[BTRefreshGuide])[self updateGuideClock];
    if(update[BTRefreshDeck])[self updateDeck];
    if(update[BTRefreshEngine])[self engine:BTPulse];
}
- (void)play:(NSDictionary *)v { [self play:v program:nil]; }
- (void)play:(NSDictionary *)v program:(NSDictionary *)program {
    NSDictionary *opening = BTValues(bt_open_video,@{
        @"state":windowSession ?: @{}, @"program":program ?: @{},
        @"id":string(v[@"id"]), @"previous":queuePlan[@"ids"] ?: @[], @"browser":BTQueueIDs(rows),
        @"station":BTQueueIDs(liveDeck), @"context":@{
            @"system_active":@(floating.pictureInPictureActive),
            @"has_controller":@((BOOL)(floating!=nil)), @"floating":@(mini.visible),
            @"browsing":@(player.hidden), @"has_queue":@((BOOL)(queue!=nil)),
            @"current_live":@(liveRunning),
            @"background":@((BOOL)(background.state==NSControlStateValueOn))
        }
    },NO);
    [self applyWindow:opening[@"window"] video:v queue:opening[@"queue"]];
}
- (void)bindVideo:(NSDictionary *)item plan:(NSDictionary *)plan commands:(NSArray *)commands error:(NSString *)error {
    for(NSString *op in commands){
        if(BTRunHostMethod(self,@"video",op))continue;
        if([op isEqual:@"detach"])screen.player=nil;
        else if([op isEqual:@"reset"]){current=item;[self engine:BTResetEngine];}
        else if([op isEqual:@"navigation"])[self applyControls:plan[@"navigation"]];
        else if([op isEqual:@"clearAuthor"]){playerAuthor.title=@"";playerAuthor.video=nil;}
        else if([op isEqual:@"title"])headline.stringValue=string(item[@"title"]);
        else if([op isEqual:@"tooltip"])headline.toolTip=headline.stringValue;
        else if([op isEqual:@"status"])[self status:BTLoadingPhase height:0 message:nil];
        else if([op isEqual:@"save"])save.title=[self favoriteTitle:item];
        else if([op isEqual:@"captions"])[subtitles prepare:metadata];
        else if([op isEqual:@"resetAudio"])[audioMenu reset];
        else if([op isEqual:@"resetQuality"])[self bindQuality:playerStyle[@"loadingQuality"]];
        else if([op isEqual:@"skip"])[self advanceStation:YES];
        else if([op isEqual:@"error"])[self status:BTErrorPhase height:0 message:error];
        else if([op isEqual:@"accept"])metadata=current=item;
        else if([op isEqual:@"author"]){
            playerAuthor.video=item;playerAuthor.title=string(item[@"channel"]);
            playerAuthor.enabled=[plan[@"authorEnabled"] boolValue];
        }else if([op isEqual:@"streams"])mediaPlan=BTMediaPlan(metadata,availableMPV());
        else if([op isEqual:@"audio"]){[audioMenu prepare:mediaPlan];candidates=mediaPlan[@"streams"];}
        else if([op isEqual:@"begin"])[self engine:BTBegin];
        else [self presentControls:op];
    }
}
- (void)resolveVideo:(NSDictionary *)plan token:(NSInteger)token {
    resolve(plan[@"extract"],NO,^(NSDictionary *result,NSString *error) {
        NSDictionary *item=result[@"video"];
        NSDictionary *binding=BTValues(bt_bind_media,@{
            @"token":@(token),@"generation":@(self.mediaGeneration),@"live":@(self->liveRunning),
            @"found":@((BOOL)(item!=nil)),@"creator":string(item[@"channel_id"])
        },NO);
        [self bindVideo:item plan:binding commands:binding[@"commands"] error:error];
    });
}
