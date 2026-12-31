#import <Foundation/Foundation.h>
// Compiled with the production adapter in the disposable Blood package.

static void check(int w,int h){
    int sizes[][2]={{320,180},{512,288},{380,270},{300,300},{600,200},{225,400}};
    for(int i=0;i<6;i++){
        CGRect panel=CGRectMake(0,0,sizes[i][0],sizes[i][1]);
        CGRect fit=BTPanelFit(CGSizeMake(w,h),panel);
        assert(fabs(CGRectGetMidX(fit)-CGRectGetMidX(panel))<.001);
        assert(fabs(CGRectGetMidY(fit)-CGRectGetMidY(panel))<.001);
        assert(fabs(fit.size.width*h-fit.size.height*w)<.001);
        assert(fit.origin.x>=-.001 && fit.origin.y>=-.001);
        assert(fabs(fit.origin.x)<.001 || fabs(fit.origin.y)<.001);
    }
    size_t srcPitch=w+11,pitch=w+16;
    uint32_t *src=calloc(h*srcPitch,4),*dst=calloc(h*pitch,4);
    // The four edges have distinct markers. Padding bytes in the source
    // must not become part of the image, even on non-aligned widths.
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)
        src[y*srcPitch+x]=y==0?0xffff0000:y==h-1?0xff00ff00:x==0?0xff0000ff:x==w-1?0xffffff00:0xff777777;
    BTCopyFrame((uint8_t *)dst,4*pitch,(uint8_t *)src,4*srcPitch,w,h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)assert(dst[y*pitch+x]==src[y*srcPitch+x]);
    printf("%dx%d all edges intact, no added borders\n",w,h);
    free(src);free(dst);
}
static void checkPlayerBridge(void) {
    int64_t cursor[BTGuideFields]={0,1,2};
    int64_t sizes[]={3,1}, input[BTInputFields]={0};
    assert(bt_window_input(BTKeyInput,125,0,cursor,BTGuideFields,5,true,false,true,false,false,
        false,false,false,true,false,sizes,2,input,BTInputFields)==BTGuideMove);
    assert(input[BTInputRow]==1 && input[BTInputColumn]==0 && !input[BTInputReveal]);
    assert(bt_window_input(BTKeyInput,125,0,cursor,BTGuideFields,5,false,false,true,false,false,
        true,true,false,true,false,sizes,2,input,BTInputFields)==BTTuneChannel);
    assert(input[BTInputRow]==-1 && input[BTInputReveal]);
    assert(cursor[BTGuideRow]==1 && cursor[BTGuideColumn]==0);
    double metrics[8], frames[176];
    bt_guide_surface(1400,1100,cursor,BTGuideFields,metrics,8,frames,176);
    assert(cursor[BTGuideCapacity]==6 && cursor[BTGuideRow]==1);
    bt_guide_reset(cursor,BTGuideFields);
    assert(!cursor[BTGuideRow] && !cursor[BTGuideColumn] && !cursor[BTGuideCapacity]);
    double display[BTDisplayFields]={0};
    bt_display(BTCinemaEntered,false,true,1,8,true,true,false,false,false,true,false,false,false,display,BTDisplayFields);
    assert(display[BTCinemaMode] && !display[BTFaded] && display[BTLastInput]==8 && display[BTLayout]);
    assert(display[BTTrackMouse]);
    uint8_t pointerPlan[3];
    for(int mode=0;mode<3;mode++){
        bt_pointer(true,false,false,false,true,false,false,true,2,mode==1,mode==2,pointerPlan,3);
        for(int index=0;index<3;index++) assert(pointerPlan[index]==(mode==0));
    }
    bt_display(BTOverlayTick,true,false,8,11,true,false,true,false,false,true,false,false,false,display,BTDisplayFields);
    assert(display[BTHideChrome] && display[BTHideShades] && !display[BTLayout]);
    double replacement[BTEngineFields]={0};
    uint8_t changes[8]={0};
    assert(bt_engine(BTChangeQuality,false,false,true,false,false,false,false,1,3,720,1,
        false,true,1080,replacement,BTEngineFields,changes,sizeof changes)==4);
    assert(changes[1]==BTRestorePosition && changes[2]==BTApplyRate && changes[3]==BTDiscoverAudio);
    assert(changes[0]==BTReplaceItem && replacement[BTSaveQuality] && replacement[BTRestoreRate]);
    bt_engine(BTInitialQuality,false,false,true,false,false,false,false,2,3,720,1,
        false,true,1080,replacement,BTEngineFields,changes,sizeof changes);
    assert(!replacement[BTSaveQuality] && !replacement[BTRestoreRate]);
    NSDictionary *seek=BTValues(bt_transport,@{@"event":@"seek",@"position":@254.5,@"offset":@(-10)},NO);
    assert([seek[@"timestamp"] isEqual:@"244.500"] && [seek[@"target"] doubleValue]==244.5);
    assert([seek[@"commands"] isEqual:@[@"seek"]]);
    NSDictionary *replay=BTValues(bt_transport,@{@"event":@"toggle",@"ended":@YES,@"allowed":@YES},NO);
    assert([[replay[@"commands"] componentsJoinedByString:@","] isEqual:@"rewind,resume,refresh"]);
    assert(bt_transport_index(false,false)==0 && bt_transport_index(true,false)==1);
    assert(bt_transport_index(false,true)==2 && bt_transport_index(true,true)==3);
    NSDictionary *hidden=BTValues(bt_window_event,@{@"event":@"visibility",@"visibilityCode":@2},NO);
    assert([hidden[@"state"][@"visibilityMask"] integerValue]==2);
    NSDictionary *staleRestore=BTValues(bt_window_event,@{@"event":@"restore",@"ownerMatches":@NO,
        @"state":hidden[@"state"]},NO);
    assert(staleRestore && ![staleRestore[@"restored"] boolValue] && ![staleRestore[@"commands"] count]);
    NSDictionary *wait=BTValues(bt_window_event,@{@"event":@"wait"},NO);
    NSDictionary *probe=BTValues(bt_window_event,@{@"event":@"probe",@"state":wait[@"state"],
        @"panel":@{@"matches":@YES,@"possible":@YES,@"captioned":@YES,@"canvas":@NO}},NO);
    assert([probe[@"delayMS"] integerValue]==80 && [probe[@"state"][@"remaining"] integerValue]==29);
    NSDictionary *armed=BTValues(bt_window_event,@{@"event":@"probe",@"state":probe[@"state"],
        @"panel":@{@"matches":@YES,@"possible":@YES,@"captioned":@YES,@"canvas":@YES}},NO);
    assert([armed[@"delayMS"] integerValue]==2000 && [armed[@"state"][@"watchdog"] boolValue]);
    double deck[BTDeckFields];
    uint8_t clockText[64];
    assert(bt_deck_view(true,false,true,true,80,80,true,true,false,false,false,960,550,
                        deck,BTDeckFields,clockText,sizeof clockText)>0);
    assert(deck[BTControlsReady] && !deck[BTPlaying] && !deck[BTUpdateTimeline]);
    assert(NSEqualRects(BTFrame(deck+BTDetailFrame,0),NSMakeRect(20,513,76,22)));
    int64_t status[BTStatusFields]={0};
    uint8_t label[128];
    assert(bt_player_status(BTLoadingPhase,0,status,BTStatusFields,label,sizeof label)>0 && status[BTStatusLoading]);
    assert(bt_player_status(BTPlayingPhase,1080,status,BTStatusFields,label,sizeof label)==5);
    assert(!memcmp(label,"1080p",5) && !status[BTStatusLoading] && status[BTStatusHeight]==1080);
    assert(!bt_player_status(BTPlayingPhase,1080,status,BTStatusFields,label,sizeof label));
    assert(bt_player_status(BTErrorPhase,0,status,BTStatusFields,label,sizeof label)>0 && !status[BTStatusHeight]);
    double panel[5];
    bt_panel_fit(16,9,0,0,320,240,panel,5);
    assert(fabs(panel[4]-12.6)<.001);
    bt_panel_fit(16,9,0,0,160,120,panel,5);
    assert(panel[4]==12);
    double state[BTEngineFields]={0};
    uint8_t steps[8]={0};
    size_t n=bt_engine(BTBegin,false,false,true,false,false,false,false,
                       1,0,0,2,false,false,0,state,BTEngineFields,steps,sizeof steps);
    assert(n==1 && steps[0]==BTLoadSource && state[BTSourceIndex]==0);
    n=bt_engine(BTDirectOpened,true,false,true,true,false,false,false,
                2,73.5,0,2,false,false,2160,state,BTEngineFields,steps,sizeof steps);
    assert(n==0 && state[BTSwitchOffset]==73.5 && state[BTSwitchPaused]);
    n=bt_engine(BTPulse,true,false,true,true,false,false,false,
                20,0,0,2,false,false,2160,state,BTEngineFields,steps,sizeof steps);
    assert(n==5 && steps[0]==BTSync && steps[1]==BTSelectAuto && steps[2]==BTCloseDirect);
    assert(steps[3]==BTAttach && steps[4]==BTSeek && !state[BTStarted]);
    assert(bt_decoder_clock(false,false,false,0.16)==(BTClockRunning|BTClockAlign));
    assert(bt_decoder_clock(false,true,false,-0.15)==0);
    n=bt_engine(BTChangeAudio,true,false,true,true,false,false,true,
                21,73.5,2160,2,false,false,2160,state,BTEngineFields,steps,sizeof steps);
    assert(n==2 && steps[0]==BTStageAudio && steps[1]==BTOpenPaused);
    n=bt_engine(BTDirectFailed,true,false,true,true,false,false,true,
                21,73.5,2160,2,false,false,2160,state,BTEngineFields,steps,sizeof steps);
    assert(n==2 && steps[0]==BTRejectAudio && steps[1]==BTBeep && state[BTOpenIntent]==0);
    n=bt_engine(BTChangeAudio,true,false,true,false,false,false,true,
                22,73.5,2160,2,false,false,2160,state,BTEngineFields,steps,sizeof steps);
    assert(n==2 && steps[1]==BTOpenDirect);
    n=bt_engine(BTDirectOpened,true,false,true,false,false,false,false,
                22,73.5,0,2,false,false,2160,state,BTEngineFields,steps,sizeof steps);
    assert(n==2 && steps[0]==BTCommitAudio && steps[1]==BTResumeDirect);
    n=bt_engine(BTResetEngine,true,false,true,false,false,false,true,
                23,73.5,2160,2,false,false,2160,state,BTEngineFields,steps,sizeof steps);
    assert(n==1 && steps[0]==BTReleaseSources && state[BTSourceIndex]==-1);
    for(int i=1;i<BTEngineFields;i++)assert(state[i]==0);
    assert(!bt_engine(BTDirectOpened,true,false,true,false,false,false,true,
                      24,73.5,2160,2,false,false,2160,state,BTEngineFields,steps,sizeof steps));
    NSDictionary *panelPlan=BTValues(bt_window_event,@{@"state":@{},@"event":@"pip",
        @"system":@YES,@"supported":@YES,@"direct":@YES},NO);
    assert([[panelPlan[@"commands"] lastObject] isEqual:@"moviePanel"]);
    NSDictionary *opening=BTValues(bt_open_video,@{
        @"id":@"00000000001",@"previous":@[],@"browser":@[],@"station":@[],@"state":panelPlan[@"state"],
        @"context":@{@"system_active":@YES,@"has_controller":@YES,@"floating":@NO,@"browsing":@YES,
                     @"has_queue":@NO,@"current_live":@NO,@"next_live":@NO,@"background":@NO}
    },NO);
    NSDictionary *pendingPlan=opening[@"window"];
    assert([[pendingPlan[@"commands"] componentsJoinedByString:@","] isEqual:@"inspector,opening,retain,stopPicture"]);
    NSDictionary *stopped=BTValues(bt_window_event,@{@"state":@{},@"event":@"stop"},NO);
    assert([[stopped[@"commands"] componentsJoinedByString:@","] hasSuffix:@"backgroundOff,resetEngine,resetAudio,releaseVideo,releaseQueue"]);
    assert([[pendingPlan[@"commands"] lastObject] isEqual:@"stopPicture"]);
    NSDictionary *closedPlan=BTValues(bt_window_event,@{@"event":@"ended",@"state":pendingPlan[@"state"],@"browsing":@YES},NO);
    assert([[closedPlan[@"commands"] lastObject] isEqual:@"play"]);
    NSDictionary *tune=BTValues(bt_window_event,@{@"event":@"channel",@"channel":@0,@"section":@7,
        @"state":pendingPlan[@"state"],@"browsing":@YES},NO);
    assert([[tune[@"commands"] lastObject] isEqual:@"stopPicture"]);
    NSDictionary *finish=BTValues(bt_window_event,@{@"event":@"ended",@"state":tune[@"state"],@"section":@7,@"browsing":@YES},NO);
    assert([[finish[@"commands"] lastObject] isEqual:@"tune"] && [finish[@"channel"] isEqual:@0]);
    NSDictionary *again=BTValues(bt_window_event,@{@"event":@"ended",@"state":finish[@"state"],@"section":@7,@"browsing":@YES},NO);
    assert(again && ![again[@"commands"] count]);
    double times[]={1,3}, paint[13];
    uint64_t cueState[BTCaptionFields]={0};
    assert(bt_caption_frame(times,2,1.5,1,true,false,false,cueState,BTCaptionFields)==BTRasterCaption);
    assert(bt_caption_frame(times,2,1.5,1,true,false,false,cueState,BTCaptionFields)==BTNoCaptionChange);
    bt_caption_detach(cueState,BTCaptionFields);
    assert(bt_caption_clock(cueState,BTCaptionFields,true,false)==BTNativeClock);
    assert(bt_caption_frame(times,2,1.5,1,true,false,false,cueState,BTCaptionFields)==BTRasterCaption);
    assert(bt_caption_clock(cueState,BTCaptionFields,false,true)==BTClearClock);
    assert(bt_caption_frame(times,0,1.5,2,true,false,false,cueState,BTCaptionFields)==BTClearCaption);
    bt_caption_layout(true,0,0,0,100.5,42.1,paint,13);
    assert(paint[9]==139 && paint[10]==65 && paint[4]==43);
    bt_caption_layout(false,800,600,70,100.5,42.1,paint,13);
    assert(paint[9]==124 && paint[10]==51 && paint[8]==483);
    NSDictionary *observation=@{@"token":@1,@"matches":@YES,@"possible":@YES};
    NSDictionary *waiting=@{@"starting":@YES,@"floating":@YES};
    NSDictionary *retry=BTValues(bt_window_event,@{@"event":@"probe",@"direct":@YES,@"panel":observation,
        @"state":@{@"generation":@1,@"remaining":@10,@"picture":waiting}},NO);
    assert([[retry[@"commands"] lastObject] isEqual:@"schedule"]);
    assert([retry[@"delayMS"] isEqual:@80] && [retry[@"state"][@"remaining"] isEqual:@9]);
    NSDictionary *stale=BTValues(bt_window_event,@{@"event":@"probe",@"direct":@YES,@"panel":observation,
        @"state":@{@"generation":@2,@"remaining":@10,@"picture":waiting,@"watchdog":@YES}},NO);
    assert(stale && ![stale[@"commands"] count]);
    NSDictionary *late=BTValues(bt_track_step,@{@"event":@"response",@"token":@2,@"count":@14,
        @"state":@{@"generation":@3,@"pending":@YES}},NO);
    assert([late[@"action"] isEqual:@"ignore"] && ![late[@"commands"] count]);
}
static void checkFramePool(void) {
    BTFramePool frames={0};
    assert(BTPrepareFrames(&frames,320,180,YES));
    CVPixelBufferPoolRef first=frames.pool;
    CVPixelBufferRef image=NULL;
    // Exercise sample lifetime without requiring an IOSurface server. The
    // live playback scenarios allocate actual IOSurface-backed pool images.
    assert(CVPixelBufferCreate(NULL,320,180,kCVPixelFormatType_32BGRA,NULL,&image)==kCVReturnSuccess);
    CMTime pts=CMTimeMake(7,30);
    CMSampleBufferRef sample=BTCreateSample(&frames,image,pts);
    assert(sample && CMTimeCompare(CMSampleBufferGetPresentationTimeStamp(sample),pts)==0);
    CVPixelBufferRelease(image);
    assert(BTPrepareFrames(&frames,320,180,YES) && frames.pool==first);
    assert(!BTPrepareFrames(&frames,8000,180,YES) && frames.pool==first);
    assert(BTPrepareFrames(&frames,180,320,NO) && !frames.format);
    assert(frames.width==180 && frames.height==320);
    BTReleaseFrames(&frames);
    assert(!frames.pool && !frames.width && !frames.height);
    assert(CVPixelBufferGetWidth(CMSampleBufferGetImageBuffer(sample))==320);
    CFRelease(sample);
}

