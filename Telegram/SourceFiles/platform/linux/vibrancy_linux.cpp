/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "platform/linux/vibrancy_linux.h"

#include "base/platform/base_platform_info.h"
#include "base/platform/linux/base_linux_xcb_utilities.h"

#include <QtWidgets/QWidget>

namespace Platform {
namespace {

constexpr auto kBlurAtomName = "_KDE_NET_WM_BLUR_BEHIND_REGION";

[[nodiscard]] bool IsBlurSupportedByWM() {
	using namespace base::Platform::XCB::Library;
	const base::Platform::XCB::Connection connection;
	if (!connection || xcb_connection_has_error(connection)) {
		return false;
	}
	const auto root = base::Platform::XCB::GetRootWindow(connection);
	const auto supported = base::Platform::XCB::GetAtom(
		connection,
		"_NET_SUPPORTED");
	const auto blur = base::Platform::XCB::GetAtom(
		connection,
		kBlurAtomName);
	if (!root || !supported || !blur) {
		return false;
	}
	const auto reply = xcb_get_property_reply(
		connection,
		xcb_get_property(
			connection,
			false,
			root,
			supported,
			XCB_ATOM_ATOM,
			0,
			4096),
		nullptr);
	if (!reply) {
		return false;
	}
	const auto atoms = reinterpret_cast<const xcb_atom_t*>(
		xcb_get_property_value(reply));
	const auto count = xcb_get_property_value_length(reply)
		/ int(sizeof(xcb_atom_t));
	auto found = false;
	for (auto i = 0; i != count; ++i) {
		if (atoms[i] == blur) {
			found = true;
			break;
		}
	}
	free(reply);
	return found;
}

void SetBlur(not_null<QWidget*> window, bool enabled) {
	using namespace base::Platform::XCB::Library;
	const base::Platform::XCB::Connection connection;
	if (!connection || xcb_connection_has_error(connection)) {
		return;
	}
	const auto blur = base::Platform::XCB::GetAtom(
		connection,
		kBlurAtomName);
	if (!blur) {
		return;
	}
	const auto id = xcb_window_t(window->winId());
	if (enabled) {
		xcb_change_property(
			connection,
			XCB_PROP_MODE_REPLACE,
			id,
			blur,
			XCB_ATOM_CARDINAL,
			32,
			0,
			nullptr);
	} else {
		xcb_delete_property(connection, id, blur);
	}
	xcb_flush(connection);
}

bool vibrancyActive = false;

} // namespace

bool IsVibrancySupported() {
	static const auto result = IsX11() && IsBlurSupportedByWM();
	return result;
}

bool IsVibrancyActive() {
	return vibrancyActive;
}

void ApplyVibrancy(
		not_null<QWidget*> window,
		bool enabled,
		VibrancyMaterial material,
		int opacity) {
	if (!IsVibrancySupported()) {
		return;
	}
	const auto active = enabled && (material != VibrancyMaterial::None);
	vibrancyActive = active;
	window->setAttribute(Qt::WA_TranslucentBackground, active);
	SetBlur(window, active);
}

void RemoveVibrancy(not_null<QWidget*> window) {
	ApplyVibrancy(window, false, VibrancyMaterial::None, 0);
}

} // namespace Platform
