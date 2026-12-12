# Building

Needs CMake 3.16+ and a C and C++ compiler. SDL2 is used from the system if CMake finds it,
otherwise it's downloaded and built in.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Options:
- `-DMICROMAN_BUNDLE_SDL2=ON` always builds SDL2 in (the release builds do this)
- `-DMICROMAN_TESTS=ON` adds the tests (`ctest --test-dir build`)

## Windows
Visual Studio 2019 or newer (open the folder, or use the commands above), or MinGW. The exe needs
no Visual C++ Redistributable or MinGW DLLs.

To cross-build the exe on Linux:
```
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake
cmake --build build-win
```

## Linux
```
sudo apt install build-essential cmake libsdl2-dev
```
Then the commands above.

## Steam Deck
Build in the Steam Runtime so it runs on SteamOS and any distro from 2020 on:
```
docker run --rm -v "$PWD":/src -w /src registry.gitlab.steamos.cloud/steamrt/sniper/sdk \
  sh -c 'cmake -S . -B build-deck -DCMAKE_BUILD_TYPE=Release -DMICROMAN_BUNDLE_SDL2=ON && cmake --build build-deck'
```
Copy `microman` and the game files to the Deck and add it to Steam as a non-Steam game. It starts
full screen with the controls set up for the Deck.

## Android
Needs the Android SDK with NDK 26.3 and CMake 3.22.1 (Android Studio installs them if you open the
`android` folder).
```
cd android
./gradlew assembleRelease
```
The APK is `android/app/build/outputs/apk/release/app-release.apk`. It's signed with the debug key
unless you give it the release key (see [docs/RELEASING.md](docs/RELEASING.md)).

## Gamepads SDL doesn't know
Put a `gamecontrollerdb.txt` ([community list](https://github.com/mdqinc/SDL_GameControllerDB))
with the game files, or set `SDL_GAMECONTROLLERCONFIG`.

## GitHub Actions
Every push is built for Windows, Linux and Android; the programs are under the run's Artifacts.
A version tag makes a release, see [docs/RELEASING.md](docs/RELEASING.md).
