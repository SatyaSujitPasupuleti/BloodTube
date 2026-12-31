#pragma once
#import "PiPGeometry.h"
#import "FramePool.h"
#import <AVKit/AVPictureInPictureController_AVSampleBufferDisplayLayerSupport.h>
#import <CoreVideo/CoreVideo.h>
#import <dlfcn.h>
#import "/opt/homebrew/opt/mpv/include/mpv/client.h"
#import "/opt/homebrew/opt/mpv/include/mpv/render.h"

// Optional runtime. Keep AVKit usable even if Homebrew is removed.
#define BT_MPV_API(F) F(create) F(initialize) F(terminate_destroy) F(set_option) F(set_option_string) F(command_async) F(get_property) F(get_property_string) F(free) F(set_property) F(render_context_create) F(render_context_render) F(render_context_update) F(render_context_free) F(render_context_set_update_callback)
#define BT_SYM(n) static __typeof__(&mpv_##n) bt_##n;
BT_MPV_API(BT_SYM)
static BOOL availableMPV(void){
    static dispatch_once_t once;
    static BOOL ok;
    dispatch_once(&once,^{
        NSString *path=[NSBundle.mainBundle.privateFrameworksPath stringByAppendingPathComponent:@"libmpv.2.dylib"];
        if(![NSFileManager.defaultManager fileExistsAtPath:path])path=@"/opt/homebrew/opt/mpv/lib/libmpv.2.dylib";
        void *lib=dlopen(path.fileSystemRepresentation,RTLD_NOW|RTLD_LOCAL);
        if(!lib)return;
#define BT_BIND(n) bt_##n=dlsym(lib,"mpv_" #n); if(!bt_##n)return;
        BT_MPV_API(BT_BIND)
        ok=YES;
    });
    return ok;
}
@interface BTMovie:NSObject<BTSamplePlayback>{
    mpv_handle *handle;
    mpv_render_context *renderer;
    dispatch_queue_t rendering;
    BTFramePool buffers;
    NSDictionary *steadyLimit,*burstLimit;
    id activity;
    CMTimebaseRef clock;
}
@property(nonatomic,strong) AVSampleBufferDisplayLayer *display;
@property(weak) AVPictureInPictureController *controller;
@property(atomic) CMVideoDimensions pipSize;
@property(atomic) NSInteger frames,poolMisses,backpressure,bufferHeight;
@property(atomic) NSInteger renderedHeight, renderedWidth;
@property(atomic) BOOL closed,pipRendering;
@property(atomic,strong) BTCueImage *caption;
@property(atomic) NSInteger bufferWidth;
@end
@implementation BTMovie
static void refreshFrame(void *opaque){
    BTMovie *movie=(__bridge BTMovie *)opaque;
    if(movie.closed)return;
    dispatch_async(movie->rendering,^{ @autoreleasepool { if(!movie.closed)[movie renderFrame]; } });
}
- (NSString *)hwdec {
    char *mode=bt_get_property_string(handle,"hwdec-current");
    NSString *result=mode?@(mode):@"none";
    if(mode)bt_free(mode);return result;
}
- (double)value:(const char *)property {
    double d=0;
    if(handle)bt_get_property(handle,property,MPV_FORMAT_DOUBLE,&d);
    return d;
}
- (BOOL)flag:(const char *)property {
    int b=0;
    if(handle)bt_get_property(handle,property,MPV_FORMAT_FLAG,&b);
    return b;
}
- (void)setFlag:(const char *)property on:(BOOL)on {
    int value=on;
    if(handle)bt_set_property(handle,property,MPV_FORMAT_FLAG,&value);
}
- (void)pause:(BOOL)state {
    [self setFlag:"pause" on:state];[self.controller invalidatePlaybackState];
}
- (void)seek:(double)t {
    NSDictionary *plan=BTValues(bt_transport,@{@"event":@"seek",@"position":@(t)},NO);
    [self seekTimestamp:plan[@"timestamp"]];
}
- (void)seekTimestamp:(NSString *)offset {
    if(!offset.length)return;
    const char *cmd[]={"seek",offset.UTF8String,"absolute+exact",NULL};
    if(handle)bt_command_async(handle,0,cmd);
}
- (BOOL)start:(NSDictionary *)tracks {
    NSString *video=BTMediaURL(tracks[@"video"],NO).absoluteString;
    NSString *sound=BTMediaURL(tracks[@"audio"],NO).absoluteString;
    if(!video || !sound || !availableMPV() || !(handle=bt_create()))return NO;
    rendering=dispatch_queue_create("local.bloodtube.frames",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INTERACTIVE,0));
    _display=[AVSampleBufferDisplayLayer layer];_display.videoGravity=BTVideoGravity();
    _display.opaque=YES;_display.backgroundColor=BTBackdrop([playerStyle[@"videoAlpha"] doubleValue]).CGColor;
    CMTimebaseCreateWithSourceClock(kCFAllocatorDefault,CMClockGetHostTimeClock(),&clock);
    _display.controlTimebase=clock;
    NSDictionary *budget=tracks[@"budget"];
    steadyLimit=@{(id)kCVPixelBufferPoolAllocationThresholdKey:budget[@"steady"]};
    burstLimit=@{(id)kCVPixelBufferPoolAllocationThresholdKey:budget[@"burst"]};
    for(NSArray<NSString *> *option in tracks[@"options"]){
        if(bt_set_option_string(handle,option[0].UTF8String,option[1].UTF8String)<0){
            fprintf(stderr,"Unsupported MPV option %s\n",option[0].UTF8String);return NO;
        }
    }
    mpv_node entry={.format=MPV_FORMAT_STRING,.u.string=(char *)sound.UTF8String};
    mpv_node_list list={.num=1,.values=&entry};
    mpv_node audio={.format=MPV_FORMAT_NODE_ARRAY,.u.list=&list};
    if(bt_set_option(handle,"audio-files",MPV_FORMAT_NODE,&audio)<0){fprintf(stderr,"mpv audio option failed\n");return NO;}
    if(bt_initialize(handle)<0)return NO;
    mpv_render_param params[]={{MPV_RENDER_PARAM_API_TYPE,(void *)MPV_RENDER_API_TYPE_SW},{0}};
    if(bt_render_context_create(&renderer,handle,params)<0)return NO;
    bt_render_context_set_update_callback(renderer,refreshFrame,(__bridge void *)self);
    const char *cmd[]={"loadfile",video.UTF8String,NULL};
    return bt_command_async(handle,0,cmd)>=0;
}
- (void)renderFrame {
    if(!(bt_render_context_update(renderer)&MPV_RENDER_UPDATE_FRAME))return;
    // Each BTMovie owns one fixed DASH representation. Avoid blocking the
    // render thread on synchronous player-core requests for every frame.
    int w=buffers.width ?: (int)[self value:"width"],h=buffers.height ?: (int)[self value:"height"];
    if(!BTPrepareFrames(&buffers,w,h,YES))return;
    CVPixelBufferRef pixels=NULL;
    double start=CACurrentMediaTime();
    CVReturn status;
    do {
        NSDictionary *limit=bt_frame_burst(CACurrentMediaTime()-start) ? burstLimit : steadyLimit;
        status=CVPixelBufferPoolCreatePixelBufferWithAuxAttributes(NULL,buffers.pool,(__bridge CFDictionaryRef)limit,&pixels);
        if(status!=kCVReturnWouldExceedAllocationThreshold)break;
        double delay=bt_frame_retry(CACurrentMediaTime()-start,false,false,self.closed);
        if(delay<0)break;
        [NSThread sleepForTimeInterval:delay];
    } while(bt_frame_retry(CACurrentMediaTime()-start,false,false,self.closed)>=0);
    if(status!=kCVReturnSuccess){
        // Acknowledge a missed request so the video output never waits for
        // a render that cannot happen.
        self.poolMisses++;
        int skip=1;
        mpv_render_param skipped[]={{MPV_RENDER_PARAM_SKIP_RENDERING,&skip},{0}};
        bt_render_context_render(renderer,skipped);
        return;
    }
    CVPixelBufferLockBaseAddress(pixels,0);
    int size[]={w,h};
    size_t stride=CVPixelBufferGetBytesPerRow(pixels);
    uint8_t *content=CVPixelBufferGetBaseAddress(pixels);
    mpv_render_param params[]={{MPV_RENDER_PARAM_SW_SIZE,size},{MPV_RENDER_PARAM_SW_FORMAT,"bgr0"},{MPV_RENDER_PARAM_SW_STRIDE,&stride},{MPV_RENDER_PARAM_SW_POINTER,content},{0}};
    int result=bt_render_context_render(renderer,params);
    if(result>=0 && self.pipRendering)[self.caption paint:content stride:stride width:w height:h];
    CVPixelBufferUnlockBaseAddress(pixels,0);
    if(result>=0){
        CMSampleBufferRef sample=BTCreateSample(&buffers,pixels,CMTimebaseGetTime(clock));
        if(sample){
            if(_display.requiresFlushToResumeDecoding)[_display flush];
            double queued=CACurrentMediaTime();
            BOOL picture=self.pipRendering;
            while(!_display.readyForMoreMediaData){
                double delay=bt_frame_retry(CACurrentMediaTime()-queued,true,picture,self.closed);
                if(delay<0)break;
                [NSThread sleepForTimeInterval:delay];
            }
            if(_display.readyForMoreMediaData){
                [_display enqueueSampleBuffer:sample];
                self.renderedWidth=w;
                self.renderedHeight=h;
                self.bufferWidth=CVPixelBufferGetWidth(pixels);
                self.bufferHeight=CVPixelBufferGetHeight(pixels);
                self.frames++;
            }else self.backpressure++;
            CFRelease(sample);
        }
    }
    CVPixelBufferRelease(pixels);
}
- (void)syncClock {
    double time=[self value:"time-pos"];
    NSInteger plan=bt_decoder_clock([self flag:"pause"],[self flag:"paused-for-cache"],[self flag:"eof-reached"],
                                    CMTimeGetSeconds(CMTimebaseGetTime(clock))-time);
    BOOL playing=(plan & BTClockRunning)!=0;
    // Keep time-sensitive media callbacks responsive in a non-key PiP app.
    // Release the activity while paused or waiting for network data.
    if(playing && !activity)
        activity=[NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep|NSActivityLatencyCritical reason:@"Presenting high-resolution video"];
    if(!playing && activity){[NSProcessInfo.processInfo endActivity:activity];activity=nil;}
    if(plan & BTClockAlign)CMTimebaseSetTime(clock,CMTimeMakeWithSeconds(time,60000));
    CMTimebaseSetRate(clock,playing?1:0);
}
- (void)shutdown {
    if(self.closed)return;self.closed=YES;self.controller=nil;
    if(activity){[NSProcessInfo.processInfo endActivity:activity];activity=nil;}
    if(renderer){
        bt_render_context_set_update_callback(renderer,NULL,NULL);
        dispatch_sync(rendering,^{bt_render_context_free(self->renderer);});
    }
    [_display removeFromSuperlayer];[_display flushAndRemoveImage];BTReleaseFrames(&buffers);
    if(clock)CFRelease(clock);
    mpv_handle *old=handle;handle=NULL;
    if(old)dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{bt_terminate_destroy(old);});
}
- (void)pictureInPictureController:(AVPictureInPictureController *)c setPlaying:(BOOL)b {
    NSInteger action=bt_sample_play(c && c==self.controller,b);
    if(action!=BTSampleIgnore)[self pause:action==BTSamplePause];
}
- (CMTimeRange)pictureInPictureControllerTimeRangeForPlayback:(AVPictureInPictureController *)c {
    return CMTimeRangeMake(kCMTimeZero,CMTimeMakeWithSeconds([self value:"duration"],600));
}
- (BOOL)pictureInPictureControllerIsPlaybackPaused:(AVPictureInPictureController *)c {return [self flag:"pause"];}
- (void)pictureInPictureController:(AVPictureInPictureController *)c didTransitionToRenderSize:(CMVideoDimensions)d {
    if(bt_sample_resize(c && c==self.controller,d.width,d.height))self.pipSize=d;
}
- (void)pictureInPictureController:(AVPictureInPictureController *)c skipByInterval:(CMTime)skip completionHandler:(void (^)(void))done {
    double target=bt_sample_skip(c && c==self.controller,[self value:"time-pos"],CMTimeGetSeconds(skip),[self value:"duration"]);
    if(target>=0)[self seek:target];
    done();
}
@end
