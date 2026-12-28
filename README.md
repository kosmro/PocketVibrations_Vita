# Pocket Vibrations for PlayStation Vita · 1.00
### Built using AI Tools. I'm still learning this stuff, please raise Issue if you find something not right, or feel free to suggest features and improvements.

Native homebrew player · PKVB00001. This is a fresh installation with its own playlists, favourites, queue and settings.


## Install and listen

1. On a homebrew-enabled Vita, transfer PocketVibrations-1.00.vpk to ux0:download/ using VitaShell. Disconnect USB mode and select the package in VitaShell to install it.
2. Open Pocket Vibrations once to create ux0:data/PocketVibrations/Music/. Copy your own music into that folder. Nested folders work. For readable labels use Artist/Album/01 Track name.flac. The app also looks for accessible audio under ux0:music/.
3. Press SELECT in the library to rescan. Pick a track using the system confirm button. Playback follows the list you started from, so select a track in Queue to start that queue.

No music is bundled. Your original audio files are read only. The app stores favourites in ux0:data/PocketVibrations/stars.m3u and the ordered queue in ux0:data/PocketVibrations/queue.m3u. Entries are unique, absolute paths. Moving files can break saved entries. To move a track to the end of the queue, remove it and add it again through the Triangle menu.

## Settings

From Queue press Right. Choose Theme with Up or Down and use the system confirm button to cycle Aurora (default), Sunset, Lagoon and Amethyst. Changes apply immediately and save automatically in ux0:data/PocketVibrations/settings.txt.

Confirm on Equaliser opens ten stereo bands from 31 Hz to 16 kHz and a separate preamp. The EQ starts bypassed. Square toggles processing. Left and Right select a slider. Up and Down adjust by 1 dB within ±12 dB and enable the EQ. L and R cycle Custom, Flat, Bass, Vocal, Treble and Loudness. Changing a frequency copies the selected curve into Custom, replacing the last custom curve. The preamp applies across presets. Triangle resets the EQ. Back closes the editor.

The audio worker filters decoded stereo samples before metering and playback. Boosts may trigger peak limiting. Turn down Pre if loud sections sound compressed.

## Controls

Pocket Vibrations reads the Vita Enter button assignment at startup and on activation or resume. Confirm is Cross or Circle, and Back uses the other button. The legend follows the assignment. If the initial system read fails Pocket Vibrations defaults to Cross for confirm. SELECT still changes playback mode or scans the library.

| Button | Library | Now playing |
| --- | --- | --- |
| Left / Right | Change tab | Seek 10 seconds, hold to repeat |
| Up / Down | Move selection | Toggle full screen |
| L / R | Page | Previous / next, random in shuffle |
| Confirm | Open or play | Play / pause |
| Back | Go up one level or return to player | Exit full screen or browse library |
| Square | Toggle favourite | Toggle favourite |
| Triangle | Open queue and playlist menu | Cycle Artwork, Silk, Spectrum and PSP Retro LED |
| START | Play / pause | Play / pause |
| SELECT | Rescan | In order, repeat all, repeat one, shuffle |

Hold START while playing for display-off listening. Release START, then hold it again for about one second to wake. A short press during normal use pauses or resumes. While dark, Pocket Vibrations ignores its ordinary playback buttons. The system buttons still belong to the Vita. This is an app-level pocket control, without a passcode. Use the Vita volume buttons for level. Silk responds to energy and frequency bands, Spectrum shows 48 bands from a 1024-point FFT, and PSP Retro LED shows twelve audio frequency bands with cyan levels, amber peaks and a red top row. Shuffle picks a fresh random track at each skip and can revisit tracks. A decoding error stops playback. Press R to try the next track.

## Artists, albums and playlists

The six tabs are Artists, Albums, Playlists, Tracks, Queue and Settings. Use Left and Right to change tabs. Selecting an artist shows All followed by the albums. Choose an album to play only that artist’s tracks on that album. All combines that artist’s albums alphabetically, with each album ordered by disc and track. If the track number is missing, leading digits in the filename are used where possible. Back restores the row you selected at the previous level. The Albums tab groups by album and album artist, including compilations. Favourites is the first row of Playlists. Subfolder scanning continues.

