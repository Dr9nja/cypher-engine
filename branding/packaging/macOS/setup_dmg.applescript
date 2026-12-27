on run argv
    set dmgVolume to item 1 of argv

    tell application "Finder"
        tell disk dmgVolume
            open

            set current view of container window to icon view
            set toolbar visible of container window to false
            set statusbar visible of container window to false
            set the bounds of container window to {400, 100, 1000, 550}

            set viewOptions to icon view options of container window
            set arrangement of viewOptions to not arranged
            set icon size of viewOptions to 100

            set background picture of viewOptions to file ".background:background.tiff"

            set position of item "Cypher Studio.app" of container window to {165, 200}
            set position of item "Applications" of container window to {435, 200}

            close
            open
            update without registering applications
            delay 2
        end tell
    end tell
end run