// Exercise the actual AVKit delegate entry points with inert engine handles.
@interface BTSampleProbe : NSObject
@property NSInteger changes;
@property NSInteger plays;
@property CMTime currentTime, duration, target;
@end
@implementation BTSampleProbe
- (void)invalidatePlaybackState { self.changes++; }
- (void)play { self.plays++; }
- (void)pause { self.plays--; }
- (void)seekToTime:(CMTime)time completionHandler:(void (^)(BOOL))done {
    self.target=time;
    done(YES);
}
@end

@interface BTDirectProbe : BTMovie
@property NSInteger plays;
@property(copy) NSString *target;
@end
@implementation BTDirectProbe
- (double)value:(const char *)name { return strcmp(name,"duration")==0 ? 30.0 : 20.0; }
- (void)pause:(BOOL)paused { self.plays+=paused ? -1 : 1; }
- (void)seekTimestamp:(NSString *)stamp { self.target=stamp; }
@end

static void checkSampleDelegates(void) {
    BTSampleProbe *probe=[BTSampleProbe new], *old=[BTSampleProbe new];
    probe.currentTime=CMTimeMake(20,1);
    probe.duration=CMTimeMake(30,1);
    BTDirectProbe *direct=[BTDirectProbe new];
    BTCaptionBridge *caption=[BTCaptionBridge new];
    [caption setValue:probe forKey:@"player"];
    [caption setValue:probe forKey:@"item"];
    for(id<BTSamplePlayback> host in @[direct,caption]){
        [host setController:(id)probe];
        [host pictureInPictureController:(id)old setPlaying:YES];
        [host pictureInPictureController:(id)probe setPlaying:YES];
        [host pictureInPictureController:(id)probe didTransitionToRenderSize:(CMVideoDimensions){320,180}];
        [host pictureInPictureController:(id)old didTransitionToRenderSize:(CMVideoDimensions){640,360}];
        __block int completions=0;
        void (^done)(void)=^{completions++;};
        [host pictureInPictureController:(id)probe skipByInterval:CMTimeMake(15,1) completionHandler:done];
        [host pictureInPictureController:(id)old skipByInterval:CMTimeMake(-10,1) completionHandler:done];
        [host setController:nil];
        [host pictureInPictureController:(id)probe skipByInterval:CMTimeMake(-20,1) completionHandler:done];
        [host pictureInPictureController:(id)probe setPlaying:NO];
        assert(completions==3);
    }
    assert(probe.plays==1 && direct.plays==1 && probe.changes==1 && !old.changes);
    assert(direct.pipSize.width==320 && caption.pipSize.width==320);
    assert([direct.target isEqual:@"30.000"] && CMTimeCompare(probe.target,probe.duration)==0);
    assert(bt_sample_skip(true,NAN,1,30)<0 && bt_sample_skip(true,5,INFINITY,30)<0);
    assert(bt_sample_skip(true,5,10,NAN)==15);
}

void bt_test_PiP(void){
    checkSampleDelegates();
    checkFramePool();
    checkPlayerBridge();
    check(1920,1080);check(3840,2160);check(2560,1440);check(1080,1920);
    check(1440,1080);check(1920,804);check(854,480);check(640,360);
}