From any library track press Triangle to add to the queue, create a playlist or toggle membership in any list. The Playlists tab also has a New playlist row. Name a list with the D-pad and Confirm, Square to erase, Triangle to save, Back to cancel. The underscore key inserts a space. In-app name entry uses uppercase Latin letters, digits, spaces and punctuation. For other names, use a UTF-8 .m3u filename in ux0:data/PocketVibrations/Playlists/. Files use one absolute Vita path per line. Only accessible, indexed tracks are retained. Pocket Vibrations rewrites playlists it edits in this simple format, so keep originals of imported files. Remove and add again to move a track to the end.

## Artwork and metadata

The library displays title, artist and album when present. Artwork view adds track number, year and genre. Pocket Vibrations reads ID3 and container tags with FFmpeg during scan. Non-ASCII titles, filenames and tags use HarfBuzz and Noto fallback fonts. Menus remain in English. Rare glyphs, emoji, bidirectional mixtures, legacy encodings and some script combinations may render imperfectly. A literal question mark already stored in a file cannot be recovered automatically. Missing tags fall back to the original filename and folder structure. The Tracks tab retains path order.

Embedded JPEG or PNG is preferred. Place cover.jpg, cover.jpeg, folder.jpg, cover.png or folder.png in an album folder for fallback. Use square art around 600 to 1000 px for fast loading. Artwork is centre cropped. The limits are 8 MiB compressed, 4096 pixels per dimension and 6.3 megapixels. Without an image Pocket Vibrations shows a graphic placeholder.

## Background playback

The Artwork screen indicates BGM if Pocket Vibrations obtained the system background music port, otherwise Foreground audio. When deactivated outside pocket mode Pocket Vibrations skips drawing, keeps audio on a worker thread and processes track transitions while scheduled. To test, play a track in BGM mode, tap PS to enter LiveArea, wait for the next song and return to Pocket Vibrations. Also test display-off separately with a long START press. Playback during OS suspension, full sleep, app closure or another game is not supported. LiveArea and display-off behaviour have not been confirmed on hardware.

## Compatibility and tests

Use local DRM-free MP3, WAV, FLAC, Ogg Vorbis, ADTS AAC (.aac) or AAC in .m4a. Mono or stereo, 8 to 192 kHz input, linear resampling to 48 kHz. ALAC, protected files, streaming and Opus are unsupported. ADTS duration and seeking may be approximate. Desktop checks with synthetic signals cover all six file types, seeking, tags and JPEG artwork in MP3 and M4A, folder artwork fallback, navigation and saved lists. The desktop run uses native FFmpeg libraries. It does not test Vita audio drivers, frame rate, controller input or physical installation.

## Build

The permissions report is in PERMISSIONS.md. Check the package locally with python3 check.py PocketVibrations-1.00.vpk.

On Linux set VITASDK to the hard-float SDK root, install GNU make, tar and xz, then run ./build.sh. It builds the included FFmpeg source on first use. Remove the generated ffmpeg-7.1.1 directory and object files for a clean build. Generated bitmap assets are bundled. To regenerate them run python assets.py /path/to/Lato-Bold.ttf with Pillow installed.

After building, ./test.sh uses Linux g++, FFmpeg 7 (libavformat.so.61, libavcodec.so.61, libavutil.so.59) the FFmpeg SVG decoder and libharfbuzz.so.0. It writes preview PNGs using sample data and a simulated BGM indicator.

## Third-party components

The source contains HarfBuzz 10.4.0 source under harfbuzz-10.4.0/src and its licence. Noto fonts are bundled with the OFL notices in fonts/. The fontmap is already generated. Optional fonts.py regeneration needs fontTools and the same Debian Noto core and CJK packages. stb_truetype uses its public domain option. All fonts are loaded from the app package.


FFmpeg 7.1.1 from https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz is linked under LGPL 2.1 or later. The complete upstream source archive, configuration, Pocket Vibrations sources and relink instructions are included. You may modify and relink Pocket Vibrations for your own use and reverse engineer it for debugging these changes. See FFmpeg-LICENSE.txt.

stb_image from https://github.com/nothings/stb is included under its public domain alternative.


dr_mp3, dr_flac and dr_wav from https://github.com/mackron/dr_libs and stb_vorbis from https://github.com/nothings/stb are included under their public domain alternatives. See vendor files for original notices and alternative licences. Bitmap glyphs use Lato Bold, SIL Open Font License, see Lato-LICENSE.txt.

To render the silent twelve-second 60 fps preview of Silk and PSP Retro LED from generated calibration data, run ./test.sh. Artwork is the default playback screen. Triangle cycles views without a popup. Up or Down toggles full screen.

