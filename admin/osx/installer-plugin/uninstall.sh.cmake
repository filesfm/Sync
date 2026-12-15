#!/bin/bash
#
# Remove / Full Remove actions of the installer's "Repair or remove" step
# (MaintenancePane.bundle). Run as root through a single administrator prompt:
# uninstall.sh <uid> <user> [full]
#
# Like the Windows MSI uninstall, this removes the app and its system integration
# (Finder sidebar entries, login item, Finder extension, installer receipt) and keeps
# the keychain logins and synced folders either way. Plain Remove also keeps the
# settings, logs and cache; Full Remove (third argument "full") deletes those too, and
# takes the app's icon out of the Dock.
#
# Exit codes: 0 removed, 1 the app bundle could not be removed, 2 bad arguments.

APP_NAME="@APPLICATION_NAME@"
APP_PATH="@MAINTENANCE_PANE_APP_PATH@"
REV_DOMAIN="@APPLICATION_REV_DOMAIN@"
INSTALLER_ID="@APPLICATION_REV_DOMAIN_INSTALLER@"

uid="$1"
user="$2"
full="$3"
if [ -z "$uid" ] || [ -z "$user" ] || [ "$(id -u "$user" 2>/dev/null)" != "$uid" ]; then
    echo "Usage: uninstall.sh <uid> <user> [full]" >&2
    exit 2
fi
home="$(dscl . -read "/Users/$user" NFSHomeDirectory 2>/dev/null | awk '{print $2}')"

log() {
    echo "$(date '+%Y-%m-%d %H:%M:%S') $*"
}

run_as_user() {
    launchctl asuser "$uid" sudo -u "$user" -H "$@"
}

# Takes the app out of the user's Dock, both pinned and under recent apps, where macOS would
# otherwise keep showing it with a question mark. Copies of the app elsewhere are left alone.
remove_from_dock() {
    local plist key index url changed=""
    local app_url="file://${APP_PATH// /%20}"
    plist="$(mktemp -t dock)" || return 1
    if ! run_as_user defaults export com.apple.dock - > "$plist"; then
        rm -f "$plist"
        return 1
    fi

    for key in persistent-apps recent-apps; do
        index=0
        while /usr/libexec/PlistBuddy -c "Print :${key}:${index}" "$plist" >/dev/null 2>&1; do
            url="$(/usr/libexec/PlistBuddy -c "Print :${key}:${index}:tile-data:file-data:_CFURLString" "$plist" 2>/dev/null)"
            url="${url%/}"
            if [ "$url" = "$app_url" ] || [ "$url" = "$APP_PATH" ]; then
                # The next entry moves to this index.
                /usr/libexec/PlistBuddy -c "Delete :${key}:${index}" "$plist" || break
                changed=1
            else
                index=$((index + 1))
            fi
        done
    done

    if [ -n "$changed" ]; then
        log "Removing $APP_NAME from the Dock"
        if ! run_as_user defaults import com.apple.dock - < "$plist"; then
            rm -f "$plist"
            return 1
        fi
        # The Dock only reads its settings when it starts; macOS restarts it at once.
        run_as_user killall Dock
    fi
    rm -f "$plist"
}

log "Removing $APP_NAME for $user"

# 1. Quit the app, gracefully first.
if pgrep -xq "$APP_NAME"; then
    log "Quitting $APP_NAME"
    run_as_user osascript -e "quit app \"$APP_NAME\"" >/dev/null 2>&1
    for _ in $(seq 1 20); do
        pgrep -xq "$APP_NAME" || break
        sleep 0.5
    done
    if pgrep -xq "$APP_NAME"; then
        log "Still running, killing it"
        killall "$APP_NAME" 2>/dev/null
        sleep 1
    fi
fi

# 2. Let the app remove its Finder sidebar entries and its login item, as the user.
#    For Full Remove, the app also deletes its own settings, logs and cache.
uninstall_flag="--uninstall"
if [ "$full" = "full" ]; then
    uninstall_flag="--uninstall-full"
fi
if [ -x "$APP_PATH/Contents/MacOS/$APP_NAME" ]; then
    log "Removing Finder sidebar entries and the login item"
    run_as_user "$APP_PATH/Contents/MacOS/$APP_NAME" "$uninstall_flag" 2>&1 || log "The app's cleanup failed (exit $?)"
fi

# 3. Unregister the Finder extension that post_install.sh registered.
log "Unregistering the Finder extension"
run_as_user pluginkit -e ignore -i "$REV_DOMAIN.FinderSyncExt" 2>&1
if [ -d "$APP_PATH/Contents/PlugIns/FinderSyncExt.appex" ]; then
    run_as_user pluginkit -r "$APP_PATH/Contents/PlugIns/FinderSyncExt.appex" 2>&1
fi

# 4. Remove the LaunchAgent left behind by older versions.
legacy_agent="$home/Library/LaunchAgents/$REV_DOMAIN.plist"
if [ -n "$home" ] && [ -f "$legacy_agent" ]; then
    log "Removing legacy LaunchAgent $legacy_agent"
    launchctl bootout "gui/$uid/$REV_DOMAIN" 2>/dev/null
    rm -f "$legacy_agent"
fi

# 5. Remove the app.
if [ -e "$APP_PATH" ]; then
    log "Removing $APP_PATH"
    rm -rf "$APP_PATH"
fi

# 6. Full Remove: take the app out of the Dock, once it is really gone.
if [ "$full" = "full" ] && [ ! -e "$APP_PATH" ]; then
    remove_from_dock 2>&1 || log "Could not remove $APP_NAME from the Dock"
fi

# 7. Forget the installer receipts.
for receipt in $(pkgutil --pkgs | grep -E "^$(printf '%s' "$INSTALLER_ID" | sed 's/\./\\./g')(\.|$)"); do
    log "Forgetting installer receipt $receipt"
    pkgutil --forget "$receipt" >/dev/null 2>&1
done

if [ -e "$APP_PATH" ]; then
    log "Could not remove $APP_PATH"
    exit 1
fi

if [ "$full" = "full" ]; then
    log "$APP_NAME was removed, along with its settings, logs and cache. Logins and synced folders were kept."
else
    log "$APP_NAME was removed. Settings, logins and synced folders were kept."
fi
exit 0
