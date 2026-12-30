#!/usr/bin/env sh

set -euo pipefail
IFS=$'\n\t'

# Pinned because MoltenVK, which Redot links against, is not installed by default since 1.4.370.0.
# When updating, get the checksum from https://sdk.lunarg.com/sdk/sha/<version>/mac/vulkansdk-macos-<version>.zip.txt
version='1.4.363.1'
checksum='a65c707cf0a32bf8c2ca6b9af1985b7af61dbadfc19b352dae51a323f3a547a6'

sdk_path="$HOME/VulkanSDK/$version"
moltenvk_path="$sdk_path/macOS/lib/MoltenVK.xcframework"

if [ -d "$moltenvk_path" ]; then
	echo "Vulkan SDK $version is already installed. Skipping installation."
	exit 0
fi

# Download and install the Vulkan SDK.
curl -fL "https://sdk.lunarg.com/sdk/download/$version/mac/vulkansdk-macos-$version.zip" -o /tmp/vulkan-sdk.zip
echo "$checksum  /tmp/vulkan-sdk.zip" | shasum -a 256 -c -
unzip /tmp/vulkan-sdk.zip -d /tmp

if [ -d "/tmp/vulkansdk-macOS-$version.app" ]; then
	"/tmp/vulkansdk-macOS-$version.app/Contents/MacOS/vulkansdk-macOS-$version" --accept-licenses --default-answer --confirm-command install
	rm -rf "/tmp/vulkansdk-macOS-$version.app"
else
	echo "Couldn't install the Vulkan SDK, the unzipped contents may no longer match what this script expects."
	exit 1
fi

rm -f /tmp/vulkan-sdk.zip

if [ ! -d "$moltenvk_path" ]; then
	echo "The Vulkan SDK was installed, but MoltenVK was not found at \"$moltenvk_path\"."
	exit 1
fi

echo 'Vulkan SDK installed successfully! You can now build Redot by running "scons".'
