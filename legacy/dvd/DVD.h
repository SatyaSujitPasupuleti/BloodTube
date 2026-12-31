// Artwork is drawn from the same video thumbnail on the sleeve, disc and spine.
@interface DVDWall : NSView
@property BOOL shelf,lights;
@end
@implementation DVDWall
- (void)drawRect:(NSRect)dirty {
    NSRect r=self.bounds;
    CGFloat w=NSWidth(r),h=NSHeight(r);
    if(_lights){
        // Small pools of amber light on the back of the cabinet.
        for(int i=0;i<3;i++){
            CGFloat x=w*((i+.5)/3),cy=h-8;
            NSGradient *glow=[[NSGradient alloc] initWithColors:@[
                [GColor(0xffbc79) colorWithAlphaComponent:.28],
                [GColor(0xe99153) colorWithAlphaComponent:.11],
                [GColor(0xffb658) colorWithAlphaComponent:0]]
                atLocations:(CGFloat[]){0,.43,1} colorSpace:NSColorSpace.deviceRGBColorSpace];
            [glow drawFromCenter:NSMakePoint(x,cy) radius:0 toCenter:NSMakePoint(x,cy) radius:165 options:0];
            BTGradient(NSMakeRect(x-34,cy+1,68,5),2,GColor(0x35201a),GColor(0x664232));
            BTFill(NSMakeRect(x-29,cy+1,58,1.5),1,GColor(0xffd2a2));
        }
    }else if(_shelf){
        BTGradient(r,2,GColor(0x0b0908),GColor(0x735141));
        BTGradient(NSMakeRect(0,h-7,w,7),1,GColor(0x91603e),GColor(0x341c12));
        BTGradient(NSMakeRect(0,3,w,h-10),2,GColor(0x30170f),GColor(0x78462c));
        for(int i=0;i<4;i++)BTFill(NSMakeRect(0,4+i*2,w,.65),0,BTGlass(0,.32));
        BTFill(NSMakeRect(0,h-8,w,1),0,GColor(0xc09461));
        for(int i=0;i<3;i++){
            CGFloat x=w*((i+.5)/3);
            NSGradient *glint=[[NSGradient alloc] initWithColors:@[BTGlass(1,0),BTGlass(1,.5),BTGlass(1,0)]];
            [glint drawInRect:NSMakeRect(x-88,h-9,176,3) angle:0];
        }
        for(int i=0;i<2;i++)BTGradient(NSMakeRect(i?w-12:3,2,9,h-4),2,GColor(0x493224),GColor(0xd7b383));
    }else{
        BTFill(r,0,GColor(0x1b1013));
        for(int x=0;x<w;x+=36){
            NSGradient *fold=[[NSGradient alloc] initWithColors:@[BTGlass(0,.22),[GColor(0xa14b43) colorWithAlphaComponent:.047],BTGlass(0,.22)]];
            [fold drawInRect:NSMakeRect(x,dirty.origin.y,36,NSHeight(dirty)) angle:0];
        }
        for(int i=dirty.origin.y;i<NSMaxY(dirty);i+=2)BTFill(NSMakeRect(0,i,w,.6),0,BTGlass(0,.14));
        for(int i=0;i<2;i++){
            CGFloat x=i?w-15:0;
            BTFill(NSMakeRect(x,0,15,h),0,GColor(0x2e1919));
            BTFill(NSMakeRect(x+2,0,1,h),0,GColor(0x684133));
            BTFill(NSMakeRect(x+12,0,2,h),0,BTGray(.025));
        }
    }
}
@end
static void DVDType(NSString *s,NSRect r,NSString *face,CGFloat size,NSColor *inkColor){
    NSMutableParagraphStyle *p=[NSMutableParagraphStyle new];p.alignment=NSTextAlignmentCenter;
    p.lineBreakMode=NSLineBreakByWordWrapping;
    [s drawWithRect:r options:NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingTruncatesLastVisibleLine
        attributes:@{NSFontAttributeName:[NSFont fontWithName:face size:size]?:[NSFont boldSystemFontOfSize:size],
        NSForegroundColorAttributeName:inkColor,NSParagraphStyleAttributeName:p}];
}
@interface DVDPlate : NSView
@property(copy) NSString *caption;
@end
@implementation DVDPlate
- (BOOL)isFlipped{return YES;}
- (void)drawRect:(NSRect)dirty {
    NSRect r=NSMakeRect(0,2,NSWidth(self.bounds),31);
    NSMutableParagraphStyle *p=[NSMutableParagraphStyle new];p.lineBreakMode=NSLineBreakByTruncatingTail;
    [_caption drawInRect:r withAttributes:@{NSFontAttributeName:[NSFont fontWithName:@"Baskerville-SemiBold" size:25]?:[NSFont boldSystemFontOfSize:22],NSForegroundColorAttributeName:GColor(0xffe8c7),NSParagraphStyleAttributeName:p}];
}
@end

