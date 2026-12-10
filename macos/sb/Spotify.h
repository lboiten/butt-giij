// GIIJ: kleine ScriptingBridge-header voor de Mac-build (normaal gemaakt met sdef | sdp,
// wat Xcode vereist). Bevat alleen wat src/CurrentTrackOSX.m gebruikt.
#import <AppKit/AppKit.h>
#import <ScriptingBridge/ScriptingBridge.h>

typedef enum SpotifyEPlS : AEKeyword {
    SpotifyEPlSStopped = 'kPSS',
    SpotifyEPlSPlaying = 'kPSP',
    SpotifyEPlSPaused = 'kPSp'
} SpotifyEPlS;

@interface SpotifyTrack : SBObject
@property (copy, readonly) NSString *name;
@property (copy, readonly) NSString *artist;
@end

@interface SpotifyApplication : SBApplication
@property (copy, readonly) SpotifyTrack *currentTrack;
@property (readonly) SpotifyEPlS playerState;
@end
