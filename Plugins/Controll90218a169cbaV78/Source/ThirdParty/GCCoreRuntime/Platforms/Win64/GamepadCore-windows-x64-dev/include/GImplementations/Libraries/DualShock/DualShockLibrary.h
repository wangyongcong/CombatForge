// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: WindowsDualShock_ds5w - Plugin to support DualShock controller
// on Windows. Planned Release Year: 2026
#pragma once
#include "GCore/Types/DSCoreTypes.h"
#include "GCore/Types/Structs/Context/DeviceContext.h"
#include "GImplementations/Libraries/Base/GamepadBase.h"

class FDualShockLibrary : public GamepadBase,
                          public IGamepadRumbles,
                          public IGamepadLightbar,
                          public IGamepadSensors,
                          public IGamepadTouch
{

public:
	~FDualShockLibrary() override = default;

	/**
	 * @brief Shuts down the library and releases associated resources.
	 *
	 * This method is invoked to perform cleanup tasks, ensuring that all
	 * resources allocated by the library are properly released. It overrides the
	 * equivalent method in the ISonyGamepad interface and ensures the integrity
	 * of the shutdown process specific to Sony gamepad implementations.
	 */
	void ShutdownLibrary() override {}
	/**
	 * @brief Initializes the DualShock library with the specified device context.
	 *
	 * This method sets up the library with the provided device context,
	 * configuring the necessary states for the DualShock controller, such as
	 * enabling or disabling certain features. It ensures the library is prepared
	 * to handle input from a connected DualShock device.
	 *
	 * @param Context A reference to an FDeviceContext structure that contains
	 * information about the current device, such as the connection type and
	 * configuration.
	 *
	 * @return Returns true if the library was successfully initialized.
	 */
	bool Initialize(const FDeviceContext& Context) override;
	/**
	 * @brief Sends output data to the connected DualShock controller.
	 *
	 * This method is responsible for transmitting data to the DualShock
	 * controller through the HID device context. It ensures that the
	 * output buffering mechanism processes the data correctly before
	 * managing communication with the controller.
	 *
	 * @details The method first verifies the connection status of the HID
	 * device context. If the device is not connected, the operation is aborted.
	 * Otherwise, it delegates the responsibility of handling the output
	 * buffering to the appropriate manager, ensuring proper data flow to the
	 * device.
	 */
	void UpdateOutput() override;
	/**
	 * @brief Updates the input state for a DualShock device.
	 *
	 * This method processes input data received from a DualShock controller and
	 * updates the application's state via the provided message handler. It
	 * ensures that the input is correctly mapped and associated with the
	 * specified platform user and input device.
	 * @return A boolean value indicating whether the input update was successful.
	 */
	void UpdateInput(float /*Delta*/) override;
	/**
	 * @brief Configures the lightbar settings of the DualShock controller.
	 *
	 * This method allows control over the lightbar's color and flashing behavior
	 * on the connected DualShock controller. The color of the lightbar can be set
	 * using the specified RGB values, while the brightness time and toggle time
	 * determine its flashing pattern.
	 *
	 * @param Color An FColor object representing the desired RGB color of the
	 * lightbar.
	 * @param BrightnessTime A float value representing the duration (in seconds)
	 * for which the lightbar stays bright during a flash cycle.
	 * @param ToggleTime A float value representing the duration (in seconds) for
	 * which the lightbar is toggled off during a flash cycle.
	 */
	void SetLightbarFlash(DSCoreTypes::FDSColor Color, float BrightnessTime, float ToggleTime) override;
	/**
	 * @brief Sets the DualShock lightbar to a solid color.
	 *
	 * Updates the controller lightbar using the specified color and disables
	 * flashing by applying zero on and off flash durations.
	 *
	 * @param Color The color to apply to the lightbar.
	 */
	void SetLightbar(DSCoreTypes::FDSColor Color) override;
	/**
	 * @brief Sets the player indicator LED brightness.
	 *
	 * Updates the LED associated with the specified player indicator to the given
	 * brightness level.
	 *
	 * @param Led Player LED indicator to configure.
	 * @param Brightness Brightness level to apply to the selected player LED.
	 */
	void SetPlayerLed(EDSPlayer Led, std::uint8_t Brightness) override {}
	/**
	 * @brief Sets the microphone LED state for the controller.
	 *
	 * Updates the controller microphone indicator according to the specified
	 * microphone LED mode or value.
	 *
	 * @param Led The microphone LED state to apply.
	 */
	void SetMicrophoneLed(EDSMic Led) override {}
	/**
	 * Stops all currently active operations or actions associated with the
	 * interface. This method must be implemented by any derived class to handle
	 * the termination of all ongoing processes.
	 */
	void ResetLights() override;
	/**
	 * @brief Sets the vibration strength for the DualShock controller.
	 *
	 * This function allows adjustment of the vibration motors in the controller,
	 * enabling haptic feedback customization. The intensity of the vibration can
	 * be independently set for the left and right motors.
	 *
	 * @param LeftRumble The intensity of the left motor's vibration (0-255).
	 * Optional, defaults to 0.
	 * @param RightRumble The intensity of the right motor's vibration (0-255).
	 * Optional, defaults to 0.
	 */
	void SetVibration(uint8_t LeftRumble, uint8_t RightRumble) override;

	/**
	 * @brief Retrieves the lightbar interface for this gamepad implementation.
	 *
	 * Provides access to the IGamepadLightbar interface supported by this
	 * DualShock library instance, allowing callers to control lightbar-related
	 * functionality through the interface abstraction.
	 *
	 * @return A pointer to the IGamepadLightbar interface for this instance.
	 */
	IGamepadLightbar* GetIGamepadLightbar() override { return this; }
	/**
	 * @brief Retrieves the gamepad rumble interface.
	 *
	 * Provides access to the rumble control functionality implemented by this
	 * instance.
	 *
	 * @return Pointer to the IGamepadRumbles interface for this object.
	 */
	IGamepadRumbles* GetIGamepadRumbles() override { return this; }
	/**
	 * @brief Retrieves the gamepad sensors interface.
	 *
	 * Provides access to the sensor-related functionality exposed by this object
	 * through the IGamepadSensors interface.
	 *
	 * @return Pointer to the IGamepadSensors interface implemented by this object.
	 */
	IGamepadSensors* GetIGamepadSensors() override { return this; }
	/**
	 * @brief Retrieves the gamepad touch interface.
	 *
	 * Provides access to the touch-related gamepad functionality implemented by
	 * this instance.
	 *
	 * @return Pointer to the IGamepadTouch interface implemented by this object.
	 */
	IGamepadTouch* GetIGamepadTouch() override { return this; }

	/**
	 * @brief Requests a reset of the gyroscope orientation for the current device context.
	 *
	 * Retrieves the mutable device context and, when available, marks the gyroscope
	 * orientation to be reset. If no valid device context is available, the method
	 * exits without making any changes.
	 */
	void ResetGyroOrientation() override;

	/**
	 * @brief Enables or disables motion sensor input for the DualShock device.
	 *
	 * Updates the device context to control whether accelerometer and gyroscope
	 * data should be processed. If no valid device context is available, the method
	 * exits without making changes.
	 *
	 * @param isEnabled Set to true to enable motion sensor input, or false to
	 * disable accelerometer and gyroscope processing.
	 */
	void EnableMotionSensor(bool isEnabled) override;

	/**
	 * @brief Checks whether the motion sensor is enabled for the current device context.
	 *
	 * Determines if accelerometer and gyroscope input is enabled for the associated
	 * DualShock device by querying the active device context.
	 *
	 * @return True if a valid device context exists and motion sensor input is enabled; otherwise false.
	 */
	bool IsEnabledMotionSensor() const override;

	/**
	 * @brief Enables or disables touch input handling for the DualShock device.
	 *
	 * Updates the active device context to control whether touch input should be
	 * processed. If no mutable device context is available, the request is ignored.
	 *
	 * @param isEnabled Set to true to enable touch input handling, or false to disable it.
	 */
	void EnableTouch(bool isEnabled) override;

	/**
	 * @brief Checks whether touch input is enabled for the current device context.
	 *
	 * Determines the touch input state by retrieving the active device context and
	 * verifying that touch support is enabled for it.
	 *
	 * @return True if a valid device context exists and touch input is enabled; otherwise false.
	 */
	bool IsEnabledTouch() const override;

	/**
	 * @brief Enables or disables gesture input handling for the DualShock device context.
	 *
	 * Updates the active device context to control whether gesture-related input is
	 * processed. If no mutable device context is available, the method returns
	 * without applying any change.
	 *
	 * @param isEnabled Indicates whether gesture input handling should be enabled.
	 */
	void EnableGesture(bool isEnabled) override;

	/**
	 * @brief Checks whether gesture input is enabled for the current device context.
	 *
	 * This method retrieves the active device context and determines whether gesture
	 * support is enabled. If no valid device context is available, the method returns
	 * false.
	 *
	 * @return true if gesture input is enabled for the current device context; false otherwise.
	 */
	bool IsEnabledGesture() const override;
};