@interface DVDLink : BTControl
@property(strong) NSDictionary *video;
@end
@implementation DVDLink
- (void)drawRect:(NSRect)dirty {
    BOOL author=self.tag==1;
    NSRect r=self.bounds;
    if(self.hover)BTGradient(NSInsetRect(r,1,1),4,BTGlass(1,self.hover?.32:.15),BTGlass(1,.04));
    BOOL saved=[self.title isEqual:@"Saved"];
    if(saved || [self.title isEqual:@"+ Save"] || [self.title isEqual:@"Case"]){
        NSString *symbol=[self.title isEqual:@"Case"]?@"opticaldisc":saved?@"bookmark.fill":@"bookmark";
        NSImage *icon=[NSImage imageWithSystemSymbolName:symbol accessibilityDescription:self.title];
        if(icon){
            NSRect area=NSMakeRect(round(NSMidX(r)-icon.size.width/2),round(NSMidY(r)-icon.size.height/2),icon.size.width,icon.size.height);
            [NSGraphicsContext saveGraphicsState];
            CGContextRef ctx=NSGraphicsContext.currentContext.CGContext;
            CGContextBeginTransparencyLayer(ctx,NULL);
            [icon drawInRect:area fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
            [(saved?GColor(0xffc76f):GColor(0xefdfc8)) setFill];NSRectFillUsingOperation(area,NSCompositingOperationSourceIn);
            CGContextEndTransparencyLayer(ctx);[NSGraphicsContext restoreGraphicsState];
            if(self.window.firstResponder==self)BTRim(r,4,NSColor.keyboardFocusIndicatorColor,2);
            return;
        }
    }
    NSMutableParagraphStyle *p=[NSMutableParagraphStyle new];
    p.alignment=author && self.tag==1 && [self.superview isKindOfClass:Tile.class] && NSWidth(self.superview.bounds)<550?NSTextAlignmentLeft:NSTextAlignmentCenter;p.lineBreakMode=NSLineBreakByTruncatingTail;
    NSDictionary *attrs=@{NSFontAttributeName:[NSFont systemFontOfSize:author?13:12 weight:NSFontWeightSemibold],
        NSForegroundColorAttributeName:author?GColor(0xe5c697):BTGray(.97),NSParagraphStyleAttributeName:p,
        NSUnderlineStyleAttributeName:@(author && self.hover?NSUnderlineStyleSingle:NSUnderlineStyleNone)};
    [self.title drawInRect:NSInsetRect(r,3,floor((NSHeight(r)-[self.title sizeWithAttributes:attrs].height)/2)) withAttributes:attrs];
    if(self.window.firstResponder==self)BTRim(r,4,NSColor.keyboardFocusIndicatorColor,2);
}
@end

// Extend each edge into soft colour fields. Only the printed margins use
// this low-resolution pass. The centre keeps every pixel of the thumbnail.
static NSImage *DVDMargins(NSImage *art){
    CGImageRef image=[art CGImageForProposedRect:NULL context:nil hints:nil];
    if(!image)return nil;
    enum { W=64, H=36, M=32 };
    unsigned char pixels[H][W][4];
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(pixels,W,H,8,W*4,space,kCGImageAlphaNoneSkipLast);
    CGColorSpaceRelease(space);
    if(!ctx)return nil;
    CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    CGContextDrawImage(ctx,CGRectMake(0,0,W,H),image);
    CGContextRelease(ctx);
    NSBitmapImageRep *bitmap=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:W pixelsHigh:M*2 bitsPerSample:8 samplesPerPixel:3 hasAlpha:NO isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:W*3 bitsPerPixel:24];
    if(!bitmap)return nil;
    for(int side=0;side<2;side++)for(int d=0;d<M;d++){
        int radius=1+d/2,depth=1+d/3;
        unsigned char *row=bitmap.bitmapData+(side?M+d:M-1-d)*bitmap.bytesPerRow;
        for(int x=0;x<W;x++){
            int total[3]={0},weight=0;
            for(int i=MAX(0,x-radius);i<=MIN(W-1,x+radius);i++){
                int k=radius+1-abs(i-x);
                for(int j=0;j<depth;j++){
                    unsigned char *src=pixels[side?H-1-j:j][i];
                    for(int c=0;c<3;c++)total[c]+=src[c]*k;
                    weight+=k;
                }
            }
            for(int c=0;c<3;c++)row[3*x+c]=total[c]/weight;
        }
    }
    NSImage *result=[[NSImage alloc] initWithSize:NSMakeSize(W,M*2)];
    [result addRepresentation:bitmap];return result;
}

