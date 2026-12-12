Releasing
=========

A release is made by pushing a version tag. GitHub Actions then builds Windows, Linux (which also
runs on the Steam Deck) and Android, and publishes them on the Releases page:

- `MicroMan-<version>-windows-x64.zip`
- `MicroMan-<version>-linux-x64.tar.gz`
- `MicroMan-<version>-android.apk`

Each desktop download has the program, `START-HERE.txt` (where the game files go), an empty
`gamefiles` folder, the README and the licenses. The game's own files are never included.

The version
-----------

`VERSION` holds it, and only it: the program shows it (Port Settings, About), the APK's
`versionName` is it, and its `versionCode` is made from it (1.2.3 is 10203). Android, and
Obtainium, take a higher `versionCode` as an update, so every release needs a higher version.

To release:

1. Put the new version in `VERSION` (for example `0.2.0`), add a `## 0.2.0` section at the top of
   `CHANGELOG.md`, and commit both on `main`. The release notes are that section.
2. Tag that commit `v` and the version, and push the tag:

   ```
   git checkout main
   git pull
   git tag v0.2.0
   git push origin v0.2.0
   ```

The release job stops if the tag doesn't match `VERSION` or `CHANGELOG.md` has no section for it.

The Android signing key
-----------------------

Android installs an update only if it is signed with the same key as the app already installed.
Releases are signed with one key, kept as secrets of the repository; builds that are not releases
are signed with Android's debug key, which differs from machine to machine.

Making the key (once): Java's `keytool` makes it (it comes with any JDK, and with Android Studio
in `C:\Program Files\Android\Android Studio\jbr\bin`). It asks for a password: use a long one.
The key's password is the keystore's.

```
keytool -genkeypair -v -keystore microman-release.jks -alias microman -keyalg RSA -keysize 4096 -validity 10000 -dname "CN=wootbeer"
```

Keep `microman-release.jks` out of the repository (`.gitignore` refuses `*.jks`), and keep a copy of
it and its password somewhere safe. If it is lost, no later release can update an installed app:
everyone would have to uninstall it (losing their saves) and install again.

The secrets: on GitHub, the repository's Settings, Secrets and variables, Actions, New repository
secret, four times:

| Secret | Value |
|---|---|
| `MICROMAN_KEYSTORE_BASE64` | the keystore file in base64 (below) |
| `MICROMAN_KEYSTORE_PASSWORD` | the password |
| `MICROMAN_KEY_ALIAS` | `microman` |
| `MICROMAN_KEY_PASSWORD` | the password again |

The file in base64, on Windows (it goes to the clipboard):

```
[Convert]::ToBase64String([IO.File]::ReadAllBytes("microman-release.jks")) | Set-Clipboard
```

On Linux or macOS: `base64 -w0 microman-release.jks` (macOS: `base64 -i microman-release.jks`).

A version tag whose build cannot find `MICROMAN_KEYSTORE_BASE64` fails rather than publish an APK
signed with the debug key.

To sign a build on your own machine with the release key, set `MICROMAN_KEYSTORE` to the
keystore's path and the three other variables above, then `./gradlew assembleRelease`.

Obtainium
---------

In Obtainium, add the app with the repository's address,
`https://github.com/wootbeer/micromandecomp`. It finds the APK in each release, and offers each new
release as an update.
