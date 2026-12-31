// Linked into the disposable test adapter by eval/check.sh.
#import <assert.h>
void bt_test_Guide(void) {
    @autoreleasepool{
    for(NSString *event in @[@"guide",@"systemPicture",@"focus",@"save",@"back",@"topics",@"account",
        @"submit",@"browse",@"picture",@"play",@"mute",@"full",@"move",@"timeline",@"background",
        @"details",@"audio",@"quality",@"author",@"step",@"list",@"edit",@"add",@"restore",@"tab",
        @"preview",@"channel",@"choose",@"selectVideo",@"favorite",@"follow",@"page"])
        assert([Tube instancesRespondToSelector:BTSelector(event)]);
    for(NSString *event in @[@"closeInspector",@"visitChannel",@"retryComments"])
        assert([BTVideoInspector instancesRespondToSelector:BTSelector(event)]);
    assert([BTSubtitles instancesRespondToSelector:BTSelector(@"captions")]);
    assert(BTSelector(@"preview")==@selector(feature:) && BTSelector(@"play")==@selector(togglePlayback:));
    assert(BTSelector(@"selectVideo")==@selector(pick:) && BTSelector(@"author")==@selector(visitAuthor:));
    NSDictionary *pick=@{@"id":@"00000000001",@"channel":@"A",@"channel_id":@"UC1"};
    NSDictionary *recent=@{@"id":@"00000000002",@"view_count":@900};
    NSArray *sources=@[@[pick,recent],@[],@[pick,recent]];
    NSDictionary *shelf=BTValues(bt_shelves,@{@"rows":sources,@"layout":@{
        @"request":@{@"titles":@[@"A",@"Empty",@"B"],@"depth":@1,@"section":@0,
                     @"channel":@"",@"terms":@"",@"caption":@""},
        @"finished":@[@YES,@NO,@YES],@"message":@"",@"width":@900,@"height":@600}},YES);
    NSArray *handles=BTBindRows(sources,shelf[@"queue"]);
    assert(handles.count==3 && handles[0]==pick && handles[1]==recent && handles[2]==recent);
    assert([shelf[@"groups"][2][@"placeholder"] boolValue]);
    NSDictionary *opening=BTValues(bt_open_video,@{
        @"id":pick[@"id"],@"previous":@[],@"browser":BTQueueIDs(handles),@"station":@[],@"state":@{},
        @"context":@{@"browsing":@YES,@"has_queue":@NO,@"current_live":@NO,@"next_live":@NO,
                     @"background":@NO,@"system_active":@NO,@"has_controller":@NO,@"floating":@NO}
    },NO);
    assert([opening[@"queue"][@"ids"] isEqual:BTQueueIDs(handles)]);
    NSDictionary *other=@{@"id":@"00000000003",@"channel_id":@"UC2",@"view_count":@9999};
    NSDictionary *popular=@{@"id":@"00000000004",@"view_count":@800};
    NSDictionary *unknown=@{@"id":@"00000000005",@"view_count":NSNull.null};
    NSDictionary *lower=@{@"id":@"00000000006",@"view_count":@25};
    NSDictionary *arrival=BTValues(bt_complete,@{@"progress":@{@"tab":@0,@"token":@7,
        @"finished":@[@YES,@YES,@NO]},@"token":@7,@"current":@7,@"count":@2,@"index":@2},NO);
    NSDictionary *leave=BTValues(bt_page_event,@{@"progress":arrival[@"progress"],@"action":@"load",
        @"target":@3,@"current":@7,@"capture":@YES,@"populated":@YES,@"search":@"Space"},NO);
    NSDictionary *back=BTValues(bt_page_event,@{@"history":leave[@"snapshot"][@"history"],@"action":@"back",
        @"current":@8,@"target":@0,@"progress":leave[@"page"][0][@"progress"]},NO);
    NSArray *preview=back[@"page"][0][@"progress"][@"preview"];
    assert(preview.count==1 && [preview[0][@"group"] integerValue]==2);
    assert(BTBindRows(@[@[recent],@[],@[pick,recent]],preview).firstObject==pick);
    NSArray *result=guidePrograms(pick,@[pick,other,recent,recent,unknown,lower,popular]);
    assert(result.count==3 && [result[1][@"id"] isEqual:recent[@"id"]]);
    assert([result[2][@"id"] isEqual:popular[@"id"]] && [result[2][@"channel"] isEqual:@"A"]);
    assert(guidePrograms(pick,@[]).count==1);
    NSArray *missing=@[recent,unknown];
    assert(guidePrograms(pick,missing).count==2);
    assert([GTime(@{@"duration":@3671}) isEqual:@"1:01:11"]);
    GuideCell *cell=[GuideCell new];
    cell.item=@{@"live_status":@"is_live"};
    assert([cell.runtime isEqual:@"LIVE"]);
    cell.item=@{@"duration":@65};
    assert([cell.runtime isEqual:@"1:05"]);
    cell.item=nil;
    assert(!cell.runtime.length);
    puts("Guide selection and duration tests passed");
}}