typedef NS_ENUM(NSInteger,DVDKind){DVDPoster, DVDSpine, DVDOpen, DVDBox, DVDTray};
@interface DVDCase : Tile
@property DVDKind kind;
@property(strong) NSImage *margins;
@property(strong) DVDCase *tray;
@property(strong) CAGradientLayer *reflection;
@end
@implementation DVDCase
- (void)setArt:(NSImage *)art {
    [super setArt:art];self.margins=nil;
    self.tray.art=art;self.tray.needsDisplay=YES;
}
// A presentation-only transform keeps hit targets stationary during the lift.
- (void)lift:(BOOL)up {
    if(_kind==DVDOpen || _kind==DVDTray)return;
    CALayer *layer=self.layer;
    if(!layer || NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion)return;
    CGFloat rise=layer.superlayer.geometryFlipped?-3:3;
    if(_kind==DVDSpine)rise*=2;
    CABasicAnimation *motion=[CABasicAnimation animationWithKeyPath:@"transform.translation.y"];
    motion.fromValue=[layer.presentationLayer valueForKeyPath:motion.keyPath] ?: @0;
    motion.toValue=up?@(rise):@0;
    motion.duration=up?.17:.22;
    motion.timingFunction=[CAMediaTimingFunction functionWithControlPoints:.18 :.76 :.27 :1];
    motion.removedOnCompletion=!up;
    if(up)motion.fillMode=kCAFillModeForwards;
    [layer addAnimation:motion forKey:@"lift"];
    if(!up || _kind==DVDSpine)return;
    if(!_reflection){
        _reflection=[CAGradientLayer layer];
        _reflection.frame=CGRectInset(layer.bounds,4,6);
        _reflection.cornerRadius=5;
        _reflection.startPoint=CGPointMake(0,.28);_reflection.endPoint=CGPointMake(1,.72);
        _reflection.colors=@[(id)BTGlass(1,0).CGColor,(id)BTGlass(1,.14).CGColor,(id)BTGlass(1,0).CGColor];
        _reflection.opacity=0;
        [layer addSublayer:_reflection];
    }
    CABasicAnimation *sweep=[CABasicAnimation animationWithKeyPath:@"locations"];
    sweep.fromValue=@[@(-.45),@(-.25),@0];sweep.toValue=@[@1,@1.2,@1.45];
    CABasicAnimation *shine=[CABasicAnimation animationWithKeyPath:@"opacity"];
    shine.fromValue=@1;shine.toValue=@.55;
    CAAnimationGroup *gloss=[CAAnimationGroup animation];
    gloss.animations=@[sweep,shine];gloss.duration=.49;
    [_reflection addAnimation:gloss forKey:@"gloss"];
}
- (void)mouseEntered:(NSEvent *)event {[super mouseEntered:event];[self lift:YES];}
- (void)mouseExited:(NSEvent *)event {[super mouseExited:event];[self lift:NO];}
- (void)unfold {
    if(!_tray || NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion)return;
    // Rotate around the inner edge instead of changing the layer's anchor point.
    CGFloat half=NSWidth(_tray.bounds)/2;
    NSMutableArray *frames=[NSMutableArray array];
    for(int i=0;i<=24;i++){
        CGFloat t=i/24.,angle=-1.52*pow(1-t,3);
        CATransform3D pose=CATransform3DIdentity;
        pose.m34=-1/(half*6);
        pose=CATransform3DTranslate(pose,-half,0,0);
        pose=CATransform3DRotate(pose,angle,0,1,0);
        pose=CATransform3DTranslate(pose,half,0,0);
        [frames addObject:[NSValue valueWithCATransform3D:pose]];
    }
    CAKeyframeAnimation *hinge=[CAKeyframeAnimation animationWithKeyPath:@"transform"];
    hinge.values=frames;hinge.duration=.42;
    [_tray.layer addAnimation:hinge forKey:@"hinge"];
    CABasicAnimation *reveal=[CABasicAnimation animationWithKeyPath:@"opacity"];
    reveal.fromValue=@.32;reveal.toValue=@1;reveal.duration=.24;
    [_tray.layer addAnimation:reveal forKey:@"reveal"];
}
- (void)photo:(NSRect)r opacity:(CGFloat)opacity {
    NSSize sz=self.art.size;if(!sz.width || !sz.height)return;
    CGFloat width=MIN(sz.width,sz.height*NSWidth(r)/NSHeight(r));
    CGFloat height=MIN(sz.width*9/16,width*NSHeight(r)/NSWidth(r));
    width=height*NSWidth(r)/NSHeight(r);
    [self.art drawInRect:r fromRect:NSMakeRect((sz.width-width)/2,(sz.height-height)/2,width,height)
        operation:NSCompositingOperationSourceOver fraction:opacity respectFlipped:YES hints:nil];
}
- (void)drawRect:(NSRect)dirty {
    if(_kind==DVDTray){[self drawTray];return;}
    BOOL spine=_kind==DVDSpine,open=_kind==DVDOpen,box=_kind==DVDBox;
    CGFloat w=NSWidth(self.bounds),h=NSHeight(self.bounds);
    CGFloat a=open?w*.5-3:w-(box?10:0);
    unsigned seed=0;
    for(NSUInteger i=0;i<[self.video[@"id"] length];i++)seed=31*seed+[self.video[@"id"] characterAtIndex:i];
    unsigned pigments[]={0x19375a,0xeee3c8,0x692d32,0x18483e,0x322740,0xead2ab,0x232629,0x733c20};
    int k=seed%8;
    BOOL light=k==1||k==5;
    NSColor *tint=GColor(pigments[k]),*inkColor=light?GColor(0x302219):GColor(0xfff3da);
    NSString *creator=string(self.video[@"channel"]),*title=box?creator:string(self.video[@"title"]);
    NSString *face=@[@"Georgia-Bold",@"Georgia-Italic",@"HelveticaNeue-CondensedBold",@"Baskerville-Bold"][seed/8%4];
    if(box)for(int i=2;i>0;i--){
        BTGradient(NSMakeRect(i*5,i*2,a-1,h-7),6,BTGray(.46),BTGray(.09));
        BTRim(NSMakeRect(i*5,i*2,a-1,h-7),6,BTGray(.02),1);
    }
    NSRect edge=NSMakeRect(1,4,a-2,h-5);
    BTGradient(edge,6,BTGray(.24),BTGray(.035));
    BTRim(edge,6,BTGray(.02),1.5);
    NSRect r=NSInsetRect(edge,spine?2:5,5);
    [NSGraphicsContext saveGraphicsState];[BTShape(r,3) addClip];
    BTFill(r,0,tint);
    CGFloat x=NSMinX(r),y=NSMinY(r),b=NSWidth(r),l=NSHeight(r);
    if(spine){
        [self photo:NSMakeRect(x,y+l*.39,b,l*.61) opacity:1];
        BTGradient(NSMakeRect(x,y+l*.39,b,l*.19),0,tint,NSColor.clearColor);
        DVDType(title,NSMakeRect(x+6,y+l*.065,b-12,l*.43),face,11,inkColor);
    }else{
        CGFloat width=b-8,photoHeight=width*9/16;
        CGFloat footerHeight=open?65:l-photoHeight-5;
        NSRect image=NSMakeRect(x+8,y+l-footerHeight-photoHeight,width,photoHeight);
        CGFloat head=NSMinY(image)-y;
        NSRect upper=NSMakeRect(x+8,y,width,head+1);
        NSRect lower=NSMakeRect(x+8,NSMaxY(image)-1,width,footerHeight+1);
        if(self.art){
            if(!self.margins)self.margins=DVDMargins(self.art);
            [self.margins drawInRect:upper fromRect:NSMakeRect(0,32,64,32) operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
            [self.margins drawInRect:lower fromRect:NSMakeRect(0,0,64,32) operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
            [self.art drawInRect:image fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
        }
        // Fade the ink under lettering, keeping the picture itself unobstructed.
        NSGradient *shade=[[NSGradient alloc] initWithColors:@[BTGlass(0,.78),BTGlass(0,.64),BTGlass(0,0)]
            atLocations:(CGFloat[]){0,.76,1} colorSpace:NSColorSpace.deviceRGBColorSpace];
        [shade drawFromPoint:NSMakePoint(x,y) toPoint:NSMakePoint(x,y+head) options:0];
        NSGradient *footer=[[NSGradient alloc] initWithColors:@[BTGlass(0,0),BTGlass(0,.72),BTGlass(0,.91)]
            atLocations:(CGFloat[]){0,.12,1} colorSpace:NSColorSpace.deviceRGBColorSpace];
        [footer drawFromPoint:NSMakePoint(x,NSMaxY(image)) toPoint:NSMakePoint(x,y+l) options:0];
        if(open){
            CGFloat font=MIN(29,MIN(head*.31,b*.112));
            face=title.length>34?@"Georgia-Italic":@"Baskerville-BoldItalic";
            CGFloat maxHeight=head*.84,available=b-23,needed=0;
            for(;font>=13;font-=.5){
                NSFont *type=[NSFont fontWithName:face size:font]?:[NSFont boldSystemFontOfSize:font];
                needed=ceil([title boundingRectWithSize:NSMakeSize(available,CGFLOAT_MAX) options:NSStringDrawingUsesLineFragmentOrigin attributes:@{NSFontAttributeName:type}].size.height);
                if(needed<=maxHeight || font<=13.5)break;
            }
            CGFloat top=y+MAX(4,(head-MIN(needed,maxHeight))*.48);
            NSRect lettering=NSMakeRect(x+15,top,available,y+head-top-3);
            DVDType(title,NSOffsetRect(lettering,0,1),face,font,BTGlass(0,.82));
            DVDType(title,lettering,face,font,GColor(0xfff3da));
        }else{
            CGFloat size=b<300?14:16;
            NSRect lettering=NSMakeRect(x+15,NSMaxY(image)+9,b-24,ceil(size*2.5));
            GText(title,lettering,size,NSFontWeightSemibold,GColor(0xfff6e7),YES);
        }
        if(box)DVDType(@"CREATOR BOX SET",NSMakeRect(x+8,y+l-24,b-12,18),@"HelveticaNeue-Bold",12,GColor(0xffdfac));
        else {
            NSString *time=GTime(self.video);
            if(time.length){
                CGFloat tw=time.length*6.1+9;
                BTGradient(NSMakeRect(x+b-tw-5,y+l-27,tw,19),3,GColor(0xf3d5a6),GColor(0xca9e65));
                DVDType(time,NSMakeRect(x+b-tw-5,y+l-24,tw,16),@"Menlo-Bold",10,GColor(0x251a10));
            }
        }
    }
    BTFill(NSMakeRect(x+3,y,2,l),0,BTGlass(1,.26));
    BTFill(NSMakeRect(x+6,y,2,l),0,BTGlass(0,.25));
    BTGradient(NSMakeRect(x,y,b,6),0,BTGlass(1,.45),BTGlass(1,0));
    [NSGraphicsContext restoreGraphicsState];
    BTRim(edge,6,self.state||self.hover?GColor(0xffcc75):BTGlass(1,.26),self.state||self.hover?2:1);
    if(!spine){
        BTRim(NSInsetRect(edge,3,3),4,GColor(0x766754),.8);
        BTFill(NSMakeRect(x+1,y,2,l),0,BTGlass(0,.55));
        BTFill(NSMakeRect(x+5,y,1,l),0,BTGlass(1,.35));
    }
    if(spine && self.state){
        CGFloat tab=NSMaxX(edge)-19;
        BTGradient(NSMakeRect(tab,0,12,14),2,GColor(0xff7461),GColor(0xae1713));
        BTFill(NSMakeRect(tab+2,2,8,1),0,BTGlass(1,.5));
    }
    if(!open)return;
    BTGradient(NSMakeRect(a-1,10,8,h-18),2,BTGray(.28),BTGray(.08));
    for(int i=0;i<3;i++)BTGradient(NSMakeRect(a-1,21+i*(h-67)*.5,8,25),2,BTGray(.46),BTGray(.08));
}
- (void)drawTray {
    CGFloat a=NSWidth(self.bounds),h=NSHeight(self.bounds);
    NSRect tray=NSMakeRect(0,4,a-1,h-5);
    BTGradient(tray,8,BTGray(.22),BTGray(.065));BTRim(tray,8,BTGray(.4),1);
    CGFloat d=MIN(a-20,h-22),cx=NSMidX(tray),cy=NSMidY(tray);
    NSRect disc=NSMakeRect(cx-d/2,cy-d/2,d,d);
    BTRim(NSInsetRect(tray,4,4),6,BTGlass(0,.55),1);
    BTRim(NSInsetRect(tray,5,5),5,BTGlass(1,.12),1);
    BTFill(NSInsetRect(disc,-5,-5),d,BTGray(.025));
    [NSGraphicsContext saveGraphicsState];[[NSBezierPath bezierPathWithOvalInRect:disc] addClip];
    BTGradient(disc,0,GColor(0x293958),GColor(0x0c101d));
    // Use diffused jacket colours on the label so large thumbnail text never
    // repeats in fragments around the disc hub.
    if(self.art){
        if(!self.margins)self.margins=DVDMargins(self.art);
        [self.margins drawInRect:disc fromRect:NSMakeRect(0,32,64,30) operation:NSCompositingOperationSourceOver fraction:.26 respectFlipped:YES hints:nil];
    }
    for(int i=0;i<360;i++){
        CGFloat theta=i*M_PI/180;
        NSBezierPath *ray=[NSBezierPath bezierPath];
        [ray moveToPoint:NSMakePoint(cx,cy)];
        [ray lineToPoint:NSMakePoint(cx+d*cos(theta),cy+d*sin(theta))];
        [ray lineToPoint:NSMakePoint(cx+d*cos(theta+.019),cy+d*sin(theta+.019))];
        [[NSColor colorWithHue:(i%60)/60. saturation:.64 brightness:1 alpha:.035+.42*pow(fabs(cos(theta-.57)),42)] setFill];[ray fill];
    }
    [NSGraphicsContext restoreGraphicsState];
    BTRim(disc,d,GColor(0xccc8b9),2);BTRim(NSInsetRect(disc,5,5),d,BTGlass(1,.3),1);
    for(int ring=0;ring<5;ring++)BTRim(NSInsetRect(disc,8+ring*1.4,8+ring*1.4),d,BTGlass(1,.09),.5);
    CGFloat typeSize=MIN(20,d*.061);
    DVDType(string(self.video[@"channel"]),NSMakeRect(cx-d*.32,cy-d*.32,d*.64,typeSize*2.4),@"Georgia-Italic",typeSize,GColor(0xffeed2));
    DVDType(GTime(self.video),NSMakeRect(cx-50,cy+d*.304,100,18),@"Menlo",12,GColor(0xffefd5));
    for(int j=0;j<4;j++)BTFill(NSMakeRect(cx-31+3*j,cy-31+3*j,62-6*j,62-6*j),32,BTGray(j%2?.13:.69));
    BTGradient(NSMakeRect(cx-20,cy-20,40,40),20,red(),GColor(0x790806));
    BTGradient(NSMakeRect(cx-15,cy-18,30,14),7,BTGlass(1,.4),BTGlass(1,0));
    BTPlayMark(NSMakePoint(cx,cy),16,NSColor.whiteColor);
    BTFill(NSMakeRect(cx-48,cy+39,96,24),11,BTGlass(0,.73));
    DVDType(@"Play video",NSMakeRect(cx-48,cy+42,96,19),@"HelveticaNeue-Bold",13,NSColor.whiteColor);
}
@end
