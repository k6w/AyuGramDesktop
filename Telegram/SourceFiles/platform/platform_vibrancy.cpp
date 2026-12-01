/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "platform/platform_vibrancy.h"

namespace Platform {

bool IsVibrancySupported() {
	return false;
}

bool IsVibrancyActive() {
	return false;
}

void ApplyVibrancy(
		not_null<QWidget*> window,
		bool enabled,
		VibrancyMaterial material,
		int opacity) {
}

void RemoveVibrancy(not_null<QWidget*> window) {
}

} // namespace Platform
