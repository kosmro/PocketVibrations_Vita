# Pocket Vibrations 1.00 permissions

The VPK contains one safe-mode executable, built using vita-make-fself -s. Run python3 check.py PocketVibrations-1.00.vpk to check archive integrity, the executable authority ID and imported libraries. See verified.txt for this build.

The player reads music, tags and cover images under ux0:music/ and ux0:data/PocketVibrations/Music/. It reads bundled fonts and writes playlists, favourites, queue and settings under ux0:data/PocketVibrations/. It does not migrate another application's data or modify your music.

It uses controller and system preferences, display, audio, application events and power functions for playback and screen-off mode. The linked runtime includes a networking import. The player has no online service, telemetry or streaming feature. Package inspection alone cannot predict every installer warning.
