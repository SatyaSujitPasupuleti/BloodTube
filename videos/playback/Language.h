#pragma once

@interface BTAudioMenu : NSPopUpButton
@property(nonatomic,readonly) NSString *preference;
@property(nonatomic,copy) NSDictionary *audioState,*media;
@property(nonatomic,weak) AVPlayerItem *item;
@property(nonatomic,strong) AVMediaSelectionGroup *group;
@property(nonatomic,readonly) NSDictionary *direct;
@end

// Install the native popup action before binding each platform object.
static void BTBindOptions(NSPopUpButton *menu, NSDictionary *plan, NSArray *objects) {
    [menu removeAllItems];
    for (NSDictionary *entry in plan[@"items"]) {
        [menu addItemWithTitle:entry[@"title"]];
        NSInteger index = [entry[@"source"] integerValue];
        if (index >= 0) menu.lastItem.representedObject = objects[index];
        menu.lastItem.tag = [entry[@"tag"] integerValue];
    }
    menu.enabled = [plan[@"enabled"] boolValue];
    if ([plan[@"hint"] length]) menu.toolTip = plan[@"hint"];
    [menu selectItemAtIndex:[plan[@"selected"] integerValue]];
}

@implementation BTAudioMenu
- (NSString *)preference { return _audioState[@"preferred"]; }
- (NSDictionary *)direct { return _media[@"dubs"]; }
- (NSDictionary *)audioEvent:(NSString *)event facts:(NSDictionary *)facts objects:(NSArray *)objects
                         item:(AVPlayerItem *)item group:(AVMediaSelectionGroup *)group {
    NSMutableDictionary *input=[facts mutableCopy];
    input[@"event"]=event;input[@"state"]=_audioState ?: @{};
    NSDictionary *update=BTValues(bt_soundtrack,input,NO);
    if(![update[@"accepted"] boolValue])return nil;
    _audioState=update[@"state"];
    for(NSString *op in update[@"commands"]){
        if([op isEqual:@"unbind"]){_item=nil;_group=nil;}
        else if([op isEqual:@"clearMedia"])_media=nil;
        else if([op isEqual:@"menu"])BTBindOptions(self,[update[@"menus"] firstObject],objects);
        else if([op isEqual:@"discover"]){_item=item;[self discover:item token:_audioState[@"generation"]];}
        else if([op isEqual:@"bind"])_group=group;
        else if([op isEqual:@"select"]){
            NSMenuItem *entry=[self itemAtIndex:[update[@"select"] integerValue]];
            [_item selectMediaOption:entry.representedObject inMediaSelectionGroup:_group];
        }else if([op isEqual:@"sync"])[self syncSelection];
    }
    return update;
}
- (void)reset {
    [self audioEvent:@"reset" facts:@{} objects:nil item:nil group:nil];
}
- (void)prepare:(NSDictionary *)plan { self.media=plan; }
- (BOOL)stageDirect {
    return [self audioEvent:@"stage" facts:@{@"index":@(self.indexOfSelectedItem)} objects:nil item:nil group:nil]!=nil;
}
- (void)commitDirect {
    [self audioEvent:@"commit" facts:@{} objects:nil item:nil group:nil];
}
- (NSDictionary *)decoder:(NSDictionary *)tracks height:(NSInteger)height position:(double)t muted:(BOOL)muted player:(AVPlayer *)player {
    return BTValues(bt_direct,@{@"tracks":tracks ?: @{},@"height":@(height),@"state":_audioState ?: @{},
        @"original":_media[@"original"] ?: @"",@"languages":_media[@"languages"] ?: @[],
        @"attached":@((BOOL)(player!=nil)),@"playerMuted":@(player.muted),
        @"dubs":self.direct ?: @{},@"position":@(t)},muted);
}
- (NSDictionary *)tracks:(NSDictionary *)track {
    NSInteger height=[track[@"height"] integerValue];
    return [self decoder:@{@(height).stringValue:track} height:height position:0 muted:NO player:nil];
}
- (void)showDirect {
    NSArray *tags=_media[@"languages"] ?: @[];
    NSMutableArray *names=[NSMutableArray array];
    for(NSString *tag in tags)
        [names addObject:[NSLocale.currentLocale localizedStringForLocaleIdentifier:tag] ?: tag];
    [self audioEvent:@"direct" facts:@{@"tags":tags,@"names":names,@"original":_media[@"original"] ?: @""} objects:tags item:nil group:nil];
}
- (void)syncSelection {
    if(!self.group || !self.item)return;
    AVMediaSelectionOption *active=[self.item.currentMediaSelection selectedMediaOptionInMediaSelectionGroup:self.group];
    // Selection can be unresolved until the first HLS segments arrive.
    NSInteger index=active ? [self.menu indexOfItemWithRepresentedObject:active] : -1;
    int64_t selection=bt_audio_checkmark(index,self.numberOfItems,self.indexOfSelectedItem);
    if(selection>=-1)[self selectItemAtIndex:selection];
}
- (void)loadItem:(AVPlayerItem *)item {
    [self audioEvent:@"load" facts:@{@"available":@((BOOL)(item!=nil))} objects:nil item:item group:nil];
}
- (void)discover:(AVPlayerItem *)item token:(NSNumber *)token {
    __weak BTAudioMenu *weak=self;
    [item.asset loadMediaSelectionGroupForMediaCharacteristic:AVMediaCharacteristicAudible completionHandler:^(AVMediaSelectionGroup *group,NSError *error){
        dispatch_async(dispatch_get_main_queue(),^{
            BTAudioMenu *menu=weak;
            NSArray *options=[AVMediaSelectionGroup playableMediaSelectionOptionsFromArray:group.options ?: @[]];
            NSMutableArray *tags=[NSMutableArray array];
            for(AVMediaSelectionOption *option in options)[tags addObject:option.extendedLanguageTag ?: @""];
            [menu audioEvent:@"loaded" facts:@{@"token":token,@"matches":@((BOOL)(menu.item==item)),
                @"available":@((BOOL)(group!=nil && !error)),@"tags":tags,@"names":[options valueForKey:@"displayName"]}
                objects:options item:item group:group];
        });
    }];
}
- (void)chooseAV {
    AVMediaSelectionOption *option=self.selectedItem.representedObject;
    [self audioEvent:@"choose" facts:@{@"index":@(self.indexOfSelectedItem),
        @"matches":@((BOOL)(self.item && option && [self.group.options containsObject:option]))} objects:nil item:nil group:nil];
}
@end
