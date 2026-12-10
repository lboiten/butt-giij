// GIIJ: kleine ScriptingBridge-header voor de Mac-build (normaal gemaakt met sdef | sdp,
// wat Xcode vereist). Bevat alleen wat src/CurrentTrackOSX.m gebruikt.
#import <AppKit/AppKit.h>
#import <ScriptingBridge/ScriptingBridge.h>

@interface VOXApplication : SBApplication
@property (readonly) NSInteger playerState;
@property (copy, readonly) NSString *artist;
@property (copy, readonly) NSString *track;
@end
