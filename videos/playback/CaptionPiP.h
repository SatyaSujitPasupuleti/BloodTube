#import <Accelerate/Accelerate.h>
#import "PiPGeometry.h"
#import "FramePool.h"
#import <AVKit/AVPictureInPictureController_AVSampleBufferDisplayLayerSupport.h>
static const NSStringDrawingOptions BTTextFlags=NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingTruncatesLastVisibleLine;
enum { BTCaptionPaintFields=17 };
static NSDictionary *BTMeasureCaption(NSString *text,BOOL bitmap,CGSize size,CGFloat inset,double *layout) {
    bt_caption_layout(bitmap,size.width,size.height,inset,0,0,layout,BTCaptionPaintFields);
    NSMutableParagraphStyle *style=[NSMutableParagraphStyle new];style.alignment=layout[16] ? NSTextAlignmentCenter : NSTextAlignmentLeft;
    NSDictionary *attrs=@{NSFontAttributeName:[NSFont systemFontOfSize:layout[4] weight:BTFontWeight((int)layout[13])],NSForegroundColorAttributeName:BTColor(layout[14],1),NSParagraphStyleAttributeName:style};
    NSRect box=[text boundingRectWithSize:NSMakeSize(layout[5],layout[6]) options:BTTextFlags attributes:attrs];
    bt_caption_layout(bitmap,size.width,size.height,inset,NSWidth(box),NSHeight(box),layout,BTCaptionPaintFields);
    return attrs;
}
static void BTDrawCaption(NSString *text,NSDictionary *attrs,const double *layout) {
    BTFill(BTFrame(layout+7,0),layout[11],BTColor(layout[15],layout[12]));
    [text drawWithRect:BTFrame(layout,0) options:BTTextFlags attributes:attrs];
}

// AVKit receives video samples, not the AppKit views above the video.
// Rasterize each cue once on the main thread and share an immutable image.
@interface BTCueImage:NSObject {
    NSMutableData *scaled;
    int cachedWidth,cachedHeight;
}
@property(nonatomic,readonly) CGImageRef image;
@end
@implementation BTCueImage
- (instancetype)initWithText:(NSString *)text {
    if(!(self=[super init]))return nil;
    double layout[BTCaptionPaintFields];
    NSDictionary *attrs=BTMeasureCaption(text,YES,CGSizeZero,0,layout);
    NSInteger w=layout[9],h=layout[10];
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    if(!rep)return nil;
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    BTDrawCaption(text,attrs,layout);
    _image=CGImageRetain(rep.CGImage);
    [NSGraphicsContext restoreGraphicsState];
    return self;
}
- (void)dealloc {if(_image)CGImageRelease(_image);}
- (BOOL)paint:(uint8_t *)base stride:(size_t)stride width:(int)w height:(int)h {
    if(!_image || !base)return NO;
    int64_t box[4];
    if(!bt_caption_raster(w,h,CGImageGetWidth(_image),CGImageGetHeight(_image),box,4))return NO;
    int x=box[0],y=box[1],cw=box[2],ch=box[3];
    // Each cue belongs to one serial renderer. Cache its target-size pixels.
    if(!scaled || cachedWidth!=cw || cachedHeight!=ch){
        scaled=[NSMutableData dataWithLength:(size_t)cw*ch*4];
        CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
        CGContextRef ctx=CGBitmapContextCreate(scaled.mutableBytes,cw,ch,8,cw*4,rgb,kCGBitmapByteOrder32Little|kCGImageAlphaPremultipliedFirst);
        CGColorSpaceRelease(rgb);
        if(!ctx){scaled=nil;return NO;}
        CGContextDrawImage(ctx,CGRectMake(0,0,cw,ch),_image);
        CGContextRelease(ctx);cachedWidth=cw;cachedHeight=ch;
    }
    vImage_Buffer top={scaled.mutableBytes,ch,cw,cw*4};
    vImage_Buffer bottom={base+y*stride+x*4,ch,cw,stride};
    return vImagePremultipliedAlphaBlend_BGRA8888(&top,&bottom,&bottom,kvImageDoNotTile)==kvImageNoError;
}
@end

// Present a source-sized raster with and without subtitle cues.
// AVPlayer continues to own audio, streaming, rate and seeking.
@protocol BTSamplePlayback <AVPictureInPictureSampleBufferPlaybackDelegate>
- (AVSampleBufferDisplayLayer *)display;
- (void)setController:(AVPictureInPictureController *)controller;
@end

