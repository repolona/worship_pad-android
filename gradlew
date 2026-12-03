#!/usr/bin/env bash

# Ensure the script remains executable even if the Git executable bit gets lost.
if [ ! -x "$0" ]; then
    chmod +x "$0"
fi

set -e

# Resolve script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROPERTIES_FILE="$SCRIPT_DIR/gradle/wrapper/gradle-wrapper.properties"

if [[ ! -f "$PROPERTIES_FILE" ]]; then
    echo "Error: $PROPERTIES_FILE not found" >&2
    exit 1
fi

DISTRIBUTION_URL=$(grep -E '^distributionUrl=' "$PROPERTIES_FILE" | head -n 1 | sed 's/^distributionUrl=//' | tr -d '\r')

# Remove backslashes before colons (Java properties escaping)
DISTRIBUTION_URL=${DISTRIBUTION_URL//\\:/:}

if [[ -z "$DISTRIBUTION_URL" ]]; then
    echo "Error: distributionUrl not found in $PROPERTIES_FILE" >&2
    exit 1
fi

# Determine local cache locations
GRADLE_USER_HOME="${GRADLE_USER_HOME:-$HOME/.gradle}"
DIST_NAME="$(basename "$DISTRIBUTION_URL" .zip)"
DIST_DIR="$GRADLE_USER_HOME/wrapper/dists/$DIST_NAME"
ZIP_FILE="$DIST_DIR/$DIST_NAME.zip"

# Find existing extracted gradle executable
GRADLE_EXECUTABLE=""
if [[ -d "$DIST_DIR" ]]; then
    GRADLE_EXECUTABLE=$(find "$DIST_DIR" -maxdepth 3 -type f -path '*/bin/gradle' -print -quit)
fi

# If not found, download and extract
if [[ ! -x "$GRADLE_EXECUTABLE" ]]; then
    mkdir -p "$DIST_DIR"

    if [[ ! -f "$ZIP_FILE" ]]; then
        echo "Downloading Gradle distribution from $DISTRIBUTION_URL"
        if command -v curl > /dev/null 2>&1; then
            curl -L --fail --output "$ZIP_FILE" "$DISTRIBUTION_URL"
        elif command -v wget > /dev/null 2>&1; then
            wget -O "$ZIP_FILE" "$DISTRIBUTION_URL"
        else
            echo "Error: curl or wget is required to download Gradle." >&2
            exit 1
        fi
    fi

    echo "Extracting Gradle distribution..."
    if command -v unzip > /dev/null 2>&1; then
        unzip -q "$ZIP_FILE" -d "$DIST_DIR"
    else
        echo "Error: unzip is required to extract Gradle." >&2
        exit 1
    fi

    GRADLE_EXECUTABLE=$(find "$DIST_DIR" -maxdepth 3 -type f -path '*/bin/gradle' -print -quit)
fi

if [[ ! -x "$GRADLE_EXECUTABLE" ]]; then
    echo "Error: Gradle executable not found after extraction." >&2
    exit 1
fi

exec "$GRADLE_EXECUTABLE" "$@"
