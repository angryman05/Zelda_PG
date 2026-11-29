# Muzica de fundal

Se pun aici fișiere **.mp3**: aplicația le redă în ordine alfabetică, una după alta, în buclă.

| Tastă | Acțiune |
|---|---|
| 9 | piesa anterioară |
| 0 | piesa următoare |
| F1 | muzica on / off (mute) |

Fișierele mp3 **nu sunt incluse în repository** (drepturi de autor) — sunt ignorate de `.gitignore`. Dacă folderul e gol, aplicația merge normal și arată o iconiță de difuzor tăiat în colțul din dreapta jos.

Redarea se face prin Windows MCI (`mciSendString`, din `winmm.lib`), vezi `MusicPlayer.hpp`.
