#include "MusicPlayer.hpp"

// windows.h only here (not in main.cpp): it defines macros such as DrawText that would
// rename functions of other classes
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#include <algorithm>
#include <iostream>

namespace gps {

    // the volume of the music, 0 .. 1000 (MCI scale): quiet, it is background music
    static const int MUSIC_VOLUME = 350;

    // All the Windows functions are the Unicode ("W") versions, with wide strings: file
    // names often contain characters outside ASCII (e.g. the full-width colon and slash
    // that downloaders put instead of ':' and '/'). The ANSI ("A") versions turn them into
    // '?', the path becomes wrong and MCI cannot open the file.

    // sends one MCI command; the answer (for "status" commands) is returned as text.
    // A failed command prints the error in the console
    static std::wstring mci(const std::wstring& command) {
        wchar_t answer[128] = L"";
        MCIERROR error = mciSendStringW(command.c_str(), answer, 128, NULL);
        if (error != 0) {
            wchar_t message[256] = L"";
            mciGetErrorStringW(error, message, 256);
            std::wcerr << L"MCI error: " << message << L"  (command: " << command << L")" << std::endl;
        }
        return answer;
    }

    void MusicPlayer::Load(const std::string& folder) {
        std::wstring wfolder(folder.begin(), folder.end());   // "music/" is plain ASCII

        // all the *.mp3 files of the folder
        WIN32_FIND_DATAW file;
        HANDLE search = FindFirstFileW((wfolder + L"*.mp3").c_str(), &file);
        if (search != INVALID_HANDLE_VALUE) {
            do {
                // MCI needs the full path (and quotes, because of the spaces)
                wchar_t fullPath[MAX_PATH];
                GetFullPathNameW((wfolder + file.cFileName).c_str(), MAX_PATH, fullPath, NULL);
                tracks.push_back(fullPath);
            } while (FindNextFileW(search, &file));
            FindClose(search);
        }
        std::sort(tracks.begin(), tracks.end());
        std::cout << "Music: " << tracks.size() << " track(s) in " << folder << std::endl;

        if (!tracks.empty())
            Play(0);
    }

    void MusicPlayer::Play(int index) {
        Close();
        if (tracks.empty())
            return;
        // wrap around: after the last track comes the first one, and the other way round
        current = (index % (int)tracks.size() + (int)tracks.size()) % (int)tracks.size();
        std::cout << "Music: playing " << CurrentName() << std::endl;

        // "mpegvideo" = the DirectShow device of Windows, which can decode mp3
        mci(L"open \"" + tracks[current] + L"\" type mpegvideo alias bgm");
        open = true;
        mci(L"setaudio bgm volume to " + std::to_wstring(MUSIC_VOLUME));
        if (muted)
            mci(L"setaudio bgm off");
        mci(L"play bgm");
    }

    void MusicPlayer::Close() {
        if (open)
            mci(L"close bgm");
        open = false;
    }

    void MusicPlayer::Update(double now) {
        // asking Windows every frame is useless: twice per second is enough to notice
        // that a track has ended
        if (!open || now - lastCheck < 0.5)
            return;
        lastCheck = now;
        if (mci(L"status bgm mode") == L"stopped")
            Next();
    }

    void MusicPlayer::Next() {
        Play(current + 1);
    }

    void MusicPlayer::Previous() {
        Play(current - 1);
    }

    void MusicPlayer::ToggleMute() {
        muted = !muted;
        // the track keeps playing in silence, so unmuting continues from the same moment
        if (open)
            mci(muted ? L"setaudio bgm off" : L"setaudio bgm on");
    }

    std::string MusicPlayer::CurrentName() const {
        if (current < 0 || current >= (int)tracks.size())
            return "";
        std::wstring name = tracks[current];
        size_t slash = name.find_last_of(L"\\/");
        if (slash != std::wstring::npos)
            name = name.substr(slash + 1);
        size_t dot = name.find_last_of(L'.');
        if (dot != std::wstring::npos)
            name = name.substr(0, dot);

        // the on-screen font is ASCII only: full-width characters (U+FF01 .. U+FF5E) become
        // their normal version, the big slash U+29F8 becomes '/', anything else '?'
        std::string ascii;
        for (wchar_t c : name) {
            if (c < 128)                      ascii += (char)c;
            else if (c >= 0xFF01 && c <= 0xFF5E) ascii += (char)(c - 0xFEE0);
            else if (c == 0x29F8)             ascii += '/';
            else                              ascii += '?';
        }
        return ascii;
    }

    MusicPlayer::~MusicPlayer() {
        Close();
    }
}