@interface BTCaptionBridge:NSObject<BTSamplePlayback>{
    AVPlayerItemVideoOutput *output;
    AVPlayerItem *item;
    AVPlayer *player;
    NSTimer *timer;
    BTFramePool buffers;
    CGFloat rate;
    dispatch_queue_t rendering;
    BOOL busy;
    NSDictionary *bufferLimit;
}
@property(strong) AVSampleBufferDisplayLayer *display;
@property(strong) BTCueImage *cue;
@property(weak) AVPictureInPictureController *controller;
@property(atomic) CMVideoDimensions pipSize;
@property(atomic) NSInteger canvasWidth;
@end
@implementation BTCaptionBridge
- (instancetype)initWithPlayer:(AVPlayer *)p {
    if(!(self=[super init]))return nil;
    player=p;item=p.currentItem;rendering=dispatch_queue_create("BloodTube.caption.frames",DISPATCH_QUEUE_SERIAL);
    output=[[AVPlayerItemVideoOutput alloc] initWithPixelBufferAttributes:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA)}];
    [item addOutput:output];
    _display=[AVSampleBufferDisplayLayer layer];_display.videoGravity=BTVideoGravity();
    _display.frame=BTSourceFit(item.presentationSize,BTBounds(playerStyle[@"source"]),YES,CGRectZero);
    __weak BTCaptionBridge *weak=self;
    bufferLimit=@{(id)kCVPixelBufferPoolAllocationThresholdKey:playerStyle[@"captionBuffers"]};
    timer=[NSTimer timerWithTimeInterval:[playerStyle[@"captionInterval"] doubleValue] repeats:YES block:^(NSTimer *t){[weak present];}];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
    return self;
}
- (void)present {
    if(rate!=player.rate){rate=player.rate;[_controller invalidatePlaybackState];}
    if(busy)return;
    if(_display.requiresFlushToResumeDecoding)[_display flush];
    CMTime t=item.currentTime;
    if(!_display.readyForMoreMediaData || ![output hasNewPixelBufferForItemTime:t])return;
    CVPixelBufferRef src=[output copyPixelBufferForItemTime:t itemTimeForDisplay:NULL];
    if(!src)return;
    busy=YES;
    BTCueImage *cue=_cue;
    dispatch_async(rendering,^{
        [self enqueue:src time:t cue:cue];
        CVPixelBufferRelease(src);
        dispatch_async(dispatch_get_main_queue(),^{self->busy=NO;});
    });
}
- (void)enqueue:(CVPixelBufferRef)src time:(CMTime)t cue:(BTCueImage *)cue {
    int w=(int)CVPixelBufferGetWidth(src),h=(int)CVPixelBufferGetHeight(src);
    if(!BTPrepareFrames(&buffers,w,h,NO))return;
    CVPixelBufferRef dst=NULL;
    if(CVPixelBufferPoolCreatePixelBufferWithAuxAttributes(NULL,buffers.pool,(__bridge CFDictionaryRef)bufferLimit,&dst)!=kCVReturnSuccess)return;
    CVPixelBufferLockBaseAddress(src,kCVPixelBufferLock_ReadOnly);CVPixelBufferLockBaseAddress(dst,0);
    size_t stride=CVPixelBufferGetBytesPerRow(dst);
    uint8_t *content=CVPixelBufferGetBaseAddress(dst);
    BTCopyFrame(content,stride,CVPixelBufferGetBaseAddress(src),CVPixelBufferGetBytesPerRow(src),w,h);
    [cue paint:content stride:stride width:w height:h];
    CVPixelBufferUnlockBaseAddress(dst,0);CVPixelBufferUnlockBaseAddress(src,kCVPixelBufferLock_ReadOnly);
    if(self.canvasWidth!=w)self.canvasWidth=w;
    if(buffers.format && !CMVideoFormatDescriptionMatchesImageBuffer(buffers.format,dst)){
        CFRelease(buffers.format);buffers.format=NULL;
    }
    CMSampleBufferRef sample=BTCreateSample(&buffers,dst,t);
    if(sample){
        [_display enqueueSampleBuffer:sample];
        CFRelease(sample);
    }
    CVPixelBufferRelease(dst);
}
- (void)shutdown {
    self.controller=nil;[timer invalidate];dispatch_sync(rendering,^{});[item removeOutput:output];[_display flushAndRemoveImage];[_display removeFromSuperlayer];BTReleaseFrames(&buffers);
}
- (void)pictureInPictureController:(AVPictureInPictureController *)c setPlaying:(BOOL)b {
    NSInteger action=bt_sample_play(c && c==self.controller,b);
    if(action==BTSampleIgnore)return;
    if(action==BTSampleResume)[player play];else [player pause];
    [c invalidatePlaybackState];
}
- (BOOL)pictureInPictureControllerIsPlaybackPaused:(AVPictureInPictureController *)c {return player.rate==0;}
- (CMTimeRange)pictureInPictureControllerTimeRangeForPlayback:(AVPictureInPictureController *)c {return CMTimeRangeMake(kCMTimeZero,item.duration);}
- (void)pictureInPictureController:(AVPictureInPictureController *)c didTransitionToRenderSize:(CMVideoDimensions)d {
    if(bt_sample_resize(c && c==self.controller,d.width,d.height))self.pipSize=d;
}
- (void)pictureInPictureController:(AVPictureInPictureController *)c skipByInterval:(CMTime)skip completionHandler:(void (^)(void))done {
    double target=bt_sample_skip(c && c==self.controller,CMTimeGetSeconds(item.currentTime),CMTimeGetSeconds(skip),CMTimeGetSeconds(item.duration));
    if(target<0){done();return;}
    [player seekToTime:CMTimeMakeWithSeconds(target,60000) completionHandler:^(BOOL finished){done();}];
}
@end
