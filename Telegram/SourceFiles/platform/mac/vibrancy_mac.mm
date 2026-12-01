/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "platform/mac/vibrancy_mac.h"

#include "styles/palette.h"

#include <QtWidgets/QWidget>

#include <Cocoa/Cocoa.h>

namespace Platform {
namespace {

const auto kTrackerName = u"ayu_vibrancy_tracker"_q;

class ThemeTracker final : public QObject {
public:
	using QObject::QObject;

	rpl::lifetime lifetime;

};

[[nodiscard]] NSView *ContentView(not_null<QWidget*> window) {
	return reinterpret_cast<NSView*>(window->winId());
}

[[nodiscard]] NSString *EffectViewIdentifier() {
	return @"AyuVibrancyEffectView";
}

[[nodiscard]] NSVisualEffectView *FindEffectView(NSView *content) {
	for (NSView *view in [content subviews]) {
		if ([[view identifier] isEqualToString:EffectViewIdentifier()]
			&& [view isKindOfClass:[NSVisualEffectView class]]) {
			return (NSVisualEffectView*)view;
		}
	}
	return nil;
}

[[nodiscard]] NSVisualEffectMaterial ToNativeMaterial(
		VibrancyMaterial material) {
	switch (material) {
	case VibrancyMaterial::Popover: return NSVisualEffectMaterialPopover;
	case VibrancyMaterial::HUDWindow:
		if (@available(macOS 10.14, *)) {
			return NSVisualEffectMaterialHUDWindow;
		}
		break;
	default: break;
	}
	return NSVisualEffectMaterialSidebar;
}

void SyncAppearance(NSVisualEffectView *effect) {
	const auto dark = (st::windowBg->c.lightnessF() < 0.5);
	if (@available(macOS 10.14, *)) {
		[effect setAppearance:[NSAppearance appearanceNamed:(dark
			? NSAppearanceNameDarkAqua
			: NSAppearanceNameAqua)]];
	} else {
		[effect setAppearance:[NSAppearance appearanceNamed:(dark
			? NSAppearanceNameVibrantDark
			: NSAppearanceNameVibrantLight)]];
	}
}

[[nodiscard]] ThemeTracker *FindTracker(not_null<QWidget*> window) {
	return dynamic_cast<ThemeTracker*>(
		window->findChild<QObject*>(kTrackerName, Qt::FindDirectChildrenOnly));
}

void TrackTheme(not_null<QWidget*> window) {
	if (FindTracker(window)) {
		return;
	}
	const auto tracker = new ThemeTracker(window);
	tracker->setObjectName(kTrackerName);
	style::PaletteChanged() | rpl::on_next([=] {
		if (const auto effect = FindEffectView(ContentView(window))) {
			SyncAppearance(effect);
		}
	}, tracker->lifetime);
}

bool vibrancyActive = false;

} // namespace

bool IsVibrancySupported() {
	if (@available(macOS 10.14, *)) {
		return true;
	}
	return false;
}

bool IsVibrancyActive() {
	return vibrancyActive;
}

void ApplyVibrancy(
		not_null<QWidget*> window,
		bool enabled,
		VibrancyMaterial material,
		int opacity) {
	if (!enabled
		|| material == VibrancyMaterial::None
		|| !IsVibrancySupported()) {
		RemoveVibrancy(window);
		return;
	}
	NSView *content = ContentView(window);
	NSWindow *nativeWindow = [content window];
	if (!content || !nativeWindow) {
		return;
	}
	auto effect = FindEffectView(content);
	if (!effect) {
		effect = [[NSVisualEffectView alloc] initWithFrame:[content bounds]];
		[effect setIdentifier:EffectViewIdentifier()];
		[effect setBlendingMode:NSVisualEffectBlendingModeBehindWindow];
		[effect setState:NSVisualEffectStateFollowsWindowActiveState];
		[effect setAutoresizingMask:(NSViewWidthSizable | NSViewHeightSizable)];
		[content addSubview:effect positioned:NSWindowBelow relativeTo:nil];
		[effect release];
	}
	[effect setMaterial:ToNativeMaterial(material)];
	[effect setAlphaValue:(std::clamp(opacity, 0, 100) / 100.)];
	SyncAppearance(effect);
	TrackTheme(window);

	window->setAttribute(Qt::WA_TranslucentBackground);
	[nativeWindow setOpaque:NO];
	[nativeWindow setBackgroundColor:[NSColor clearColor]];
	vibrancyActive = true;
}

void RemoveVibrancy(not_null<QWidget*> window) {
	vibrancyActive = false;
	delete FindTracker(window);
	NSView *content = ContentView(window);
	const auto effect = FindEffectView(content);
	if (!effect) {
		return;
	}
	[effect removeFromSuperview];
	window->setAttribute(Qt::WA_TranslucentBackground, false);
	if (NSWindow *nativeWindow = [content window]) {
		[nativeWindow setOpaque:YES];
		[nativeWindow setBackgroundColor:[NSColor windowBackgroundColor]];
	}
}

} // namespace Platform
