// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS, WebAssembly.
#pragma once

#include <string>

namespace GCoreUtils
{
	/** Returns true when the current process is an Unreal Editor executable. */
	bool IsRunningInsideUnrealEditor() noexcept;

	/** Returns true when the current executable is a Shipping binary for the project. */
	bool IsProductionExecutableForProject(const char* ProjectAndLicense) noexcept;

	struct FLicenseRequestResult
	{
		bool bSuccess = false;
		long HttpStatus = 0;
		std::string ResponseBody;
		std::string ErrorMessage;

		explicit operator bool() const noexcept
		{
			return bSuccess;
		}
	};

	/**
	 * Requests a license key from the GamepadCore license API.
	 *
	 * The request is sent as JSON to the configured license endpoint. The
	 * build platform watermark is included as `Platform`. The response body is
	 * returned unchanged so the Unreal plugin can parse the API response
	 * according to its own needs.
	 */
	FLicenseRequestResult GenerateLicenseKey(
		std::string ProjectName,
		std::string PluginVersion,
		std::string PluginFabUrl,
		std::string PluginFriendlyName,
		std::string EngineVersion,
		std::string MACAddress
	);
}
