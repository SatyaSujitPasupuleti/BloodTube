# Classic BloodTube

Classic.h draws the blue navigation bar, tab strip, white rows and separate AppKit buttons. Each video has an uncropped 16∶9 thumbnail, duration, title, creator and available view count. The star toggles Favorites and the blue disclosure button opens the channel. Both have tooltips and accessible labels.

ClassicController.h restores list positions using an in-memory navigation stack. Featured remembers completed results until refresh or a topic change. Subscriptions, Favorites and History refresh from the local library when restored. The older DVD templates are excluded from the classic build.
