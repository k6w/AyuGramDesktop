/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <QtGui/QColor>

class QWidget;

namespace Platform {

enum class VibrancyMaterial {
	None = 0,
	Mica = 1,
	Acrylic = 2,
	MicaAlt = 3,
	Sidebar = 10,
	Popover = 11,
	HUDWindow = 12,
};

[[nodiscard]] bool IsVibrancySupported();
[[nodiscard]] bool IsVibrancyActive();
void ApplyVibrancy(
	not_null<QWidget*> window,
	bool enabled,
	VibrancyMaterial material,
	int opacity);
void RemoveVibrancy(not_null<QWidget*> window);

[[nodiscard]] inline QColor VibrancyColor(const QColor &color, int alpha = 180) {
	if (!IsVibrancyActive()) {
		return color;
	}
	auto result = color;
	result.setAlpha(alpha);
	return result;
}

[[nodiscard]] inline QBrush VibrancyBrush(const QBrush &brush, int alpha = 180) {
	if (!IsVibrancyActive()) {
		return brush;
	}
	auto color = brush.color();
	color.setAlpha(alpha);
	return QBrush(color);
}

} // namespace Platform
