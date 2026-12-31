// AppKit drawing in flipped coordinates. All media and navigation targets remain NSButtons.
#pragma once
#import <Cocoa/Cocoa.h>

static SEL BTSelector(NSString *event) {
    NSData *key=[event dataUsingEncoding:NSUTF8StringEncoding];
    uint8_t name[64];
    size_t n=bt_selector(key.bytes,key.length,name,sizeof name);
    NSCAssert(n && n<=sizeof name,@"Unbound control event %@",event);
    if(!n || n>sizeof name)return NULL;
    return NSSelectorFromString([[NSString alloc] initWithBytes:name length:n encoding:NSUTF8StringEncoding]);
}

static NSAppearance *BTAppearance(NSNumber *dark) {
    return [NSAppearance appearanceNamed:dark.boolValue ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
}
static NSFontWeight BTFontWeight(int index) {
    const NSFontWeight weights[]={NSFontWeightRegular,NSFontWeightMedium,NSFontWeightSemibold,NSFontWeightBold};
    return weights[index];
}
static NSTextField *label(CGFloat size, int weight) {
    NSTextField *v = [NSTextField labelWithString:@""];
    v.font = [NSFont systemFontOfSize:size weight:BTFontWeight(weight)];
    v.lineBreakMode = NSLineBreakByTruncatingTail;
    [v setContentCompressionResistancePriority:200 forOrientation:NSLayoutConstraintOrientationHorizontal];
    return v;
}
static NSColor *BTGlass(CGFloat v, CGFloat alpha) { return [NSColor colorWithWhite:v alpha:alpha]; }
static NSColor *BTColor(double token, double alpha) {
    double v[3];
    switch(bt_color(token,alpha,v,3)){
        case 1: return NSColor.secondaryLabelColor;
        case 4: return NSColor.labelColor;
        case 2: return BTGlass(v[0],v[1]);
        case 3: return [NSColor colorWithRed:v[0] green:v[1] blue:v[2] alpha:1];
        default: return NSColor.whiteColor;
    }
}
static AVLayerVideoGravity BTVideoGravity(void) {
    return [playerStyle[@"videoScale"] isEqual:@"fill"] ? AVLayerVideoGravityResizeAspectFill : AVLayerVideoGravityResizeAspect;
}
static NSColor *BTBackdrop(CGFloat alpha) {
    return BTColor([playerStyle[@"backdrop"] doubleValue],alpha);
}
static NSBezierPath *BTShape(NSRect r,CGFloat radius) {
    return [NSBezierPath bezierPathWithRoundedRect:r xRadius:radius yRadius:radius];
}
static void BTFill(NSRect r,CGFloat radius,NSColor *color) {
    [color setFill]; [BTShape(r,radius) fill];
}
static void BTRim(NSRect r,CGFloat radius,NSColor *color,CGFloat width) {
    NSBezierPath *edge=BTShape(NSInsetRect(r,width/2,width/2),MAX(0,radius-width/2));
    [color setStroke]; edge.lineWidth=width; [edge stroke];
}
static void BTGradient(NSRect r,CGFloat radius, NSColor *top,NSColor *bottom) {
    [NSGraphicsContext saveGraphicsState];
    [BTShape(r,radius) addClip];
    NSGradient *gradient=[[NSGradient alloc] initWithStartingColor:top endingColor:bottom];
    [gradient drawFromPoint:NSMakePoint(NSMidX(r),NSMinY(r)) toPoint:NSMakePoint(NSMidX(r),NSMaxY(r)) options:0];
    [NSGraphicsContext restoreGraphicsState];
}
@interface Canvas : NSView
@end
@implementation Canvas
- (BOOL)isFlipped {return YES;}
@end
@interface BTControl:NSButton
@property(nonatomic,strong) NSTrackingArea *tracking;
@property(nonatomic) BOOL hover;
@end
@implementation BTControl
- (BOOL)isFlipped {return YES;}
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if(_tracking)[self removeTrackingArea:_tracking];
    _tracking=[[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingInVisibleRect|NSTrackingActiveInKeyWindow|NSTrackingMouseEnteredAndExited owner:self userInfo:nil];
    [self addTrackingArea:_tracking];
}
- (void)mouseEntered:(NSEvent *)e {_hover=YES;self.needsDisplay=YES;}
- (void)mouseExited:(NSEvent *)e {_hover=NO;self.needsDisplay=YES;}
- (void)resetCursorRects {if(self.enabled)[self addCursorRect:self.bounds cursor:NSCursor.pointingHandCursor];}
@end
static void BTDrawChrome(NSRect, NSUInteger, NSString *);
static void BTDrawCommands(const double *, NSUInteger, NSString *, NSString *);
@interface ClassicKey:BTControl
@property(copy) NSString *symbol;
@property NSInteger styleRole;
@property(strong) NSDictionary *video;
@property BOOL compact, alternateGlyph, guide;
@property(copy) NSDictionary *command;
@end
@implementation ClassicKey
- (void)drawRect:(NSRect)dirty {
    NSSize size=_guide ? [self.title sizeWithAttributes:@{NSFontAttributeName:self.font}] : NSZeroSize;
    double commands[100];
    NSUInteger count=bt_button(NSWidth(self.bounds),NSHeight(self.bounds),_styleRole,self.tag,
        _guide,_command!=nil,[_command[@"toggle"] boolValue],[_command[@"primary"] boolValue],_compact,
        self.state!=0,self.highlighted,self.hover,self.enabled,self.window.firstResponder==self && self.window.keyWindow,
        size.width,size.height,commands,100);
    BTDrawCommands(commands,count,self.title,_command[@"symbols"][_alternateGlyph] ?: _symbol);
    if(!_guide)return;
    [NSGraphicsContext saveGraphicsState];
    NSRectClip(NSMakeRect(commands[91],commands[92],commands[93],commands[94]));
    [self.title drawAtPoint:NSMakePoint(commands[95],commands[97]) withAttributes:@{
        NSFontAttributeName:self.font,NSForegroundColorAttributeName:BTColor(commands[96],1)}];
    [NSGraphicsContext restoreGraphicsState];
}
@end
static NSDictionary *BTLabels(NSView *, NSArray *, const double *);
static NSDictionary *BTButtons(NSView *parent, NSArray *specs, id target, const double *layout) {
    NSMutableDictionary *buttons=[NSMutableDictionary dictionary];
    for(NSDictionary *spec in specs){
        NSString *name=spec[@"action"];
        NSRect frame=layout ? BTFrame(layout,[spec[@"slot"] integerValue]) : NSZeroRect;
        ClassicKey *key=[[ClassicKey alloc] initWithFrame:frame];
        key.title=spec[@"title"];key.target=target;key.action=BTSelector(spec[@"event"]);
        key.bordered=NO;key.tag=[spec[@"tag"] integerValue];key.enabled=[spec[@"enabled"] boolValue];
        key.guide=YES;key.command=spec;
        if([spec[@"toggle"] boolValue])[key setButtonType:NSButtonTypePushOnPushOff];
        NSFontWeight font=BTFontWeight([spec[@"weight"] intValue]);
        key.font=[NSFont systemFontOfSize:[spec[@"size"] doubleValue] weight:font];
        if([spec[@"tooltip"] length])key.toolTip=spec[@"tooltip"];
        if([spec[@"hint"] length])[key setAccessibilityLabel:spec[@"hint"]];
        [parent addSubview:key];buttons[name]=key;
    }
    return buttons;
}
static NSTextField *textAt(NSView *parent,NSString *s,CGFloat size,NSRect frame,int weight) {
    NSTextField *v=label(size,weight);v.stringValue=s;v.frame=frame;[parent addSubview:v];return v;
}

@protocol BTArtwork <NSObject>
@property(nonatomic,strong) NSImage *art;
@property(nonatomic,weak) id artBinding;
@end

@interface Tile:BTControl <BTArtwork>
@property(nonatomic,strong) NSDictionary *video;
@property(nonatomic,strong) NSImage *art;
@property(nonatomic,weak) id artBinding;
@end
@implementation Tile
@end
