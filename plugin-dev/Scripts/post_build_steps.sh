#!/usr/bin/env bash
# Runs post_build_steps.py with the engine's bundled Python interpreter (Mac/Linux hosts).
# Takes the same arguments as post_build_steps.py and passes them through unchanged:
#
# Usage: post_build_steps.sh <TargetPlatform> <TargetName> <TargetType> <TargetConfiguration> <ProjectFile> <PluginDir> <EngineDir>

ENGINE_DIR="$7"

case "$(uname -s)" in
	Darwin) PYTHON_PLATFORM="Mac" ;;
	*) PYTHON_PLATFORM="Linux" ;;
esac

PYTHON=""

# UE 5.9+ keeps Python in a versioned folder and ships a helper that resolves it
PYTHON_VERSIONS_SCRIPT="$ENGINE_DIR/Source/ThirdParty/Python3/python_versions.sh"
if [ -f "$PYTHON_VERSIONS_SCRIPT" ]; then
	. "$PYTHON_VERSIONS_SCRIPT"
	if python_versions "$PYTHON_PLATFORM" && [ -x "$PYTHON_EXE" ]; then
		PYTHON="$PYTHON_EXE"
	fi
fi

# Older engines keep Python in an unversioned folder
if [ -z "$PYTHON" ]; then
	PYTHON="$ENGINE_DIR/Binaries/ThirdParty/Python3/$PYTHON_PLATFORM/bin/python3"
fi

if [ ! -x "$PYTHON" ]; then
	echo "Sentry: Couldn't find the engine's bundled Python interpreter (tried $PYTHON)" >&2
	exit 1
fi

exec "$PYTHON" "$(dirname "$0")/post_build_steps.py" "$@"
