#pragma once
// Use the platform URL parser before handing a canonical address to either
// decoder. Only the two validated fields are used as media sources.
static NSURL *BTMediaURL(id raw, BOOL caption) {
    NSURL *url = [NSURL URLWithString:string(raw)];
    NSData *scheme = [url.scheme dataUsingEncoding:NSUTF8StringEncoding];
    NSData *host = [url.host.lowercaseString dataUsingEncoding:NSUTF8StringEncoding];
    if (!scheme.length || !host.length) return nil;
    return bt_playback_address(scheme.bytes,scheme.length,host.bytes,host.length,url.user || url.password,caption) ? url : nil;
}

static NSDictionary *BTSourceFields(void) {
    static NSDictionary *fields;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        fields=BTDecode(0,^(uint8_t *out,size_t length){return bt_source_fields(out,length);});
    });
    return fields;
}

static NSDictionary *BTMediaPlan(NSDictionary *metadata, BOOL direct) {
    NSArray *formats=[metadata[@"formats"] isKindOfClass:NSArray.class] ? metadata[@"formats"] : @[];
    return BTValues(bt_media,@{@"formats":formats,@"language":string(metadata[@"language"])},direct);
}
