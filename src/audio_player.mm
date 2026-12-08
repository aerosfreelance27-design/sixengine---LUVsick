#import <AVFoundation/AVFoundation.h>

#include "audio_player.h"

#include <iostream>

namespace {
AVAudioPlayer* background_player = nil;
}

bool StartBackgroundAudio(const std::string& file_path, bool loop) {
    @autoreleasepool {
        StopBackgroundAudio();

        NSString* path = [[NSString alloc] initWithBytes:file_path.data()
                                                  length:file_path.size()
                                                encoding:NSUTF8StringEncoding];
        if (path == nil) {
            std::cerr << "Could not decode the background audio path as UTF-8." << std::endl;
            return false;
        }

        NSURL* url = [NSURL fileURLWithPath:path];
        [path release];

        NSError* error = nil;
        background_player = [[AVAudioPlayer alloc] initWithContentsOfURL:url error:&error];
        if (background_player == nil) {
            const char* message = error == nil ? "Unknown AVFoundation error"
                                               : [[error localizedDescription] UTF8String];
            std::cerr << "Could not load background audio: " << message << std::endl;
            return false;
        }

        background_player.numberOfLoops = loop ? -1 : 0;
        [background_player prepareToPlay];
        if (![background_player play]) {
            std::cerr << "AVFoundation could not start background audio playback." << std::endl;
            [background_player release];
            background_player = nil;
            return false;
        }
        return true;
    }
}

void StopBackgroundAudio() {
    @autoreleasepool {
        if (background_player != nil) {
            [background_player stop];
            [background_player release];
            background_player = nil;
        }
    }
}
