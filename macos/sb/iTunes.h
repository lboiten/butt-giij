// GIIJ: kleine ScriptingBridge-header voor de Mac-build (normaal gemaakt met sdef | sdp,
// wat Xcode vereist). Bevat alleen wat src/CurrentTrackOSX.m gebruikt.
#import <AppKit/AppKit.h>
#import <ScriptingBridge/ScriptingBridge.h>

typedef enum iTunesEPlS : AEKeyword {
    iTunesEPlSStopped = 'kPSS',
    iTunesEPlSPlaying = 'kPSP',
    iTunesEPlSPaused = 'kPSp'
} iTunesEPlS;

@interface iTunesTrack : SBObject
@property (copy, readonly) NSString *name;
@property (copy, readonly) NSString *artist;
@end

@interface iTunesApplication : SBApplication
@property (copy, readonly) iTunesTrack *currentTrack;
@property (readonly) iTunesEPlS playerState;
@end
