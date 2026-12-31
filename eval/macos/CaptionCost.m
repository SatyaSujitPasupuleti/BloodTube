#import <Cocoa/Cocoa.h>
#import <AVKit/AVKit.h>
#import <Accelerate/Accelerate.h>
static void BTFill(NSRect r,CGFloat radius,NSColor *c){[c setFill];[[NSBezierPath bezierPathWithRoundedRect:r xRadius:radius yRadius:radius] fill];}
static NSColor *BTGlass(CGFloat v,CGFloat a){return [NSColor colorWithWhite:v alpha:a];}
#import "../../videos/playback/CaptionPiP.h"
int main(){@autoreleasepool{
    BTCueImage *cue=[[BTCueImage alloc] initWithText:@"Testing a typical two-line subtitle\nat normal viewing distance."];
    uint8_t *src=calloc(3840*2160,4), *dst=calloc(1920*1080,4);
    memset(src,127,3840*2160*4);
    vImage_Buffer in={src,1080,1920,7680},out={dst,540,960,3840};
    for(int j=0;j<5;j++){
        double start=CACurrentMediaTime();clock_t cpu=clock();
        for(int i=0;i<301;i++){@autoreleasepool{
            if(i==1){start=CACurrentMediaTime();cpu=clock();}
            if(j==4)vImageScale_ARGB8888(&in,&out,NULL,kvImageNoFlags);
            if(j<2){
                uint8_t *content=dst;
                BTCopyFrame(content,7680,src,7680,1920,1080);
                if(j==1)[cue paint:content stride:7680 width:1920 height:1080];
            }
            if(j==2)[cue paint:src stride:15360 width:3840 height:2160];
            if(j==3)[cue paint:dst stride:7680 width:1920 height:1080];
        }}
        printf("%s mean %.3f ms cpu %.3f ms/frame\n",((const char *[]){ "1080p copy","1080p copy + cue","4K cue","1080p cue","1080p to 540p scale" })[j],(CACurrentMediaTime()-start)*1000/300.,(clock()-cpu)*1000./CLOCKS_PER_SEC/300.);
    }
}}
