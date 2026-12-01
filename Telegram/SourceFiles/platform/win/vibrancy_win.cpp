/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "platform/win/vibrancy_win.h"

#include "platform/win/windows_dlls.h"
#include "window/themes/window_theme.h"

#include <QtCore/QOperatingSystemVersion>
#include <QtWidgets/QWidget>

#include <dwmapi.h>

namespace Platform {
namespace {

constexpr auto kAccentPolicyBuild = 17134;
constexpr auto kAccentAcrylicBuild = 18362;
constexpr auto kSystemBackdropBuild = 22621;

// Older SDKs lack these, so the values are spelled out.
constexpr auto kDWMWA_SYSTEMBACKDROP_TYPE = DWORD(38);
constexpr auto kDWMSBT_NONE = DWORD(1);
constexpr auto kDWMSBT_MAINWINDOW = DWORD(2);
constexpr auto kDWMSBT_TRANSIENTWINDOW = DWORD(3);
constexpr auto kDWMSBT_TABBEDWINDOW = DWORD(4);

enum class AccentState : DWORD {
	Disabled = 0,
	BlurBehind = 3,
	AcrylicBlurBehind = 4,
};

struct AccentPolicy {
	AccentState state = AccentState::Disabled;
	DWORD flags = 0;
	DWORD gradientColor = 0;
	DWORD animationId = 0;
};

[[nodiscard]] int SystemBuild() {
	static const auto result = QOperatingSystemVersion::current().microVersion();
	return result;
}

[[nodiscard]] HWND WindowHandle(not_null<QWidget*> window) {
	return reinterpret_cast<HWND>(window->winId());
}

[[nodiscard]] DWORD BackdropType(VibrancyMaterial material) {
	switch (material) {
	case VibrancyMaterial::None: return kDWMSBT_NONE;
	case VibrancyMaterial::Acrylic:
	case VibrancyMaterial::Popover:
	case VibrancyMaterial::HUDWindow: return kDWMSBT_TRANSIENTWINDOW;
	case VibrancyMaterial::MicaAlt:
	case VibrancyMaterial::Sidebar: return kDWMSBT_TABBEDWINDOW;
	case VibrancyMaterial::Mica: return kDWMSBT_MAINWINDOW;
	}
	return kDWMSBT_MAINWINDOW;
}

[[nodiscard]] DWORD TintColor(bool dark, int opacity) {
	const auto alpha = DWORD(std::clamp(opacity, 0, 100) * 255 / 100);
	const auto rgb = dark ? DWORD(0x202020) : DWORD(0xF3F3F3);
	return (alpha << 24) | rgb;
}

void SetBackdropType(HWND hwnd, DWORD type) {
	DwmSetWindowAttribute(
		hwnd,
		kDWMWA_SYSTEMBACKDROP_TYPE,
		&type,
		sizeof(type));
}

void SetAccentPolicy(HWND hwnd, AccentPolicy policy) {
	if (!Dlls::SetWindowCompositionAttribute) {
		return;
	}
	auto data = Dlls::WINDOWCOMPOSITIONATTRIBDATA{
		Dlls::WINDOWCOMPOSITIONATTRIB::WCA_ACCENT_POLICY,
		&policy,
		sizeof(policy),
	};
	Dlls::SetWindowCompositionAttribute(hwnd, &data);
}

void SetImmersiveDarkMode(HWND hwnd, bool dark) {
	if (SystemBuild() < 17763) {
		return;
	}
	const auto attribute = (SystemBuild() >= 18985) ? DWORD(20) : DWORD(19);
	auto value = BOOL(dark ? TRUE : FALSE);
	DwmSetWindowAttribute(hwnd, attribute, &value, sizeof(value));
}

void ExtendFrame(HWND hwnd, int inset) {
	const auto margins = MARGINS{ inset, inset, inset, inset };
	DwmExtendFrameIntoClientArea(hwnd, &margins);
}

bool vibrancyActive = false;

} // namespace

bool IsVibrancySupported() {
	return SystemBuild() >= kAccentPolicyBuild;
}

bool IsVibrancyActive() {
	return vibrancyActive;
}

void ApplyVibrancy(
		not_null<QWidget*> window,
		bool enabled,
		VibrancyMaterial material,
		int opacity) {
	if (!enabled || material == VibrancyMaterial::None) {
		RemoveVibrancy(window);
		return;
	} else if (!IsVibrancySupported()) {
		return;
	}
	window->setAttribute(Qt::WA_TranslucentBackground);
	const auto hwnd = WindowHandle(window);
	const auto dark = Window::Theme::IsNightMode();
	SetImmersiveDarkMode(hwnd, dark);
	ExtendFrame(hwnd, -1);
	if (SystemBuild() >= kSystemBackdropBuild) {
		SetBackdropType(hwnd, BackdropType(material));
	} else {
		SetAccentPolicy(hwnd, {
			.state = ((SystemBuild() >= kAccentAcrylicBuild)
				? AccentState::AcrylicBlurBehind
				: AccentState::BlurBehind),
			.flags = 2,
			.gradientColor = TintColor(dark, opacity),
		});
	}
	vibrancyActive = true;
}

void RemoveVibrancy(not_null<QWidget*> window) {
	vibrancyActive = false;
	if (!IsVibrancySupported()) {
		return;
	}
	const auto hwnd = WindowHandle(window);
	if (SystemBuild() >= kSystemBackdropBuild) {
		SetBackdropType(hwnd, kDWMSBT_NONE);
	} else {
		SetAccentPolicy(hwnd, {});
	}
	ExtendFrame(hwnd, 0);
	window->setAttribute(Qt::WA_TranslucentBackground, false);
}

} // namespace Platform
