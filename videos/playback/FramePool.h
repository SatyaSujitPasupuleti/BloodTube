#pragma once
#import <CoreMedia/CoreMedia.h>
#import <CoreVideo/CoreVideo.h>

// Owned by one serial render queue. Dimensions describe a live allocation.
typedef struct {
    CVPixelBufferPoolRef pool;
    CMVideoFormatDescriptionRef format;
    int width,height;
} BTFramePool;

static void BTReleaseFrames(BTFramePool *frames) {
    if(frames->pool)CVPixelBufferPoolRelease(frames->pool);
    if(frames->format)CFRelease(frames->format);
    *frames=(BTFramePool){0};
}

static BOOL BTPrepareFrames(BTFramePool *frames,int w,int h,BOOL direct) {
    switch(bt_frame_storage(direct,w,h,frames->width,frames->height)){
        case BTReuseFramePool: return YES;
        case BTReplaceFramePool: break;
        default: return NO;
    }
    BTReleaseFrames(frames);
    NSDictionary *attrs=@{(id)kCVPixelBufferWidthKey:@(w),(id)kCVPixelBufferHeightKey:@(h),
        (id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),(id)kCVPixelBufferIOSurfacePropertiesKey:@{}};
    if(CVPixelBufferPoolCreate(NULL,NULL,(__bridge CFDictionaryRef)attrs,&frames->pool)!=kCVReturnSuccess)return NO;
    frames->width=w;frames->height=h;
    return YES;
}

static CMSampleBufferRef BTCreateSample(BTFramePool *frames,CVPixelBufferRef pixels,CMTime time) {
    if(!frames->format)CMVideoFormatDescriptionCreateForImageBuffer(NULL,pixels,&frames->format);
    CMSampleBufferRef sample=NULL;
    CMSampleTimingInfo timing={kCMTimeInvalid,time,kCMTimeInvalid};
    if(!frames->format || CMSampleBufferCreateReadyWithImageBuffer(NULL,pixels,frames->format,&timing,&sample)!=noErr)return NULL;
    CFArrayRef flags=CMSampleBufferGetSampleAttachmentsArray(sample,true);
    CFDictionarySetValue((CFMutableDictionaryRef)CFArrayGetValueAtIndex(flags,0),kCMSampleAttachmentKey_DisplayImmediately,kCFBooleanTrue);
    return sample;
}
