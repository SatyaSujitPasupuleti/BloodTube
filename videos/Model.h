#pragma once

// Transfer only value data. No native objects escape their owning thread.
static id BTDecode(NSUInteger inputSize, uint64_t (^encode)(uint8_t *, size_t)) {
    // Watch replies retain most of the input. Avoid running the extractor
    // projection twice while keeping speculative allocation bounded.
    NSUInteger capacity = MIN(inputSize,1024*1024) + 4096;
    NSMutableData *result = [NSMutableData dataWithLength:capacity];
    uint64_t size = encode(result.mutableBytes, result.length);
    if (!size || size > 64*1024*1024) return nil;
    if (size > result.length) {
        result.length = size;
        if (encode(result.mutableBytes, size) != size) return nil;
    }
    result.length = size;
    return [NSJSONSerialization JSONObjectWithData:result options:0 error:nil];
}
static id BTModel(BTTransform transform, NSData *input, BOOL flag) {
    if (!input.length) return nil;
    return BTDecode(input.length,^(uint8_t *out, size_t length) {
        return transform(input.bytes,input.length,flag,out,length);
    });
}
static id BTValues(BTTransform transform, id values, BOOL flag) {
    return BTModel(transform,[NSJSONSerialization dataWithJSONObject:values options:0 error:nil],flag);
}

static NSDictionary *BTFeeds(NSArray *base, NSString *text, BOOL television) {
    return BTValues(bt_feeds, @{@"base":base ?: @[], @"text":text ?: @""}, television);
}

static NSRect BTFrame(const double *frames, NSUInteger slot) {
    const double *r = frames + slot*4;
    return NSMakeRect(r[0],r[1],r[2],r[3]);
}

static NSRect BTBounds(NSArray<NSNumber *> *r) {
    if (r.count != 4) return NSZeroRect;
    return NSMakeRect(r[0].doubleValue,r[1].doubleValue,r[2].doubleValue,r[3].doubleValue);
}

// Bind the ordered Blood projection once, independently of view creation.
static NSArray *BTBindRows(NSArray *groups, NSArray *slots) {
    NSMutableArray *handles=[NSMutableArray arrayWithCapacity:slots.count];
    for(NSDictionary *slot in slots)
        [handles addObject:groups[[slot[@"group"] unsignedIntegerValue]][[slot[@"row"] unsignedIntegerValue]]];
    return handles;
}

static NSArray *BTQueueIDs(NSArray *items) {
    NSMutableArray *ids = [NSMutableArray arrayWithCapacity:items.count];
    for (NSDictionary *item in items) [ids addObject:string(item[@"id"])];
    return ids;
}
