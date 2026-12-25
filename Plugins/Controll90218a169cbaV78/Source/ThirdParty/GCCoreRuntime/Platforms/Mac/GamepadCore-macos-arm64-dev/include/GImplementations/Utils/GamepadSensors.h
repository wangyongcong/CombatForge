// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS.
#pragma once
#include "GCore/Types/DSCoreTypes.h"
#include "GCore/Types/ECoreGamepad.h"
#include "GCore/Types/Structs/Config/GamepadCalibration.h"
#include "GCore/Types/Structs/Context/DeviceContext.h"

namespace FGamepadSensors
{
	/**
	 * @brief Extracts DualShock motion sensor calibration data from a raw calibration buffer.
	 *
	 * Reads factory calibration values for the gyroscope and accelerometer from the supplied
	 * little-endian byte buffer, then computes sensor biases and scale factors used to normalize
	 * raw motion readings.
	 *
	 * Gyroscope calibration values are interpreted as pitch, yaw, and roll bias and range data.
	 * Accelerometer calibration values are interpreted as positive and negative axis endpoints.
	 * If a computed range denominator is zero, the corresponding scale factor is set to 1.0.
	 *
	 * @param Buffer Pointer to the raw DualShock calibration data buffer. The buffer must contain
	 *        the expected calibration fields at the required offsets.
	 * @param OutCalibration Calibration structure populated with computed gyroscope and
	 *        accelerometer bias and scale factor values.
	 */
	void DualShockCalibrationSensors(const std::uint8_t* Buffer, FGamepadCalibration& OutCalibration);

	/**
	 * @brief Computes DualSense motion sensor calibration values from a raw calibration buffer.
	 *
	 * Reads signed 16-bit little-endian gyroscope and accelerometer factory calibration fields from
	 * the supplied buffer. The extracted gyroscope bias values are stored directly, while gyroscope
	 * scale factors are derived from the positive and negative calibration endpoints relative to each
	 * axis bias using a reference angular velocity range.
	 *
	 * Accelerometer bias values are calculated as the midpoint between each axis endpoint pair, and
	 * accelerometer scale factors are calculated from the signed endpoint range. If any gyroscope
	 * denominator or accelerometer range is zero, the corresponding scale factor is set to 1.0.
	 *
	 * @param Buffer Pointer to the raw DualSense calibration data buffer. The buffer must contain the
	 *        expected signed little-endian calibration fields at the required offsets.
	 * @param OutCalibration Calibration structure populated with computed gyroscope and accelerometer
	 *        bias and scale factor values.
	 */
	void DualSenseCalibrationSensors(const std::uint8_t* Buffer, FGamepadCalibration& OutCalibration);

	/**
	 * @brief Converts raw DualSense motion sensor readings into calibrated gyroscope and accelerometer values.
	 *
	 * Reads signed 16-bit little-endian gyroscope and accelerometer samples from the supplied input
	 * report buffer, applies the provided calibration biases and scale factors, and writes the
	 * normalized three-axis results to the output vectors.
	 *
	 * Gyroscope samples are read from the DualSense motion data fields for the X, Y, and Z axes.
	 * Accelerometer samples are read from the corresponding X, Y, and Z motion data fields.
	 *
	 * @param Buffer Pointer to the raw DualSense input report buffer. The buffer must contain valid
	 *        motion sensor sample bytes at the expected offsets.
	 * @param Calibration Calibration values used to remove sensor bias and scale raw gyroscope and
	 *        accelerometer readings.
	 * @param FinalGyro Output vector populated with calibrated gyroscope values for the X, Y, and Z axes.
	 * @param FinalAccel Output vector populated with calibrated accelerometer values for the X, Y, and Z axes.
	 */
	void ProcessMotionDualSense(const std::uint8_t* Buffer, const FGamepadCalibration& Calibration, DSCoreTypes::DSVector3D& FinalGyro, DSCoreTypes::DSVector3D& FinalAccel);

	/**
	 * @brief Processes raw DualShock motion sensor data into calibrated gyroscope and accelerometer values.
	 *
	 * Reads gyroscope and accelerometer samples from the supplied input report buffer using the
	 * DualShock motion data layout. Raw little-endian 16-bit sensor values are converted to floating
	 * point values, adjusted by the provided calibration biases, and scaled by the corresponding
	 * calibration factors.
	 *
	 * The gyroscope axes are read in X, Y, Z order. The accelerometer values are read from the buffer
	 * using the controller report layout and written to the final output vectors as X, Y, and Z.
	 *
	 * @param Buffer Pointer to the raw DualShock input report buffer containing motion sensor data at
	 *        the expected offsets.
	 * @param Calibration Calibration data used to remove sensor bias and apply scale factors for each
	 *        gyroscope and accelerometer axis.
	 * @param FinalGyro Output vector populated with calibrated gyroscope values.
	 * @param FinalAccel Output vector populated with calibrated accelerometer values.
	 */
	void ProcessMotionDualShock(const std::uint8_t* Buffer, const FGamepadCalibration& Calibration, DSCoreTypes::DSVector3D& FinalGyro, DSCoreTypes::DSVector3D& FinalAccel);
} // namespace FGamepadSensors
