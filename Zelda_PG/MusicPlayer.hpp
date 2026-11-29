//
//  MusicPlayer.hpp
//  Zelda_PG
//
//  Background music: plays the .mp3 files from a folder one after another (playlist),
//  with previous / next track and mute. The sound is played by Windows itself, through
//  MCI (Media Control Interface, mciSendString from winmm.lib): we send it text commands
//  such as "open <file> alias bgm", "play bgm", "status bgm mode", and Windows decodes and
//  plays the mp3 in the background - no audio library is needed.
//  (MCI exists only on Windows; the project is a Visual Studio / Windows project anyway.)
//

#ifndef MusicPlayer_hpp
#define MusicPlayer_hpp

#include <string>
#include <vector>

namespace gps {

    class MusicPlayer {

    public:
        // finds the .mp3 files of the folder (sorted by name) and starts the first one
        void Load(const std::string& folder);
        // to be called every frame: when a track ends, the next one starts
        void Update(double now);

        void Next();
        void Previous();
        void ToggleMute();

        bool IsMuted() const { return muted; }
        bool HasTracks() const { return !tracks.empty(); }
        // the name of the current track, without folder and extension
        std::string CurrentName() const;

        ~MusicPlayer();

    private:
        void Play(int index);
        void Close();

        std::vector<std::wstring> tracks;  // full paths (wide strings: Unicode file names)
        int current = -1;
        bool open = false;
        bool muted = false;
        double lastCheck = 0.0;
    };
}

#endif /* MusicPlayer_hpp */
