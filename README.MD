# C Audio Programming Experiments

- [x]: render a sinewave with win32 Core Audio API
- [ ]: load and play `.wav` file
- [ ]: threading
- [ ]: record audio
- [ ]: play multiple audio files

## commands:

activating VS BuildTools: `"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"`

compiling on windows: `cl audio.c ole32.lib winmm.lib && audio.exe`

finding GUID from registry: `reg query HKCR\CLSID /s /f "MMDeviceEnumerator"`
